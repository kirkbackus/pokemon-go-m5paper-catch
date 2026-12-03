# Paper Catch

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/brand/paper-catch-logo-on-dark.svg">
  <img src="assets/brand/paper-catch-logo.svg" alt="Paper Catch logo" width="460">
</picture>

Paper Catch is firmware for the **M5Stack PaperColor (C151)**.
It automatically catches Pokémon with Poké Balls and spins PokéStops.
The screen shows session and lifetime counts, catch rate, and battery data.
[PGPemu](https://github.com/shortcuts/pgpemu) provides the accessory protocol and companion application interface.

[Project website](https://kirkbackus.github.io/pokemon-go-m5paper-catch/) · [Setup](#quick-start) · [Documentation](#documentation)

<img src="docs/images/trainer-card.png" alt="Paper Catch 0.8.2 screen with button color marks, counts, catch rate, and catch and spin settings" width="280">

The figure shows the 0.8.2 interface with example data.

> Default firmware includes a [shared credential set](config/shared-go-plus.json). No credential import is necessary.

Version **0.8.2** has passed compilation, automated tests, and USB installation.
See the [test records](docs/build-validation.md) and remaining [hardware tests](docs/hardware-validation.md).

## Quick start

You need a [PaperColor C151](https://docs.m5stack.com/en/core/PaperColor), a USB data cable, Python 3.10 or later, Git, and Pokémon GO.
A microSD card is not necessary.

### Build and install

Connect the PaperColor with a USB data cable.
Get the source, install the dependencies, and compile the firmware:

```sh
git clone https://github.com/kirkbackus/pokemon-go-m5paper-catch.git
cd pokemon-go-m5paper-catch
python -m pip install -r tools/requirements.txt
python -m platformio run -e papercolor
python -m platformio device list
```

Replace `COM7` with the listed device port.
Linux can use `/dev/ttyACM0`.
macOS can use `/dev/cu.usbmodem...`.

```sh
python -m platformio run -e papercolor -t upload --upload-port COM7
```

If the device is missing, hold the power button for approximately 3 seconds to start [download mode](https://docs.m5stack.com/en/core/PaperColor).
The firmware image is `.pio/build/papercolor/firmware.bin`.

### Pair with Pokémon GO

1. Open **Settings → Connected Devices and Services → Accessory Devices** in Pokémon GO.
2. Select **Pokémon GO Plus**.
3. Complete the pairing prompt on your phone.

One game connection is enabled by default.
The companion application supports settings for each phone and a maximum of four game connections.

## Usage

### Buttons

Positions apply with the screen facing you and the USB connector at the bottom.

| Button | Position and color | Press | Hold |
| --- | --- | --- | --- |
| A | Top left, green | Change automatic catch | 1.5 seconds: sound on/off |
| B | Bottom left, blue | Change automatic spin | 3 seconds: enable firmware updates for 2 minutes |
| C | Top center, yellow | Session/lifetime counts | 2 seconds: pause/resume Bluetooth |

A and B presses change the saved settings for all connected game phones.
Use the companion application to change one phone.
A Bluetooth pause disconnects the phones and stops advertising.

### Display and feedback

- `ON` / `OFF`: automatic catch or spin setting.
- `MIXED`: different phone settings, or the mode for new Pokémon only.
- `WAIT`: a catch cooldown. Enabled spins and other phones continue to operate.

Counts and battery normally update every **5 minutes**, with at least **35 seconds** between screen updates.
A button input or status change can cause an earlier update.
The firmware skips updates when the displayed content is unchanged.
Changes to the displayed connection minutes still cause normal updates.
A panel refresh takes approximately **15 to 30 seconds**.
Bluetooth and buttons continue to operate during refreshes.

The status LED is blue before a connection and green after a game connection.
LEDs and audio cues identify targets, sent responses, and outcomes.
Sound is enabled by default.
See the [LED guide](docs/led-debugging.md) and [audio guide](docs/audio-cues.md) for cue meanings.

### Counts and limits

Session counts reset after a restart.
Lifetime counts include remembered phones.
Sudden power loss can remove unsaved counts.

GO Plus + authentication and Great/Ultra Ball selection are not available.
The accessory cannot report Pokémon names, CP, IVs, shiny status, or remaining ball counts.
Pokémon GO selects targets.

## Firmware updates

For USB updates, repeat the build and upload commands above.
For a companion update, hold B for 3 seconds.
Upload `.pio/build/papercolor/firmware.bin` during the 2-minute update interval.

Usual updates keep saved credentials, bonds, settings, lifetime counts, and the diagnostic journal.
A full erase removes these records.
See the [usage reference](docs/usage.md) for update checks and other saved-data behavior.

## Documentation

- [Usage reference](docs/usage.md): screen details, multiple phones, cooldowns, saved data, and updates.
- [Credential sets](docs/credentials.md): shared credentials and optional custom import.
- [Diagnostics](docs/diagnostics.md): journal export and event inspection.
- [Development](docs/development.md): test commands, USB logs, and contributions.
- [Architecture](docs/architecture.md): components and data flow.
- [Test records](docs/build-validation.md) and [hardware checklist](docs/hardware-validation.md): results and remaining device tests.
- [Documentation rules](docs/writing-guide.md): language rules and project terminology.

## License

[BSD 2-Clause](LICENSE).
See [THIRD_PARTY.md](THIRD_PARTY.md), [screen assets](assets/ui/README.md), and [audio assets](assets/audio/README.md) for source and license conditions.
