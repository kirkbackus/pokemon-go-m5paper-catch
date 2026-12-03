import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import diagnostics

TOKEN = "0123456789abcdef"


def frame(**fields):
    return diagnostics.PREFIX + json.dumps({"request": TOKEN, **fields}).encode() + b"\n"


def event(seq=0, **fields):
    return frame(type="event", seq=seq, boot=1, ms=100, firmware="0.5.0", event="response_skipped",
                 conn=0, a=1, b=3, **fields)


class DiagnosticExportTests(unittest.TestCase):
    def test_audio_reply_ignores_other_requests(self):
        wire = b'log\nPCDIAG {"request":"old","type":"audio","ok":false}\n'
        wire += frame(type="audio", ok=True, enabled=False, ready=True, played=True, volume=80, saved=None)
        result = diagnostics.read_audio_response(io.BytesIO(wire), TOKEN)
        self.assertFalse(result["enabled"])
        self.assertTrue(result["played"])

    def test_audio_failure_and_missing_reply(self):
        with self.assertRaisesRegex(ValueError, "busy"):
            diagnostics.read_audio_response(io.BytesIO(frame(type="audio", ok=False, error="busy")), TOKEN)
        clock = iter([0, 31])
        with self.assertRaises(TimeoutError):
            diagnostics.read_audio_response(io.BytesIO(), TOKEN, clock=lambda: next(clock))

    def test_export_ignores_live_logs_and_other_requests(self):
        wire = b"I (42) game: connected\n" + frame(type="begin", schema=1)
        wire += b'PCDIAG {"type":"event","request":"old"}\n' + event(3) + event(7) + frame(type="end", count=2)
        class PartialReads(io.BytesIO):
            def read(self, size):
                return super().read(min(size, 17))
            def readline(self, size):
                raise AssertionError("The USB reader must consume byte blocks, not one byte at a time.")
        result = diagnostics.read_export(PartialReads(wire), TOKEN)
        self.assertEqual(result[1]["detail"]["reason"], "prompt_too_short")
        self.assertEqual(result[2]["seq"], 7)

    def test_truncated_export_times_out(self):
        clock = iter([0, 0, 0, 31])
        with self.assertRaises(TimeoutError):
            diagnostics.read_export(io.BytesIO(frame(type="begin", schema=1) + event()), TOKEN,
                                    clock=lambda: next(clock))

    def test_corrupt_duplicate_or_incomplete_export(self):
        cases = [b"PCDIAG {bad}\n", frame(type="begin", schema=2),
                 frame(type="begin", schema=1) + event() + event(),
                 frame(type="begin", schema=1) + event() + frame(type="end", count=2)]
        for wire in cases:
            with self.subTest(wire=wire), self.assertRaises(ValueError):
                diagnostics.read_export(io.BytesIO(wire), TOKEN)

    def test_device_error(self):
        with self.assertRaisesRegex(ValueError, "busy"):
            diagnostics.read_export(io.BytesIO(frame(type="error", error="busy")), TOKEN)

    def test_output_preserves_complete_json_lines(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "journal.jsonl"
            records = [{"type": "begin"}, {"type": "end", "count": 0}]
            diagnostics.save_export(path, records)
            self.assertEqual([json.loads(line) for line in path.read_text().splitlines()], records)

    def test_power_events_and_legacy_led_interval(self):
        for value, state in ((0, "standby"), (1, "awake"), (2, "start_failed")):
            self.assertEqual(diagnostics.explain({"event": "audio_power", "a": value, "b": 0}),
                             {"speaker_power": state})
        self.assertEqual(diagnostics.explain({"event": "led_ready", "a": 2, "b": 20}),
                         {"leds": 2, "tick_ms": 20})
        self.assertEqual(diagnostics.explain({"event": "led_ready", "a": 2, "b": 0}),
                         {"leds": 2, "tick_ms": 0, "event_driven": True})

    def test_usb_control_lines_are_set_before_open(self):
        class Port:
            def __init__(self, **kwargs):
                self.arguments = kwargs
            def open(self):
                self.open_state = (self.dtr, self.rts, self.port)
        with patch.dict(sys.modules, {"serial": type("SerialModule", (), {"Serial": Port})}):
            port = diagnostics.open_port("COM7")
        self.assertEqual(port.open_state, (False, False, "COM7"))
        self.assertIsNone(port.arguments["port"])


if __name__ == "__main__":
    unittest.main()
