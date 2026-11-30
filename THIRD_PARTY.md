# Source records

## PGPemu

The project contains PGPemu source from [shortcuts/pgpemu](https://github.com/shortcuts/pgpemu).
The source revision is [`f98f42df5b2f6f8f1f88cdf2f46b1a5bdc920245`](https://github.com/shortcuts/pgpemu/commit/f98f42df5b2f6f8f1f88cdf2f46b1a5bdc920245).
The copyright holders are Yohanes Nugroho, spezifisch, and shortcuts.
The full license notice is in `components/pgpemu/LICENSE`.

The project keeps source and test data from `pgpemu-esp32/main`.
The PaperColor interface replaces the C3 entry point, component CMake file, GPIO drivers, and board Kconfig.
The C3 ADC driver stays available for host tests.
The firmware does not compile this ADC driver.
Unused board input headers and the manual certificate test are omitted.

Local changes include these items:

- Explicit assignment of the Bluetooth MAC.
- Removal of Classic BT memory release on the S3.
- Protocol callback protection and an event hook for session counts.
- Disabled Bluetooth credential export.
- Tests for truncated NVS credential fields.
- Portable initialization of NVS handles.
- Paper Catch version and OTA project identifiers.
- Xtensa crash-report mapping and a host test.
- A catch cooldown for each connection.
- Button presses with catch or spin action types.
- Parser and scheduler tests.
- Numeric diagnostic events for prompts, settings, and response decisions.
- A disconnect-all operation and the legacy BLE advertising API.
- Shared settings operations for physical buttons and companion commands.
- Retry of settings writes after a failed write or commit.
- Lifetime count writes across disconnects and cleanup when a phone is forgotten.
- Phone records available for retry after failed erase or index writes.
- Companion diagnostics without authentication keys, challenges, or nonces.

The PGPemu provisioning operation stays in the protocol code.
The default firmware loads the shared credential set.
Thus, the USB importer is the procedure for custom credentials.

The PGPemu Android application and website are not in this repository.
The [native test instructions](components/pgpemu/src/pc/README.md) apply to the Paper Catch test program.

## M5Stack libraries

The bootstrap program downloads these source revisions into ignored component directories.

| Library | Revision | License |
| --- | --- | --- |
| [M5Unified](https://github.com/m5stack/M5Unified) | `96576a14247ddc935149145aa6b51943464120f1` | MIT |
| [M5GFX](https://github.com/m5stack/M5GFX) | `28d47949bdc84f30881623476f555398e2194313` | MIT and internal notices |

Each source copy keeps the applicable license files.
M5GFX contains LovyanGFX, fonts, and image codecs with applicable license notices.
The notices are necessary in source and binary distributions, as specified by the applicable licenses.

## Hardware and import format

The [PaperColor instructions](https://docs.m5stack.com/en/core/PaperColor) specify the hardware, refresh interval, and download mode.
The importer accepts the `bluetooth`, `device`, and `blob` field names from [SUOTA](https://github.com/Jesus805/Suota-Go-Plus/blob/master/Client/suota_pgp/suota_pgp/suota_pgp.Android/Services/FileManager.cs).
The project does not contain credential extraction code.
The GO Plus + protocol is not available in this firmware.

## Screen assets

Liberation Sans 2.1.5 supplies the font data with SIL OFL 1.1.
Lucide 0.468.0 supplies the footprint icon with the ISC license.
The source files and license notices are in `assets/ui/`.
The compiled bitmap data is in `main/ui_assets.h`.

The game icons are from PokeMiners revision `db10df75d6f6f92018d9786af0aecc238fecc4ef`.
Pokémon / Niantic keep ownership of this artwork.
The software license does not give rights to the game artwork.
The [asset records](assets/ui/README.md) identify the files and their sources.

## Shared credential set

The source is [the comment from TheAchroma](https://www.reddit.com/r/pokemongodev/comments/1v86kjn/comment/p6da46l/).
The file `config/shared-go-plus.json` contains this credential set and its source link.
The Bluetooth address, device key, and authentication blob have no changes.
The local display name is `PaperCatch`.

`tools/generate_shared_credentials.py` validates this file and makes a C header in the compilation directory.
Private `.secrets/` exports are not compilation inputs.
The loader first selects a credential set in device memory if the read is correct and the MAC is nonzero.
When the loader selects the shared set, it copies the set into RAM.
The loader does not replace saved records.

## Game audio

The sound selection uses the [Pokémon GO soundboard](https://www.101soundboards.com/boards/1063453-pokemon-go-sfx).
Three source clips are from user downloads.
Four source clips are from PokeMiners revision `db10df75d6f6f92018d9786af0aecc238fecc4ef`.
The [audio asset records](assets/audio/README.md) and manifest identify each source, conversion, and file hash.

The Pokémon Company and Niantic keep ownership of these game sounds.
The software license does not give rights to the sound assets.
