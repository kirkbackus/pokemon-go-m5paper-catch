"""Compile the explicitly public default identity into a C header.

The source is config/shared-go-plus.json. No private export is discovered or read.
Both ESP-IDF and PlatformIO invoke this at configuration time.
"""
import argparse
import json
from pathlib import Path

if __package__:
    from .provision import parse_credentials
else:
    from provision import parse_credentials


def generate(source, output):
    credentials = parse_credentials(json.loads(Path(source).read_text(encoding="utf-8-sig")))
    chunks = ["// Generated from config/shared-go-plus.json; intentionally public.\n"
              "#pragma once\n#include <stdint.h>\n",
              "static const char SHARED_GO_PLUS_NAME[16] = " + json.dumps(credentials.name) + ";\n"]
    for name, data in [("MAC", credentials.mac), ("KEY", credentials.key), ("BLOB", credentials.blob)]:
        chunks.append(f"static const uint8_t SHARED_GO_PLUS_{name}[{len(data)}] = {{\n")
        chunks.extend("    " + ", ".join(f"0x{b:02x}" for b in data[i:i + 16]) + ",\n"
                      for i in range(0, len(data), 16))
        chunks.append("};\n")
    output = Path(output)
    content = "".join(chunks)
    output.parent.mkdir(parents=True, exist_ok=True)
    if not output.exists() or output.read_text(encoding="ascii") != content:
        output.write_text(content, encoding="ascii", newline="\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    try:
        generate(args.source, args.output)
    except (ValueError, OSError) as error:
        parser.exit(1, f"Invalid public credential configuration: {error}\n")


if __name__ == "__main__":
    main()
