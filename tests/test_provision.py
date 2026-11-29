import csv
import io
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
from tools import provision


def fixture():
    # Synthetic test values; never a working donor identity.
    return {"bluetooth": "02:11:22:33:44:55", "device": bytes(range(16)).hex(),
            "blob": bytes(range(256)).hex()}


class ProvisionTests(unittest.TestCase):
    def test_suota_export_preserves_byte_order(self):
        c = provision.parse_credentials(fixture())
        self.assertEqual(c.mac, bytes.fromhex("021122334455"))
        self.assertEqual(c.key, bytes(range(16)))
        self.assertEqual(c.blob, bytes(range(256)))

    def test_csv_matches_firmware_namespace(self):
        c = provision.parse_credentials(fixture())
        rows = list(csv.reader(io.StringIO(provision.credential_csv(c))))
        self.assertEqual(rows[1], ["pgpsecret", "namespace", "", ""])
        self.assertEqual(rows[3][0:3], ["mac", "data", "hex2bin"])
        self.assertEqual(rows[4][3], c.key.hex())
        self.assertEqual(rows[5][3], c.blob.hex())

    def test_invalid_fields_do_not_echo_credentials(self):
        for key in ("bluetooth", "device", "blob"):
            for value in (None, "private-not-hex", "ff", "ab" * 257):
                data = fixture()
                data[key] = value
                with self.subTest(key=key, value=type(value)):
                    with self.assertRaises(ValueError) as error:
                        provision.parse_credentials(data)
                    self.assertNotIn("private-not-hex", str(error.exception))

    def test_invalid_identity_and_name(self):
        for mac in ("00" * 6, "ff" * 6, "01" * 6):
            data = fixture() | {"bluetooth": mac}
            with self.assertRaises(ValueError): provision.parse_credentials(data)
        for name in ("", "a" * 16, "x\x00y", "Pokémon", "a,b"):
            with self.assertRaises(ValueError): provision.parse_credentials(fixture() | {"name": name})

    def test_aliases_and_duplicate_fields(self):
        data = fixture()
        data["mac"] = data.pop("bluetooth")
        data["device_key"] = data.pop("device")
        provision.parse_credentials(data)
        data["bluetooth"] = data["mac"]
        with self.assertRaises(ValueError): provision.parse_credentials(data)

    def test_partition_bounds_and_flash_command(self):
        self.assertEqual(provision.secret_partition(), (0x29000, 0x4000))
        command = provision.flash_command("COM7", "test.bin", 0x29000)
        self.assertEqual(command[-3:-1], ["write_flash", "0x29000"])
        self.assertNotIn("erase_flash", command)
        with tempfile.TemporaryDirectory() as temp:
            table = Path(temp) / "partitions.csv"
            table.write_text("pgpsecret,data,nvs,0x9000,0x4000,\nnvs,data,nvs,0xa000,0x4000,\n")
            with self.assertRaises(ValueError): provision.secret_partition(table)

    def test_validate_only_never_writes_or_flashes(self):
        with tempfile.TemporaryDirectory() as temp:
            source = Path(temp) / "input.json"
            source.write_text(json.dumps(fixture()))
            with patch.object(provision, "generate_image") as generate, patch.object(provision.subprocess, "run") as run:
                self.assertEqual(provision.main([str(source), "--validate-only", "--port", "COM7"]), 0)
                generate.assert_not_called()
                run.assert_not_called()

    def test_real_nvs_generator(self):
        with tempfile.TemporaryDirectory() as temp:
            image = Path(temp) / "secrets.bin"
            c = provision.parse_credentials(fixture())
            provision.generate_image(c, image, 0x4000)
            binary = image.read_bytes()
            self.assertEqual(len(binary), 0x4000)
            self.assertIn(c.mac, binary)
            self.assertIn(c.key, binary)
            self.assertIn(c.blob, binary)
            self.assertEqual(list(Path(temp).iterdir()), [image])


if __name__ == "__main__":
    unittest.main()
