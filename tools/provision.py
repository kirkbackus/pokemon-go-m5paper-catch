"""Import an optional custom GO Plus identity into the pgpsecret partition.

Default firmware already includes a public identity; this tool installs an override.

No credential bytes are printed. The default invocation only builds a local
image. A serial port must be explicitly supplied to write a connected device.
"""
import argparse
import csv
from dataclasses import dataclass
import io
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]


@dataclass(frozen=True)
class Credentials:
    name: str
    mac: bytes
    key: bytes
    blob: bytes


def decode_hex(value, size, field, allow_separators=False):
    if not isinstance(value, str):
        raise ValueError(f"{field} must be a hexadecimal string")
    cleaned = re.sub(r"[:\-\s]", "", value) if allow_separators else value.strip()
    if len(cleaned) != size * 2 or re.fullmatch(r"[0-9a-fA-F]+", cleaned) is None:
        raise ValueError(f"{field} must contain exactly {size} bytes of hexadecimal")
    return bytes.fromhex(cleaned)


def one_field(data, *names):
    present = [data[n] for n in names if n in data]
    if len(present) != 1:
        raise ValueError(f"Supply exactly one of: {', '.join(names)}")
    return present[0]


def parse_credentials(data):
    if not isinstance(data, dict):
        raise ValueError("Credentials must be a JSON object")
    name = data.get("name", "PaperCatch")
    if not isinstance(name, str) or re.fullmatch(r"[A-Za-z0-9 _-]{1,15}", name) is None:
        raise ValueError("name must be 1-15 ASCII letters, digits, spaces, underscores or hyphens")
    mac = decode_hex(one_field(data, "bluetooth", "mac"), 6, "Bluetooth address", True)
    key = decode_hex(one_field(data, "device", "device_key", "dkey"), 16, "Device key")
    blob = decode_hex(one_field(data, "blob"), 256, "Authentication blob")
    if mac == bytes(6) or mac == b"\xff" * 6 or mac[0] & 1:
        raise ValueError("Bluetooth address must be a nonzero unicast address")
    if key in (bytes(16), b"\xff" * 16) or blob in (bytes(256), b"\xff" * 256):
        raise ValueError("Device key and blob cannot be empty/erased placeholders")
    return Credentials(name, mac, key, blob)


def credential_csv(credentials):
    stream = io.StringIO(newline="")
    writer = csv.writer(stream, lineterminator="\n")
    writer.writerows([
        ["key", "type", "encoding", "value"],
        ["pgpsecret", "namespace", "", ""],
        ["name", "data", "string", credentials.name],
        ["mac", "data", "hex2bin", credentials.mac.hex()],
        ["dkey", "data", "hex2bin", credentials.key.hex()],
        ["blob", "data", "hex2bin", credentials.blob.hex()],
    ])
    return stream.getvalue()


def secret_partition(table=ROOT / "partitions.csv"):
    rows = []
    for row in csv.reader(table.read_text().splitlines()):
        if not row or row[0].lstrip().startswith("#"):
            continue
        name, kind, subtype, offset, size = [item.strip() for item in row[:5]]
        rows.append((name, kind, subtype, int(offset, 0), int(size, 0)))
    secret = [r for r in rows if r[0] == "pgpsecret"]
    if len(secret) != 1 or secret[0][1:3] != ("data", "nvs"):
        raise ValueError("Expected exactly one pgpsecret NVS partition")
    _, _, _, start, size = secret[0]
    if start % 4096 or size < 0x3000 or size % 4096 or start < 0x9000 or start + size > 0x1000000:
        raise ValueError("Invalid pgpsecret flash bounds or alignment")
    if any(name != "pgpsecret" and start < pos + length and pos < start + size
           for name, _, _, pos, length in rows):
        raise ValueError("pgpsecret overlaps another partition")
    return start, size


def generate_image(credentials, output, size):
    from esp_idf_nvs_partition_gen import nvs_partition_gen
    output = Path(output).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    # The generator needs a CSV file. Keep this temporary plaintext copy beside
    # the private image and remove it immediately, including on failure.
    with tempfile.TemporaryDirectory(prefix="nvs-", dir=output.parent) as temp:
        source = Path(temp) / "input.csv"
        source.write_text(credential_csv(credentials), encoding="ascii")
        args = argparse.Namespace(input=str(source), output=str(output), size=hex(size),
                                  version=2, outdir=str(output.parent))
        nvs_partition_gen.generate(args)
    if output.stat().st_size != size:
        raise ValueError("Generated NVS image has the wrong size")


def flash_command(port, image, offset):
    return [sys.executable, "-m", "esptool", "--chip", "esp32s3", "--port", port,
            "write_flash", hex(offset), str(Path(image).resolve())]


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("credentials", type=Path)
    parser.add_argument("--output", type=Path, default=ROOT / ".secrets" / "pgpsecret.bin")
    parser.add_argument("--port", help="Write the generated credential partition to this serial port")
    parser.add_argument("--validate-only", action="store_true", help="Validate without writing any files or hardware")
    args = parser.parse_args(argv)
    try:
        credentials = parse_credentials(json.loads(args.credentials.read_text(encoding="utf-8-sig")))
        offset, size = secret_partition()
        if args.validate_only:
            print("Credential structure is valid. Authenticity requires a game connection.")
            return 0
        if args.output.resolve() == args.credentials.resolve():
            raise ValueError("Output must not overwrite the input credentials")
        generate_image(credentials, args.output, size)
        print(f"Created {args.output} ({size} bytes). Keep this image private.")
        if args.port:
            subprocess.run(flash_command(args.port, args.output, offset), check=True)
        else:
            print("No hardware written. Add --port COM7 (or your serial port) to provision.")
        return 0
    except (ValueError, OSError, ImportError) as exc:
        # JSONDecodeError does not quote the secret input; other validation
        # messages contain field names and sizes only.
        print(f"Provisioning failed: {exc}", file=sys.stderr)
        return 2
    except subprocess.CalledProcessError:
        print("Serial write failed. Check the port and download mode, then retry.", file=sys.stderr)
        return 3


if __name__ == "__main__":
    raise SystemExit(main())
