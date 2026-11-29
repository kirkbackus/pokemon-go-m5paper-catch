"""Convert the source effects to the PCM WAV files embedded in the firmware."""
from array import array
import hashlib
import io
import json
from pathlib import Path
import subprocess
import sys
import wave

ROOT = Path(__file__).resolve().parents[1]
ASSETS = ROOT / "assets/audio"
SAMPLE_RATE = 22050


def prepare_pcm(raw):
    samples = array("h")
    samples.frombytes(raw)
    if sys.byteorder != "little":
        samples.byteswap()
    peak = max(map(abs, samples), default=0)
    if peak < 64:
        raise ValueError("The source contains no usable audio.")
    threshold = max(64, round(peak * 0.001))
    first = next(i for i, value in enumerate(samples) if abs(value) >= threshold)
    last = len(samples) - next(i for i, value in enumerate(reversed(samples)) if abs(value) >= threshold)
    samples = samples[first:last]
    if len(samples) > SAMPLE_RATE * 1.5:
        raise ValueError("The effect exceeds the 1.5-second playback limit.")
    gain = 0.70 * 32767 / peak
    fade = min(44, len(samples) // 2)
    for i in range(len(samples)):
        envelope = min(1.0, i / fade, (len(samples) - 1 - i) / fade) if fade else 1.0
        samples[i] = round(samples[i] * gain * envelope)
    padding = array("h", [0]) * 110
    samples = padding + samples + padding
    if sys.byteorder != "little":
        samples.byteswap()
    output = io.BytesIO()
    with wave.open(output, "wb") as stream:
        stream.setnchannels(1)
        stream.setsampwidth(2)
        stream.setframerate(SAMPLE_RATE)
        stream.writeframes(samples.tobytes())
    return output.getvalue()


def main():
    manifest_path = ASSETS / "manifest.json"
    manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
    prepared = []
    for clip in manifest["clips"]:
        source = ASSETS / clip["source_file"]
        if hashlib.sha256(source.read_bytes()).hexdigest() != clip["source_sha256"]:
            raise ValueError(f"Source hash changed: {source.name}")
        raw = subprocess.check_output(["ffmpeg", "-v", "error", "-i", str(source), "-map", "0:a:0",
                                       "-ac", "1", "-ar", str(SAMPLE_RATE), "-f", "s16le", "-"])
        data = prepare_pcm(raw)
        frames = (len(data) - 44) // 2
        clip.update(file=clip["cue"] + ".wav", frames=frames,
                    duration_ms=(frames * 1000 + SAMPLE_RATE - 1) // SAMPLE_RATE,
                    sha256=hashlib.sha256(data).hexdigest())
        prepared.append((ASSETS / clip["file"], data))
    for path, data in prepared:
        path.write_bytes(data)
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")
    for clip in manifest["clips"]:
        print(f"{clip['cue']}: {clip['duration_ms']} ms")


if __name__ == "__main__":
    main()
