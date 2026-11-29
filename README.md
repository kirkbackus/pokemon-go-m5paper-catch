# Paper Catch

Paper Catch is firmware for the **M5Stack PaperColor (C151)**.
The firmware catches Pokémon and spins PokéStops.
The screen shows the catch count, catch rate, and spin count.

The project uses [PGPemu](https://github.com/shortcuts/pgpemu) and an interface for the PaperColor hardware.

> The default firmware contains a [shared credential set](config/shared-go-plus.json).
> A credential import is not necessary.
> The firmware first selects a credential set in device memory if all fields are available and the MAC is nonzero.

<img src="docs/images/trainer-card.png" alt="Paper Catch 0.8.2 screen with button color marks, counts, catch rate, and catch and spin settings" width="280">

The figure shows the 0.8.2 interface with example data.

## Functions

- Automatic catch attempts with Poké Balls.
- Automatic PokéStop spins.
- Session counts, lifetime counts, and a catch-rate ring.
- Three buttons with color marks and status LEDs.
- Pokémon GO audio cues for targets, sent responses, and outcomes.
- A catch cooldown with a `WAIT` state.
- Battery data and a charge indication.
- Settings for each phone and a maximum of four game connections.
- A companion application for settings, diagnostics, and firmware updates.
- A diagnostic journal in flash memory with USB export.

## Project status

| Item | Record |
| --- | --- |
| Source and compiled firmware | **0.8.2** |
| Renderer tests (0.8.2) | **22 screens and 330 input combinations: `PASS`** |
| Native tests (0.8.2) | **21 test suites: `PASS`** |
| Python tests (0.8.2) | **20 tests: `PASS`** |
| Last USB installation with a verification record | **0.8.2** |

The user accepted the 0.8.2 button color marks on November 29, 2026.
Tests during game operation stay necessary.

The [test records](docs/build-validation.md) give the results for each version.
The [hardware checklist](docs/hardware-validation.md) contains the remaining tests.

## Necessary equipment and software

- An [M5Stack PaperColor C151](https://docs.m5stack.com/en/core/PaperColor) with 16 MB flash memory and 8 MB PSRAM.
- A USB data cable.
- Python 3.10 or a subsequent version, and Git.
- Pokémon GO on a compatible phone.

A microSD card is not necessary.
A custom credential export is not necessary for the default firmware.

## Installation

### Get the source

1. Download the repository.

   ```sh
   git clone https://github.com/kirkbackus/pokemon-go-m5paper-catch.git
   ```

2. Open the repository directory.

   ```sh
   cd pokemon-go-m5paper-catch
   ```

Enter the commands in the repository directory.
The commands use `COM7` as an example.
Use the USB port name for your device.
Linux can use `/dev/ttyACM0`.
macOS can use a name such as `/dev/cu.usbmodem...`.

### Compile the firmware

1. Install the Python packages.

   ```sh
   python -m pip install -r tools/requirements.txt
   ```

2. Compile the firmware.

   ```sh
   python -m platformio run -e papercolor
   ```

The first compilation downloads the specified M5Stack libraries and the ESP-IDF 5.4.0 toolchain.
The firmware image is `.pio/build/papercolor/firmware.bin`.

### Install the firmware through USB

1. Connect the PaperColor to the computer with a USB data cable.
2. Get the USB port name.

   ```sh
   python -m platformio device list
   ```

3. Install the firmware.

   ```sh
   python -m platformio run -e papercolor -t upload --upload-port COM7
   ```

If the list does not show the device, hold the power button for approximately 3 seconds.
This step starts [download mode](https://docs.m5stack.com/en/core/PaperColor).

Usual firmware updates keep the saved credentials, bonds, settings, and lifetime counts.
These updates also keep the diagnostic journal.
A full erase removes these records.
A restart sets the session counts to zero.

### Connect Pokémon GO

1. In Pokémon GO, open **Settings**.
2. Open **Connected Devices and Services**.
3. Open **Accessory Devices**.
4. Select **Pokémon GO Plus**.
5. Complete the pairing prompt on the phone.

One game connection is the default setting.
The companion application can increase the number of game connections.

## Operation

### Buttons

The positions in this table apply when the screen faces you and the USB connector is at the bottom.

| Button | Position and color | Push one time | Hold |
| --- | --- | --- | --- |
| A | Top left, green | Change the automatic catch setting | 1.5 seconds: change sound between on and off |
| B | Bottom left, blue | Change the automatic spin setting | 3 seconds: enable OTA for 2 minutes |
| C | Top center, yellow | Change between session and lifetime counts | 2 seconds: stop or start Bluetooth advertising |

Short clicks on buttons A and B change the automatic settings for all connected game phones.
The firmware saves the settings for each phone.
The companion application can change the settings for one phone.

A Bluetooth pause closes the game connections and stops advertising.
A second hold on button C starts advertising again.
A pause is temporary unless the companion application saves the global setting.

### Screen and LEDs

The green and blue color marks on the left edge identify buttons A and B.
The yellow color mark at the top identifies button C.
The [screen asset instructions](assets/ui/README.md#button-color-marks) give the mark dimensions and positions.

The Poké Ball icon identifies the catch count.
The footprint icon identifies the flee count.
The PokéStop icon identifies the spin count.
The catch rate is the catch count divided by the sum of catches and flees.
An em dash identifies a value that is not available.

The catch and spin areas show `ON`, `OFF`, `MIXED`, or `WAIT`.
The green and blue areas below the counts show white icons and setting text.
The yellow area gives the button C instructions.
`MIXED` can identify different phone settings or the mode for new Pokémon only.
`WAIT` identifies a catch cooldown on one or more phones.
The status text gives the number of phones in a cooldown.

Usual count and battery updates use an interval of **5 minutes**.
A button input or status change can cause an update before the usual interval.
The minimum interval between screen updates is **35 seconds**.
The panel refresh time is approximately [15 to 30 seconds](https://docs.m5stack.com/en/core/PaperColor).
Bluetooth and the buttons continue to operate during a panel refresh.

The status LED stays blue before a connection and green after a game connection.
It flashes green when the game finds a Pokémon and blue when the game finds a PokéStop.
A physical button input causes a white pulse on this LED.

The other LED shows the automatic button response and game outcome.

| Activity LED | Meaning |
| --- | --- |
| White | The Bluetooth stack accepted a button notification |
| Green | Pokémon caught |
| Blue | Items received from a PokéStop |
| Red | Pokémon fled |
| Amber | Error, skipped response, canceled response, or missing outcome |
| Short amber pulses | Catch cooldown, when no other activity indication is active |
| Off | No activity indication, or LEDs disabled |

White starts after the send, not when the scheduler queues a response.
Outcomes use approximately 2 seconds.
A missing outcome after 15 seconds causes amber and a `response_timeout` journal event.
The [LED guide](docs/led-debugging.md) gives the sequence and timing details.

### Audio cues

Sound is enabled by default.
The master volume is 200 on a scale from 0 to 255.
The cues use Pokémon GO sound effects.
Different sounds identify Pokémon prompts, PokéStop prompts, accepted button notifications, catches, items, and flees.

The game error sound identifies a warning, with a minimum interval of 10 seconds between warning cues.
Hold button A for 1.5 seconds to change sound between on and off.
The saved sound setting stays after a restart.
The [audio guide](docs/audio-cues.md) gives all cues and USB sound commands.

### Catch cooldown

A red balls/range signal after a recent catch attempt can start a catch cooldown.
More errors increase the interval to 30 seconds, 1 minute, 2 minutes, and 5 minutes.
The maximum interval is 5 minutes.
Spin settings do not change.
Other phones continue to operate.

After the interval, a new game notification can cause a different catch attempt.
The `PGP_EVENT_CAUGHT` event sets the cooldown level to zero.
A manual catch-setting change also removes the cooldown.
A spin result does not show which items the phone received.
Thus, a spin result does not remove the catch cooldown.

The cooldown starts immediately.
The screen shows `WAIT` at the next screen update.
The first 30-second interval can end before the screen changes.

### Counts and limits

Session counts include all phones since the last restart.
Lifetime counts include remembered phones and use NVS.
The firmware saves pending counts after 16 counted events, approximately each minute, on disconnect, and before a controlled restart.
Sudden power loss can remove pending counts.

The Forget Pairings function removes the bonds, settings, counts, and diagnostic journal.
This function keeps the custom credential set.
The function to forget one phone removes the lifetime counts for that phone.

The accessory protocol gives event signals.
The protocol does not give Pokémon names, CP, IVs, shiny status, or remaining ball counts.
A balls/range signal can identify no Poké Balls or a PokéStop that is out of range.
The game selects the target.
The firmware cannot select PokéStops before Pokémon.

GO Plus + authentication and Great/Ultra Ball selection are not available.

## Firmware updates

For a USB update, use the compilation and USB installation procedures above.
For a companion update, use this procedure:

1. Hold button B for 3 seconds.
2. In the companion application, select the Paper Catch `firmware.bin` image for this board.
3. Upload the image during the 2-minute update interval.

The OTA service examines the `paper_catch` project identifier.
A new image confirms its operation after 60 seconds.
The OTA system can load the previous image after an error during start.

## Credential sets

The default credential set is in [config/shared-go-plus.json](config/shared-go-plus.json).
The source is [the comment from TheAchroma](https://www.reddit.com/r/pokemongodev/comments/1v86kjn/comment/p6da46l/).
The user report identifies catches and spins with this set.
Credential generation uses the specified public JSON file.
Custom `.secrets/` files are not compilation inputs.

Default firmware images use the same Bluetooth address.
The loader first selects a credential set in `pgpsecret` if the read is correct and the MAC is nonzero.
If the read has an error or the MAC is zero, the loader copies the shared set into RAM.
The loader does not change saved credential records.
The NVS system initializes the partition during start.

### Install a custom credential set

This procedure is optional.
The default firmware can operate without this procedure.

1. Put the custom values in `.secrets/credentials.json` with the format below.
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
Without `--port`, the importer makes a local image and does not write to the device.
Format validation shows the structure only.
A game connection test is necessary.
The default firmware has a credential set.
Thus, the companion provisioning function is not the custom import method.

<details>
<summary>Custom credential JSON format</summary>

The example values are placeholders, not a credential set.

```json
{
  "name": "PaperCatch",
  "bluetooth": "YOUR_6_BYTE_BLUETOOTH_ADDRESS",
  "device": "YOUR_16_BYTE_DEVICE_KEY_AS_HEX",
  "blob": "YOUR_256_BYTE_AUTHENTICATION_BLOB_AS_HEX"
}
```

The `name` field is optional.
The permitted characters are ASCII letters, digits, spaces, underscores, and hyphens.
The length is 1 to 15 characters.

The field `mac` can replace `bluetooth`.
The field `device_key` or `dkey` can replace `device`.
Use only one field name for each value.
Keep the byte sequence of the source credential set.

Keep custom exports and `.secrets/pgpsecret.bin` in the ignored `.secrets/` directory.
Do not put custom credentials in issues, logs, or pull requests.
Only the specified public credential set is part of the firmware source.
The firmware disables Bluetooth credential export.

</details>

## Development and validation

1. Do the Python tests.

   ```sh
   python -m unittest discover -s tests -v
   ```

2. Do the native tests.

   ```sh
   python tools/test_native.py
   ```

The native tests use Clang or GCC and a native linker.
On Windows, the tests also use Visual Studio C++ Build Tools.
The tests include protocol code, storage, connections, button timing, catch cooldowns, credential selection, and screen intervals.

### Screen tests

1. Install the optional Python packages.

   ```sh
   python -m pip install -r tools/requirements-ui.txt
   ```

2. Do the renderer tests.

   ```sh
   python tools/preview_ui.py
   ```

The images are in `.cache/firmware-ui/`.
The [asset instructions](assets/ui/README.md) identify the font and icon sources.
Tests on the device stay necessary.

## Diagnostic journal

The firmware records a maximum of 2,048 diagnostic events in NVS.
The journal includes button inputs, setting changes, game prompts, response decisions, and catch cooldowns.
The journal replaces the oldest block when the ring is full.
It contains numeric event data without credential values or packet contents.

The usual flash-write interval is 10 seconds.
A sudden power loss can remove recent pending records.
Each record has a boot identifier and elapsed milliseconds for that boot.
The records do not have calendar dates.

1. Connect the device with a USB data cable.
2. Close other USB monitors.
3. Export the journal.

   ```sh
   python tools/diagnostics.py --port COM7 --output .cache/papercolor-diagnostics.jsonl
   ```

The program opens the port without a reset request.
The export includes saved records and pending records in RAM.
The [diagnostic instructions](docs/diagnostics.md) give the fields, limits, and inspection procedure.

## Documentation

- [Architecture](docs/architecture.md): components and data flow.
- [Test records](docs/build-validation.md): versions, results, and image hashes.
- [Hardware checklist](docs/hardware-validation.md): procedures for the device.
- [Diagnostic instructions](docs/diagnostics.md): journal records and USB export.
- [LED guide](docs/led-debugging.md): target, response, and outcome signals.
- [Audio guide](docs/audio-cues.md): sound meanings, mute control, and USB sound test.
- [Source records](THIRD_PARTY.md): component revisions and license information.
- [Documentation rules](docs/writing-guide.md): ASD-STE100 rules and project terminology.

## Problem reports and contributions

For problem reports, give the board model, firmware version, phone OS, and steps to reproduce the problem.
Remove custom credentials from the USB logs before you share them.

To read the USB logs, enter this command:

```sh
python -m platformio device monitor --port COM7 --baud 115200
```

In a pull request, give the change and the related test results.
For a screen change, include new example images.
The [hardware checklist](docs/hardware-validation.md) contains the remaining manual tests.

## License and source

The software license is [BSD 2-Clause](LICENSE).
The project uses [PGPemu](https://github.com/shortcuts/pgpemu),
[M5Unified](https://github.com/m5stack/M5Unified), and [M5GFX](https://github.com/m5stack/M5GFX).

Each font, icon, and software component has license conditions.
Game artwork also has ownership conditions.
The [source records](THIRD_PARTY.md) and [asset records](assets/ui/README.md) identify these conditions.
