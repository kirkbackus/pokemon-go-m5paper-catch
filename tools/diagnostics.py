"""Read the Paper Catch diagnostic journal through USB without a device reset."""
import argparse
from datetime import datetime, timezone
import json
from pathlib import Path
import secrets
import tempfile
import time

PREFIX = b"PCDIAG "
ACTIONS = {0: "unknown", 1: "catch", 2: "spin"}
SKIPS = {1: "setting_off", 2: "catch_cooldown", 3: "prompt_too_short", 4: "no_queue_slot",
         5: "timer_error", 6: "disconnected", 7: "target_changed", 8: "no_settings", 9: "invalid_packet"}
GAME_EVENTS = {1: "connected", 2: "disconnected", 3: "pokemon_in_range", 4: "new_pokemon_in_range",
               5: "pokestop_in_range", 6: "caught", 7: "fled", 8: "items_received", 9: "bag_full",
               10: "pokemon_storage_full", 11: "balls_or_range_error"}
AUDIO_CUES = {1: "ready", 2: "pokemon", 3: "pokestop", 4: "sent", 5: "success", 6: "fled",
              7: "warning", 8: "enabled", 9: "muted", 10: "test", 11: "items"}


def explain(record):
    """Add field names to the schema-1 numeric event arguments."""
    event, a, b = record["event"], record["a"], record["b"]
    if event == "game_event":
        return {"game_event": GAME_EVENTS.get(a, str(a))}
    if event == "game_packet":
        return {"packet_bytes": a, "pattern_ms": b}
    if event == "prompt":
        if b == 0xffffffff:
            return {"action": ACTIONS.get(a, str(a)), "settings_available": False}
        return {"action": ACTIONS.get(a, str(a)), "catch_mode": b & 255, "spin_enabled": bool(b & 256)}
    if event in ("response_request", "response_queued"):
        return {"action": ACTIONS.get(a, str(a)), "delay_ms": b}
    if event == "response_skipped":
        return {"action": ACTIONS.get(a, str(a)), "reason": SKIPS.get(b, str(b))}
    if event == "response_sent":
        return {"action": ACTIONS.get(a, str(a)), "esp_error": b, "accepted_by_stack": b == 0}
    if event == "response_timeout":
        return {"action": ACTIONS.get(a, str(a)), "wait_ms": b}
    if event == "led_ready":
        return {"leds": a, "tick_ms": b, **({"event_driven": True} if b == 0 else {})}
    if event == "audio_ready":
        return {"volume": a, "speaker_ready": bool(b & 1), "enabled": bool(b & 2), "storage_ready": bool(b & 4)}
    if event == "audio_cue":
        return {"cue": AUDIO_CUES.get(a, str(a)), "playback_queued": bool(b)}
    if event == "audio_setting":
        return {"enabled": bool(a), "saved": bool(b)}
    if event == "audio_dropped":
        return {"cue": AUDIO_CUES.get(a, str(a)), "reason": {1: "queue_full", 2: "stale"}.get(b, str(b))}
    if event == "audio_power":
        return {"speaker_power": {0: "standby", 1: "awake", 2: "start_failed"}.get(a, str(a))}
    if event == "response_canceled":
        return {"action": ACTIONS.get(a, str(a)), "reason": "queue_purged"}
    if event == "cooldown_start":
        return {"seconds": a, "level": b}
    if event == "cooldown_end":
        return {"reason": {0: "expired", 1: "caught", 2: "setting_change", 3: "connection_reset"}.get(a, str(a))}
    if event == "button":
        return {"button": chr(a) if a in (65, 66, 67) else str(a), "hold_ms": b}
    if event == "setting_changed":
        return {"setting": {1: "catch_mode", 2: "autospin"}.get(a, str(a)), "old": b >> 8, "new": b & 255}
    if event == "settings_loaded":
        return {"catch_mode": a, "spin_enabled": bool(b & 1), "read_succeeded": bool(b & 256)}
    if event == "settings_saved":
        return {"slot": a, "saved": bool(b)}
    if event == "control_setting":
        return {"opcode": a, "slot": b >> 8, "value": b & 255}
    if event == "display":
        return {"catch_mode": a & 255, "spin_mode": (a >> 8) & 255, "lifetime": bool(a & 65536),
                "connections": b & 255, "catch_waiting": (b >> 8) & 255, "warning": (b >> 16) & 255,
                "paused": bool(b & 16777216)}
    if event == "health":
        return {"queue_dropped": a, "storage_errors": b}
    if event == "boot":
        return {"reset_reason": a}
    if event == "identity":
        return {"identity_source": {0: "stored", 1: "shared"}.get(a, str(a))}
    return {}


def response_lines(connection, deadline, clock):
    # Serial.readline() performs byte-sized Windows reads and can overflow the RX buffer on large exports.
    pending = bytearray()
    while clock() < deadline:
        pending.extend(connection.read(4096))
        while True:
            end = pending.find(b"\n")
            if end < 0:
                break
            if end > 8192:
                raise ValueError("USB response line is too long.")
            line = bytes(pending[:end + 1])
            del pending[:end + 1]
            yield line
        if len(pending) > 8192:
            raise ValueError("USB response line is too long.")


def read_export(connection, request, timeout=30, clock=time.monotonic):
    deadline = clock() + timeout
    records = []
    last_sequence = -1
    for line in response_lines(connection, deadline, clock):
        if not line.startswith(PREFIX):
            continue
        try:
            record = json.loads(line[len(PREFIX):])
        except (ValueError, UnicodeDecodeError) as error:
            raise ValueError("Corrupt diagnostic response; no output file was replaced.") from error
        if not isinstance(record, dict) or record.get("request") != request:
            continue
        kind = record.get("type")
        if kind == "error":
            raise ValueError(f"Device could not export the journal: {record.get('error')}")
        if not records:
            if kind != "begin" or record.get("schema") != 1:
                raise ValueError("Unsupported or missing diagnostic header.")
            records.append(record)
            continue
        if kind == "event":
            if len(records) > 2048:
                raise ValueError("Diagnostic export exceeds its capacity.")
            for field in ("seq", "boot", "ms", "conn", "a", "b"):
                if type(record.get(field)) is not int or record[field] < 0:
                    raise ValueError(f"Invalid diagnostic field: {field}")
            if record["seq"] <= last_sequence or not isinstance(record.get("event"), str):
                raise ValueError("Diagnostic sequence is invalid.")
            last_sequence = record["seq"]
            record["detail"] = explain(record)
            records.append(record)
        elif kind == "end":
            if record.get("count") != len(records) - 1:
                raise ValueError("Diagnostic export is incomplete.")
            records.append(record)
            return records
        else:
            raise ValueError("Unexpected diagnostic response.")
    raise TimeoutError("No complete diagnostic export. Close other USB monitors and use firmware 0.5.0 or newer.")


def open_port(port):
    import serial
    connection = serial.Serial(port=None, baudrate=115200, timeout=0.5, write_timeout=2)
    # Set control lines before open. Do not pulse reset or enter the bootloader.
    connection.dtr = False
    connection.rts = False
    connection.port = port
    connection.open()
    return connection


def read_audio_response(connection, request, timeout=30, clock=time.monotonic):
    for line in response_lines(connection, clock() + timeout, clock):
        if not line.startswith(PREFIX):
            continue
        try:
            record = json.loads(line[len(PREFIX):])
        except (ValueError, UnicodeDecodeError) as error:
            raise ValueError("Corrupt audio response.") from error
        if not isinstance(record, dict) or record.get("request") != request:
            continue
        if record.get("type") != "audio" or record.get("ok") is not True:
            raise ValueError(f"Audio command failed: {record.get('error', 'device failure')}")
        for field in ("enabled", "ready", "played"):
            if type(record.get(field)) is not bool:
                raise ValueError(f"Invalid audio field: {field}")
        return record
    raise TimeoutError("No audio response. Close other USB monitors and use firmware 0.7.0 or newer.")


def save_export(path, records):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = None
    try:
        with tempfile.NamedTemporaryFile("w", encoding="utf-8", newline="\n", dir=path.parent,
                                         prefix=path.name + ".", suffix=".tmp", delete=False) as stream:
            temporary = Path(stream.name)
            for record in records:
                stream.write(json.dumps(record, ensure_ascii=False) + "\n")
        temporary.replace(path)
    finally:
        if temporary is not None and temporary.exists():
            temporary.unlink()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="USB port, for example COM7")
    parser.add_argument("--output", type=Path, help="JSONL output file")
    parser.add_argument("--sound", choices=("on", "off", "test", "demo"), help="Set sound, play a catch cue, or play all game cues")
    parser.add_argument("--timeout", type=float, default=30, help="Export timeout in seconds")
    args = parser.parse_args()
    if args.timeout <= 0:
        parser.error("--timeout must be greater than zero")
    if args.sound and args.output:
        parser.error("--sound and --output cannot be combined")
    request = secrets.token_hex(8)
    output = args.output or Path(".cache/diagnostics") / datetime.now().strftime("paper-catch-%Y%m%d-%H%M%S.jsonl")
    try:
        with open_port(args.port) as connection:
            connection.reset_input_buffer()
            command = f"AUDIO {args.sound}" if args.sound else "DUMP"
            connection.write(f"\nPCDIAG {command} {request}\n".encode("ascii"))
            connection.flush()
            if args.sound:
                result = read_audio_response(connection, request, args.timeout)
                print(json.dumps(result))
                return
            records = read_export(connection, request, args.timeout)
        records[0]["retrieved_at_utc"] = datetime.now(timezone.utc).isoformat()
        save_export(output, records)
    except (OSError, ValueError, TimeoutError) as error:
        parser.exit(1, f"{error}\n")
    print(f"Saved {len(records) - 2} events to {output.resolve()}")
    header = records[0]
    if not header.get("storage_ready") or header.get("storage_errors") or header.get("queue_dropped"):
        print("The export contains recorder status counters. Inspect the first and last records.")


if __name__ == "__main__":
    main()
