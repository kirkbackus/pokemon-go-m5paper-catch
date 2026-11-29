import json
from pathlib import Path
import tempfile
import unittest
from tools.generate_shared_credentials import generate

ROOT = Path(__file__).resolve().parents[1]


class SharedCredentialBuildTests(unittest.TestCase):
    def test_checked_in_default_generates_without_a_private_export(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            # Simulate a checkout containing only the public config, with no .secrets directory.
            source = root / "config/shared-go-plus.json"
            source.parent.mkdir()
            source.write_bytes((ROOT / "config/shared-go-plus.json").read_bytes())
            output = root / "build/shared_go_plus.h"
            generate(source, output)
            header = output.read_text(encoding="ascii")
            self.assertIn("SHARED_GO_PLUS_NAME[16]", header)
            self.assertIn("SHARED_GO_PLUS_MAC[6]", header)
            self.assertIn("SHARED_GO_PLUS_KEY[16]", header)
            self.assertIn("SHARED_GO_PLUS_BLOB[256]", header)
            self.assertFalse((root / ".secrets").exists())
            original_time = output.stat().st_mtime_ns
            generate(source, output)
            self.assertEqual(original_time, output.stat().st_mtime_ns)

    def test_bad_public_config_fails_before_replacing_a_valid_header(self):
        data = json.loads((ROOT / "config/shared-go-plus.json").read_text(encoding="utf-8"))
        with tempfile.TemporaryDirectory() as directory:
            source, output = Path(directory) / "bad.json", Path(directory) / "shared_go_plus.h"
            output.write_text("known-good-header", encoding="ascii")
            for field, bad_value in [("bluetooth", "00:00:00:00:00:00"),
                                     ("device", "ff" * 16), ("blob", "aa" * 255)]:
                with self.subTest(field=field):
                    source.write_text(json.dumps({**data, field: bad_value}), encoding="utf-8")
                    with self.assertRaises(ValueError):
                        generate(source, output)
                    self.assertEqual(output.read_text(), "known-good-header")


if __name__ == "__main__":
    unittest.main()
