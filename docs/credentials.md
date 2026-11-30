# Credential sets

Default firmware includes the public credential set in [config/shared-go-plus.json](../config/shared-go-plus.json).
A custom import is optional.
The source is [TheAchroma's comment](https://www.reddit.com/r/pokemongodev/comments/1v86kjn/comment/p6da46l/).
The user report identifies catches and spins with this set.

## Credential selection

Default firmware images use the same Bluetooth address.
The loader first selects saved credentials in `pgpsecret` if all fields have the correct lengths and the MAC is nonzero.
If a field is missing, a length is incorrect, or the MAC is zero, the loader copies the shared set into RAM.
It does not change saved credential records.
NVS initializes the partition during start.

Credential generation uses the specified public JSON file.
Custom `.secrets/` files are not compilation inputs.
The [architecture guide](architecture.md#credential-selection) describes the loader and header generation.

## Install a custom credential set

Enter these commands in the repository directory.
Replace `COM7` with the device's USB port.

1. Put your custom values in `.secrets/credentials.json` with the format below.
2. Validate the file.

   ```sh
   python tools/provision.py .secrets/credentials.json --validate-only
   ```

3. Import the credential set.

   ```sh
   python tools/provision.py .secrets/credentials.json --port COM7
   ```

4. Restart the device.

The importer writes only the `pgpsecret` partition.
Without `--port`, it makes a local image and does not write to the device.
Format validation examines structure only.
A game connection test is necessary.

Default firmware already has an active credential set.
Use the USB importer for custom credentials.
Companion provisioning is unavailable while a credential set is active.

## JSON format

The example values are placeholders, not a credential set.

```json
{
  "name": "PaperCatch",
  "bluetooth": "YOUR_6_BYTE_BLUETOOTH_ADDRESS",
  "device": "YOUR_16_BYTE_DEVICE_KEY_AS_HEX",
  "blob": "YOUR_256_BYTE_AUTHENTICATION_BLOB_AS_HEX"
}
```

The optional `name` field permits 1 to 15 ASCII letters, digits, spaces, underscores, or hyphens.

| Value | Field | Permitted alternatives |
| --- | --- | --- |
| 6-byte Bluetooth address | `bluetooth` | `mac` |
| 16-byte device key | `device` | `device_key` or `dkey` |
| 256-byte authentication blob | `blob` | None |

Use only one field name for each value.
Keep the byte sequence of the source credential set.

## Custom credential files

Keep custom exports and `.secrets/pgpsecret.bin` in the ignored `.secrets/` directory.
Do not put custom credentials in issues, logs, or pull requests.
Only the specified public credential set is part of the firmware source.
The firmware disables Bluetooth credential export.
