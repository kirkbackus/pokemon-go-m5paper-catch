from array import array
import hashlib
import io
import json
from pathlib import Path
import sys
import unittest
import wave

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
from prepare_audio import prepare_pcm


class AudioAssetTests(unittest.TestCase):
    def test_embedded_clips_have_valid_bounded_pcm_and_source_hashes(self):
        assets = ROOT / "assets/audio"
        manifest = json.loads((assets / "manifest.json").read_text())
        self.assertEqual({clip["cue"] for clip in manifest["clips"]},
                         {"pokemon", "stop", "sent", "caught", "items", "fled", "warning"})
        for clip in manifest["clips"]:
            with self.subTest(cue=clip["cue"]):
                source = (assets / clip["source_file"]).read_bytes()
                data = (assets / clip["file"]).read_bytes()
                self.assertEqual(hashlib.sha256(source).hexdigest(), clip["source_sha256"])
                self.assertEqual(hashlib.sha256(data).hexdigest(), clip["sha256"])
                with wave.open(io.BytesIO(data), "rb") as stream:
                    self.assertEqual((stream.getnchannels(), stream.getsampwidth(), stream.getframerate()), (1, 2, 22050))
                    self.assertEqual(stream.getnframes(), clip["frames"])
                    self.assertLessEqual(stream.getnframes(), 22050 * 1.51)
                    self.assertEqual(len(data), 44 + stream.getnframes() * 2)
                    samples = array("h", stream.readframes(stream.getnframes()))
                    if sys.byteorder != "little":
                        samples.byteswap()
                    self.assertGreater(max(map(abs, samples)), 1000)
                    self.assertLessEqual(max(map(abs, samples)), 22937)

    def test_conversion_removes_silence_limits_peak_and_rejects_empty_audio(self):
        samples = array("h", [0] * 22050 + [20000, -20000] * 1000 + [0] * 22050)
        if sys.byteorder != "little":
            samples.byteswap()
        data = prepare_pcm(samples.tobytes())
        with wave.open(io.BytesIO(data), "rb") as stream:
            self.assertEqual(stream.getnframes(), 2220)
        with self.assertRaisesRegex(ValueError, "no usable audio"):
            prepare_pcm(b"\0" * 1000)
