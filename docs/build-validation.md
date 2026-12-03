# Test records

The first project tests occurred on November 25, 2026.
The latest firmware compilation record is from December 3, 2026.
These records identify results at the time of each test.

## Current results

The source and compiled firmware are version **0.8.2**.
The firmware image is `.pio/build/papercolor/firmware.bin`.

| Test | Result |
| --- | --- |
| Firmware compilation | `PASS`, ESP-IDF 5.4.0 and Xtensa GCC 14.2.0 |
| Native tests | 23 test suites: `PASS`, December 3, 2026 |
| Python tests | 21 tests: `PASS`, December 2, 2026 |
| C/C++ formatting | New files and changed lines formatted |
| Renderer tests | 22 screens, 330 boundary combinations, and 1,166 content comparisons: `PASS`, December 3, 2026 |
| USB installation and startup | December 2 power image: `PASS` |
| Speaker standby and saved mute setting | Device checks: `PASS`, December 2, 2026 |
| Sound, button feedback, and screen response | User observations: `PASS`, December 2, 2026 |
| Live game connection and catches | Three accepted catch responses: `PASS`, December 2, 2026 |

### Unchanged screen updates, December 3, 2026

The latest source compares displayed content with the last drawn snapshot and options before requesting another panel refresh.
The comparison includes formatted status text, selected counts, battery text, controls, and the session or lifetime view.
An unchanged or reverted request does not change the last refresh time.
The first frame, 35-second minimum, five-minute routine interval, and panel BUSY guard retain their previous behavior.

The connected status shows elapsed connection minutes.
Changes to that text remain visible changes, so a normal connected screen can still refresh every five minutes.
Hidden fields and changes to counts outside the selected view do not cause an extra refresh.

Firmware compilation and all 23 native suites passed.
Renderer tests passed 22 preview scenes, 330 boundary combinations, and 1,166 comparisons against actual rendered pixels.
The 22 preview images were pixel-identical to images from the previous renderer.
Formatting and `git diff --check` passed.

| Check | Local record |
| --- | --- |
| Firmware compilation | `.cache/build-unchanged-screen.log` |
| Native tests | `.cache/native-unchanged-screen.log` |
| Renderer and content comparisons | `.cache/ui-unchanged-screen.log` |
| Firmware image and source fingerprints | `.cache/unchanged-screen/image.json` |
| Saved application image | `.cache/unchanged-screen/firmware.bin` |

The application image has 1,337,840 bytes and this SHA-256:

```text
75e42cc6baab155a7894825a3498f825d79cf682dbd25268a86e16e3ace5b9b9
```

This image has not been installed on the PaperColor.
The December 2 records below apply to the previously installed image.
Device tests and current measurements remain necessary before a battery-runtime statement for this change.

### Power image device checks, December 2, 2026

The PaperColor on COM4 received the current power image with SHA-256 `585f4446eda801def918ec49b2249abfe333b53d2497077fc7590be4c07cd6c4`.
All four flash images passed hash verification.
A private flash backup contains the previous boot images, saved data, and first application slot.
The settings and credential partitions were byte-for-byte unchanged between upload and first boot.
The first export after installation retained all 2,031 records from the previous export.

The 75-second startup observation passed board detection, PSRAM, Bluetooth advertising, display initialization, and audio initialization checks.
The startup ELF hash matched the tested package.
The firmware confirmed the image after 60 seconds.
Startup reported disabled microSD power and CPU configuration for 80 MHz idle, 160 MHz active, and 80 MHz APB.
The LED task reported event notifications, and USB interrupt input accepted exports and sound commands.
No panic or error-level log occurred, and all recorder error counters stayed at zero.

The USB demo queued all seven sound effects.
The user reported clear cues without clicks or clipped starts, plus normal button, LED, and screen response.
Three repeated unmuted wake cycles returned to standby after 10,149, 10,149, and 10,159 ms from cue submission.
These intervals include playback time before the 10-second idle interval.
A physical sound toggle interrupted the first timing trial.
The repeated trials kept sound enabled and passed.

The mute confirmation and muted sound test both finished before standby.
The saved mute setting survived a controlled restart, and that restart produced no ready cue.
A USB sound test succeeded six seconds after restart, within the initial screen refresh interval.
USB commands also succeeded after closing and reopening the port.
The tests restored the original enabled sound setting.
No speaker start failure occurred.

Startup warnings concerned an invalid saved core dump, absent global settings, and unavailable Bluetooth Light-sleep.
The second boot also regenerated PHY calibration data.
Automatic Light-sleep is deliberately disabled in this firmware.
These warnings did not stop startup or the device checks.

| Record | Local file |
| --- | --- |
| Upload and startup results | `.cache/power-complete/device/startup-result.json` |
| Startup log | `.cache/power-complete/device/boot.log` |
| Upload verification | `.cache/power-complete/device/upload.log` |
| Sound, standby, and restart results | `.cache/power-complete/device/device-checks.json` |
| User observations | `.cache/power-complete/device/manual-checks.json` |
| Installation and device-check summary | `.cache/power-complete/device/validation-summary.json` |
| Controlled standby trials | `.cache/power-complete/device/unmuted-cycle-1.jsonl` through `unmuted-cycle-3.jsonl` |
| Final validated journal | `.cache/power-complete/device/final-validated-journal.jsonl` |
| Live game results and response timing | `.cache/power-complete/device/game-result.json` |

After the user connected Pokémon GO, the journal recorded three accepted catch responses, one caught Pokémon, and two flee outcomes.
The scheduled delays were 1,644, 1,270, and 1,544 ms.
Each sent response matched its scheduled deadline at the journal's one-millisecond resolution.
No response timeout, catch cooldown, speaker start failure, or recorder error occurred during the observation.

The user reported that no PokéStop was available.
PokéStop operation, measured current, and battery runtime still need separate checks.
The results do not establish a battery-runtime improvement.

### Remaining power changes, December 2, 2026

The 0.8.2 source with all power changes passed firmware compilation, 23 native suites, and 21 Python tests.
C/C++ formatting and `git diff --check` also passed.
The renderer and its assets have no changes.

LED and audio tasks now wait for notifications or timing deadlines.
The journal writer waits for records or its existing write and health deadlines.
USB receive interrupts replace command polling when driver installation succeeds.
The console keeps its previous output procedure.

Speaker standby disables the codec, amplifier, and I2S driver after 10 seconds without audio.
A 100 ms drain interval protects the last cue when sound is disabled.
The first cue after standby allows at least 60 ms for hardware initialization.
New journal records identify speaker standby, wake, and failed starts.

Native tests compare scheduled LED frames with continuously sampled frames, including timer wrap.
They also check the cooldown blink across timer wrap.
Speaker tests cover cue bursts, active playback, buffered tails, failed starts, subsequent wakes, and timer wrap.
Python tests cover the new power records and the previous LED interval format.

| Check | Local record |
| --- | --- |
| Firmware compilation | `.cache/build-power-complete.log` |
| Native tests | `.cache/native-power-complete.log` |
| Python tests | `.cache/python-power-complete.log` |
| Firmware image and source fingerprints | `.cache/power-complete/image.json` |
| Saved application image | `.cache/power-complete/firmware.bin` |

The application image has 1,337,472 bytes and this SHA-256:

```text
585f4446eda801def918ec49b2249abfe333b53d2497077fc7590be4c07cd6c4
```

Static RAM use is 53,588 bytes.
Linked flash use is 1,337,070 bytes within the 4 MB application slot.
The saved image passed checksum and validation-hash inspection.
The generated configuration retains the earlier Bluetooth and CPU power settings.

The subsequent [device checks](#power-image-device-checks-december-2-2026) installed and tested this image.
Current measurements and further game tests remain in the [hardware checklist](hardware-validation.md#task-waits-and-speaker-standby).
The records below apply to the earlier source revisions and images.

### First power changes, December 2, 2026

The 0.8.2 source with power changes passed compilation, all 22 native suites, and all 20 Python tests.
C/C++ formatting and `git diff --check` also passed.
The renderer and its assets have no changes in this update.

The generated SDK configuration enables CPU power management and Bluetooth modem sleep with the main crystal.
The application selects an 80 MHz CPU minimum and the existing 160 MHz maximum.
The APB clock stays at 80 MHz, and automatic Light-sleep stays disabled.
Board initialization disables the unused microSD power supply.
The configuration comparison found only power-management changes from the previous generated configuration.

| Check | Local record |
| --- | --- |
| Firmware compilation | `.cache/build-power.log` |
| Native tests | `.cache/native-power.log` |
| Python tests | `.cache/python-power.log` |
| Firmware image and configuration data | `.cache/power-optimization/image.json` |
| Saved application image | `.cache/power-optimization/firmware.bin` |

The application image has 1,329,232 bytes and this SHA-256:

```text
56b29504be3e3eb3ac2b3ecc821fc75a0ddee1c46bef4cefb0f17b0996a9bc1a
```

The PaperColor was not visible over USB during these checks.
Installation and the [power comparison](hardware-validation.md#power-optimization-comparison) still need device tests.
These results do not establish battery savings or game performance on hardware.
The previous USB installation record below applies to the earlier image.

### Final source checks

The completed 0.8.2 source passed compilation and all automated checks on November 29, 2026.
This includes shared settings actions, diagnostic redaction, pending lifetime writes, and retries after failed Forget or eviction operations.

| Check | Local record |
| --- | --- |
| Firmware compilation | `.cache/complete-firmware-build.log` |
| Native tests | `.cache/complete-firmware-native.log` |
| Python tests | `.cache/complete-firmware-python.log` |
| Renderer tests | `.cache/complete-firmware-renderer.log` |
| Firmware image data | `.cache/complete-firmware-image.json` |

The final application image has 1,323,792 bytes and this SHA-256:

```text
5bfb283dbfda103510f94b176d3a8753734cad7083616f379ad1b2f70f82595b
```

The USB record below applies to an earlier image.
The final persistence fixes still need the [device tests](hardware-validation.md).

### Code review fixes

The earlier 0.8.2 source with review fixes compiled on November 29, 2026.
All 22 native test suites and 20 Python tests passed.
The compilation log is `.cache/build-review-fixes.log`.
The native test log is `.cache/native-review-fixes.log`.

The USB test installed this image on the PaperColor through COM4 on November 29, 2026.
All four images passed flash hash verification.
The startup ELF hash matched the compiled image.
The firmware confirmed operation after 60 seconds.
The 75-second observation contained no panic or error-level log messages.

The startup log showed PaperColor detection and a successful PSRAM test.
Bluetooth advertising, the display task, LEDs, and audio initialized correctly.
The device selected its saved credential set and loaded one remembered phone.
The export contained 2,036 events and retained all 2,027 records from the previous export.
The dropped-record, storage-error, and read-error counters were zero.

Three warnings occurred during startup.
The crash-report loader removed an invalid saved dump.
The firmware used default global settings because that namespace was absent, as in the previous installation log.
The PHY regenerated calibration data after a checksum mismatch, then Bluetooth advertising started correctly.
This USB test did not include game operation.

| Local record | File |
| --- | --- |
| Firmware image data | `.cache/papercolor-review-fixes-image.json` |
| USB upload | `.cache/papercolor-review-fixes-upload.log` |
| Startup log | `.cache/papercolor-review-fixes-boot.log` |
| Device test results | `.cache/papercolor-review-fixes-flash-result.json` |
| Export before installation | `.cache/diagnostics/before-review-fixes.jsonl` |
| Export after installation | `.cache/diagnostics/after-review-fixes.jsonl` |

The installed application has 1,323,744 bytes and this SHA-256:

```text
a269c148ef8f84ee06934421790bb23956666524b9eda9d37af4a70602d92621
```

The regression tests cover these conditions:

- Companion client-state output excludes session keys, challenges, and nonces.
- Connection-limit changes update advertising, including after a failed save.
- Shared button and companion operations cancel queued responses when disabled.
- Repeated setting commands retry failed writes until the save succeeds.
- A change from new Pokémon only to all Pokémon saves the complete catch mode.
- Failed lifetime-count writes remain available after disconnect and connection ID reuse.
- Pending totals continue after reconnection and cannot return after a phone is forgotten or evicted.
- Failed phone-record writes, including renames, retry on the next touch.

The final source checks also cover failed data erasure during eviction and failed index writes while forgetting a phone.
Both operations keep the phone record available for retry after these failures.

The screen rendering code has no changes.

### Previous installation

The image measurements below identify the November 27, 2026 device installation.
The [source checkout test](#source-checkout-test) gives the November 29, 2026 compilation results.

| Image field | Value |
| --- | --- |
| Project | `paper_catch` |
| Version | `0.8.2` |
| ESP-IDF | `5.4.0` |
| Image size | 1,323,824 bytes |
| Static RAM | 52,868 bytes |
| Linked flash memory | 1,323,426 bytes |
| Application slot | 4,194,304 bytes |
| Processor | ESP32-S3 |
| Flash mode | DIO, 80 MHz, 16 MB |

SHA-256:

```text
3cb9b46cd32ccdb98b4d5e716c95b6d792f768e5ca63868454265ffd42061b38
```

## Version 0.8.2

This version moves the green indicator up by 15 pixels, which is 25 percent of its height.
The green mark starts at y=35 and keeps a height of 60 pixels.
The blue mark keeps its position and dimensions.
The yellow top mark has twice its previous width, from 56 to 112 pixels.
The yellow mark stays at the screen center, with its left edge at x=144.

The renderer passed all 22 example screens and 330 input combinations.
The connected-state pixel comparison found changes only in the green and yellow marks.
The blue mark stayed the same.
The README figure contains the new geometry.

The user accepted the 0.8.2 button color marks on November 29, 2026.
The green mark is 12×60 pixels at position (0, 35).
The blue mark is 12×60 pixels at position (0, 116).
The yellow mark is 112×12 pixels at position (144, 0).
Positions use the top left screen corner.

All 21 native test suites and 20 Python tests passed on November 29, 2026.
These tests used the source files for the initial GitHub publication.

| Local record | File |
| --- | --- |
| Compilation | `.cache/build-indicator-refinement.log` |
| Renderer tests | `.cache/preview-indicator-refinement.log` |
| Image measurements | `.cache/papercolor-indicator-refinement-image.json` |
| Native tests | `.cache/native-publish.log` |
| Python tests | `.cache/python-publish.log` |

The USB uploader installed 0.8.2 on COM4.
All four images gave correct flash hash results.
The startup log showed image confirmation without a panic.
The final export contained 664 events, with all 657 previous records available.
The recorder error and dropped-record counters were zero.

| Local record | File |
| --- | --- |
| USB upload | `.cache/papercolor-indicator-refinement-upload.log` |
| Startup log | `.cache/papercolor-indicator-refinement-boot.log` |
| Device test results | `.cache/papercolor-indicator-refinement-flash-result.json` |
| Complete export | `.cache/diagnostics/after-indicator-refinement.jsonl` |

### Source checkout test

A Git checkout of the project compiled correctly on November 29, 2026.
The checkout used the two M5Stack source revisions from `tools/bootstrap.py`.
The compilation selected `M5GFX` and `M5Unified` from the local component directories.
The root CMake file disabled the IDF Component Manager.

All 21 native test suites and 20 Python tests also passed in the checkout.
These tests used the public credential file in the repository.
The checkout did not contain private credential exports or device backups.

| Local record | File |
| --- | --- |
| Firmware compilation | `.cache/build-publish-pinned.log` |
| Native tests | `.cache/native-publish-clean.log` |
| Python tests | `.cache/python-publish-clean.log` |

## Version 0.8.1

The 0.8.1 image had a size of 1,323,792 bytes.
Static RAM was 52,868 bytes, and linked flash memory was 1,323,390 bytes.

SHA-256:

```text
534c6769cc41ed25b969b3974203c8738e94dd2bb1860ba2ef415bc86107b63a
```

This version moves the green and blue indicator centers up by 24 pixels.
Each side mark has a height of 60 pixels, a 25 percent increase from 48 pixels.
The increase uses the new center of each mark.
Both marks have a width of 12 pixels.
Their top positions are 50 and 116 pixels from the screen top.

The renderer passed all 22 example screens and 330 input combinations.
The connected-state image differs only within the side marks.
The README figure at that time showed the 0.8.1 positions.
The mechanical layout scan gave no findings for the C++ source.
The scan does not measure pixel geometry.
The pixel comparison and renderer tests give the geometry evidence.

| Local record | File |
| --- | --- |
| Compilation | `.cache/build-indicator-position.log` |
| Renderer tests | `.cache/preview-indicator-position.log` |
| Image measurements | `.cache/papercolor-indicator-position-image.json` |

The USB uploader installed 0.8.1 on COM4.
All four images gave correct flash hash results.
The startup log showed image confirmation without a panic.
The final export contained 651 events, with all 644 previous records available.
The recorder error and dropped-record counters were zero.

The speaker initialized with sound enabled and a master volume of 200.
No game prompts arrived during the startup observation.
The physical indicator check stays available in the hardware checklist.

| Local record | File |
| --- | --- |
| USB upload | `.cache/papercolor-indicator-position-upload.log` |
| Startup log | `.cache/papercolor-indicator-position-boot.log` |
| Device test results | `.cache/papercolor-indicator-position-flash-result.json` |
| Complete export | `.cache/diagnostics/after-indicator-position.jsonl` |

## Version 0.8.0

The 0.8.0 image had a size of 1,323,824 bytes.
Static RAM was 52,868 bytes, and linked flash memory was 1,323,418 bytes.

SHA-256:

```text
f895ecc3bf23a45873d6249811b4c19fd6072ff9727b732ac24c321fced33863
```

This version replaces the game-event tones with seven Pokémon GO sound effects.
Catch results and item results have different effects.
Start and sound-setting confirmations keep their short tones.
The master volume is 200 on a scale from 0 to 255.
The [audio asset records](../assets/audio/README.md) identify each source and preparation step.

The WAV assets add 188,918 bytes of data in flash memory.
The files use 22,050 Hz mono PCM with signed 16-bit samples.
The firmware does not need an MP3 decoder or an SD card for audio.
The USB demo plays all seven effects without game actions or setting changes.

Native tests include the different catch and item mappings.
Python tests examine source hashes, WAV hashes, sample format, duration, peak values, and silence removal.
PlatformIO and ESP-IDF have declarations for the embedded files.
The usual compilation uses the WAV files in the repository.
It does not need FFmpeg or files from Downloads.

| Local record | File |
| --- | --- |
| Compilation | `.cache/build-game-sfx-final.log` |
| Native tests | `.cache/native-game-sfx.log` |
| Python tests | `.cache/python-game-sfx.log` |
| Format checks | `.cache/format-game-sfx.log` |
| Image measurements | `.cache/papercolor-game-sfx-image.json` |

### USB installation and audio test

The USB uploader installed 0.8.0 on COM4.
All four images gave correct flash hash results.
The speaker driver accepted all seven PCM files during the USB demo.
The demo used the reserved connection identifier and did not cause game actions.
The user accepted the game sounds and the sound volume of 200.

The startup log showed image confirmation without a panic.
The final export contained 636 events, with all 622 previous records available.
The recorder error and dropped-record counters were zero.

The 0.8.0 mute tests kept the disabled setting after a restart.
The USB sound test accepted playback with sound disabled and kept the saved setting.
Those tests preceded the final volume change.
The final image keeps sound enabled at 200.
The game results, physical A-hold control, and sound during game operation need further device tests.

| Local record | File |
| --- | --- |
| USB upload | `.cache/papercolor-game-sfx-upload.log` |
| Startup log | `.cache/papercolor-game-sfx-boot.log` |
| Device test results | `.cache/papercolor-game-sfx-flash-result.json` |
| Mute persistence test | `.cache/papercolor-game-sfx-128-flash-result.json` |
| Seven-effect demo | `.cache/game-sfx-command-demo.json` |
| Complete export | `.cache/diagnostics/game-sfx-final.jsonl` |

## Version 0.7.0

The 0.7.0 image had a size of 1,134,288 bytes.
Static RAM was 52,868 bytes, and linked flash memory was 1,133,894 bytes.
All 21 native test suites and 18 Python tests passed.

SHA-256:

```text
b83e9794d79a6d3b149e6f06c838a2b0c256d24583fc10dbccba7b27dfdebf56
```

This version adds short audio cues for target prompts, accepted sends, game outcomes, and warnings.
A separate task operates the internal speaker.
Repeated warnings use a shared 10-second rate limit.
An A hold of 1.5 seconds changes sound between on and off.
The sound setting uses NVS storage.

The native audio tests include event selection, queued versus sent responses, outcome patterns, rate limits, and timer wraparound.
The hold-latch test makes sure that one hold causes one sound command.
The Python tests include sound responses, request identifiers, device errors, and timeouts.

| Local record | File |
| --- | --- |
| Compilation | `.cache/build-audio.log` |
| Native tests | `.cache/native-audio.log` |
| Python tests | `.cache/python-audio.log` |
| Format checks | `.cache/format-audio.log` |
| Image measurements | `.cache/papercolor-audio-image.json` |

### USB installation and audio test

The USB uploader installed 0.7.0 on COM4.
All four images gave correct flash hash results.
The firmware hash stayed the same after the upload.
The startup log showed image confirmation without a panic.
The speaker initialized with a master volume of 80.
The user heard the start cues.

USB commands disabled sound and saved the setting.
After a restart, the journal showed sound disabled without a start cue.
The USB sound test played tones with sound disabled and kept that setting.
The final command enabled sound again and saved the setting.
Physical tests of the A-hold control stay necessary.

The journal recorded one Pokémon prompt, one accepted press, and one game warning.
The speaker driver accepted the Pokémon, send, and warning cues.
This observation did not include catch, flee, or item-result cues.
The native tests include those event mappings.

The final export contained 400 events, with all 348 previous records available.
The recorder error and dropped-record counters were zero.
Four USB exports completed correctly during the installation procedure.

| Local record | File |
| --- | --- |
| USB upload | `.cache/papercolor-audio-upload.log` |
| Startup log | `.cache/papercolor-audio-boot.log` |
| Muted restart | `.cache/papercolor-audio-muted-boot.log` |
| Device test results | `.cache/papercolor-audio-flash-result.json` |
| Complete export | `.cache/diagnostics/audio-final.jsonl` |

## Version 0.6.0

The 0.6.0 image had a size of 1,112,416 bytes.
Static RAM was 52,756 bytes, and linked flash memory was 1,112,010 bytes.
All 20 native test suites and 16 Python tests passed.
The format checks included 25 files.

SHA-256:

```text
997312e6df99ebf42cdb6918125cc23e8fe676493e11068ec3ff399f29bbee72
```

This version gives the two LEDs different functions.
The status LED shows connection state and target flashes.
The activity LED shows accepted sends, outcomes, skipped responses, and errors.
The LED task operates independently of screen drawing.
The journal adds `led_ready` and `response_timeout` events.

The LED tests include target colors, repeated prompts, fast outcomes, skipped responses, and missing outcomes.
Other cases include timer wraparound, stale callbacks, connection isolation, and disconnects.
The tests make sure that a queued response does not cause a white send indication.

| Local record | File |
| --- | --- |
| Compilation | `.cache/build-led-debug-final.log` |
| Native tests | `.cache/native-led-debug.log` |
| Python tests | `.cache/python-led-debug.log` |
| Image measurements | `.cache/papercolor-led-debug-image.json` |

### USB installation and debug test

The USB uploader installed 0.6.0 on COM4.
All four images gave correct flash hash results.
The startup log showed image confirmation and no panic or LED-task error.
The journal recorded `led_ready` for two LEDs and a 20 ms task interval.

A large USB export had missing bytes with the previous line reader.
The export program now reads blocks of bytes and assembles lines in memory.
Three consecutive exports gave the full event count.
The exports contained 193 events, with all 182 previous records available.
The recorder error and dropped-record counters were zero.

No game prompts arrived during this observation.
Physical checks of the target and outcome sequence stay necessary.

| Local record | File |
| --- | --- |
| USB upload | `.cache/papercolor-led-debug-upload.log` |
| Startup log | `.cache/papercolor-led-debug-boot.log` |
| Device test results | `.cache/papercolor-led-debug-flash-result.json` |
| Complete export | `.cache/diagnostics/led-debug-bulk-3.jsonl` |

## Version 0.5.1

### Compilation record

The 0.5.1 image had these compilation results.

| Test | Result |
| --- | --- |
| Firmware compilation | `PASS`, ESP-IDF 5.4.0 and Xtensa GCC 14.2.0 |
| LED channel outputs | `PASS`, five color presets have nonzero output |
| C/C++ format check | `PASS`, changed source file |
| Native tests | Last test: 0.5.0, 19 test suites: `PASS` |
| Python tests | Last test: 0.5.0, 16 tests: `PASS` |
| Renderer tests | Last test: 0.3.0, 22 example screens and 330 input combinations |

The renderer has no changes in 0.5.1.

| Image field | Value |
| --- | --- |
| Project | `paper_catch` |
| Version | `0.5.1` |
| ESP-IDF | `5.4.0` |
| Image size | 1,111,072 bytes |
| Static RAM | 52,700 bytes |
| Linked flash memory | 1,110,682 bytes |
| Application slot | 4,194,304 bytes |
| Processor | ESP32-S3 |
| Flash mode | DIO, 80 MHz, 16 MB |

SHA-256:

```text
ad7b0017484f8766691d3aa1d6e29d9c16faea4dd4f9bbcaed8482e112bb508a
```

This version corrects the LED brightness.
The global brightness value is now 255.
Each channel value limits light intensity.
With the previous global value of 32, the driver sent zero for each selected color.
The channel-output check uses the brightness formula from the specified M5Unified source.

| Color preset | Red, green, blue output |
| --- | --- |
| Connected | 0, 25, 0 |
| Ready | 0, 0, 30 |
| Warning | 40, 0, 0 |
| Button input | 30, 30, 30 |
| Setup | 35, 15, 0 |

| Local record | File |
| --- | --- |
| Compilation | `.cache/build-led-brightness.log` |
| Channel-output check | `.cache/led-brightness-check.json` |
| Image measurements | `.cache/papercolor-led-brightness-image.json` |

### USB installation and LED test

The USB uploader installed 0.5.1 on COM4.
All four upload images gave correct hash results.
The device application image had the same hash as the final upload file.
The image fields above identify that final upload file.
The user saw the LED light.

The startup observation lasted 75 seconds.
The log showed image confirmation and no panic or abort indication.
The USB export contained 99 events.
All 34 records from the previous export stayed available after the update.
The recorder error and dropped-record counters were zero.
The 0.5.1 journal recorded one game connection, five Pokémon prompts, three catches, and two flees.

| Local record | File |
| --- | --- |
| USB upload | `.cache/papercolor-led-brightness-upload.log` |
| Application image check | `.cache/papercolor-led-brightness-readback.log` |
| USB log | `.cache/papercolor-led-brightness-boot.log` |
| Device test results | `.cache/papercolor-led-brightness-flash-result.json` |
| Journal export | `.cache/diagnostics/after-led-patch.jsonl` |

## Version 0.5.0

### Compilation record

The 0.5.0 image had these compilation results.

| Test | Result |
| --- | --- |
| Firmware compilation | `PASS`, ESP-IDF 5.4.0 and Xtensa GCC 14.2.0 |
| Python tests | 16 tests: `PASS` |
| Native tests | 19 test suites: `PASS` |
| C/C++ format checks | `PASS`, 21 files |
| Renderer tests | Last test: 0.3.0, 22 example screens and 330 input combinations |

The renderer has no changes in 0.5.0.

| Image field | Value |
| --- | --- |
| Project | `paper_catch` |
| Version | `0.5.0` |
| ESP-IDF | `5.4.0` |
| Image size | 1,111,072 bytes |
| Static RAM | 52,700 bytes |
| Linked flash memory | 1,110,670 bytes |
| Application slot | 4,194,304 bytes |
| Processor | ESP32-S3 |
| Flash mode | DIO, 80 MHz, 16 MB |

SHA-256:

```text
20fcc84981d8ef78e261f395215aa50a53ab696b3beb3980b27b003f6f255015
```

This version adds the diagnostic journal and USB export.
The source contains event hooks for game patterns, response decisions, settings, buttons, cooldowns, and screen snapshots.
The storage format has a maximum of 2,048 records in 64 NVS blocks.
The partition table has no changes.

The native tests include journal rollover, saved records after restart, pending records, corrupt blocks, and write retries.
The scheduler tests examine diagnostic reasons for skipped, queued, canceled, and sent responses.
The Python tests include USB input in small parts, unrelated messages, request identifiers, sequence checks, and exports with missing records.
The port-opening test examines the control-line states before USB open.

| Local record | File |
| --- | --- |
| Compilation | `.cache/build-diagnostics.log` |
| Native tests | `.cache/native-diagnostics.log` |
| Image measurements | `.cache/papercolor-diagnostics-image.json` |

### USB installation and journal test

The USB uploader installed 0.5.0 on COM4.
A 4,456,448-byte backup of the previous flash data is in `.secrets/device-backups/`.
The four upload images gave correct hash results.
The startup observation lasted 75 seconds.
The log showed image confirmation after 60 seconds.
The device loaded saved credentials and started advertising.

The first journal export contained four records from boot 1.
After a restart, the export contained seven records from boots 1 and 2.
All four previous records stayed available.
A subsequent USB command export kept the boot 2 identifier.
The `queue_dropped`, `storage_errors`, and `read_errors` counters were zero.
The log contained no panic or abort indication.

| Local record | File |
| --- | --- |
| USB upload | `.cache/papercolor-diagnostics-upload.log` |
| USB log | `.cache/papercolor-diagnostics-boot.log` |
| Device test results | `.cache/papercolor-diagnostics-flash-result.json` |
| Journal export | `.cache/diagnostics/verified-device.jsonl` |

This test did not include a game connection.
USB export during game operation stays necessary.

## Hardware results

The source and compiled firmware are version **0.8.2**.
The last USB installation with a verification record is version **0.8.2**.
A 75-second USB observation of 0.3.0 showed correct application start, credentials, advertising, PSRAM, and image confirmation.
The user report includes catches and spins with previous firmware.

Tests on the device stay necessary for these items:

- Start of 0.8.2 with an empty credential store.
- Physical sound control and all game outcome cues.
- Visual checks of each LED status color.
- Journal export while game events continue.
- Catch cooldown timing in the game.
- Multiple game phones.
- PMIC measurement precision.
- Current, temperature, and battery runtime.

The [hardware checklist](hardware-validation.md) gives the procedures.
The local logs, images, and backups are in ignored `.cache/` directories.
A source copy does not contain these local files.
The [development guide](development.md) gives the test commands.

## Version 0.4.0

| Test | Result |
| --- | --- |
| Firmware compilation | `PASS`, ESP-IDF 5.4.0 and Xtensa GCC 14.2.0 |
| Python tests | 10 tests: `PASS` |
| Native tests | 18 test suites: `PASS` |
| C/C++ format checks | `PASS` |
| Renderer tests | 22 example screens and 330 input combinations, last test: 0.3.0 |
| Image checksum and hash | Correct |

The 0.4.0 image measurements are in `.cache/papercolor-shared-default-image.json`.

| Image field | Value |
| --- | --- |
| Project | `paper_catch` |
| Version | `0.4.0` |
| ESP-IDF | `5.4.0` |
| Image size | 1,106,352 bytes |
| Static RAM | 51,756 bytes |
| Linked flash memory | 1,105,958 bytes |
| Application slot | 4,194,304 bytes |
| Processor | ESP32-S3 |
| Flash mode | DIO, 80 MHz, 16 MB |

SHA-256:

```text
64bba013ac242beeda5dec084bc7c4e1729b66667f489f1727ff84cccdd83aa9
```

Static RAM is a compilation measurement.
This value does not include the maximum RAM quantity during operation.
The display framebuffer uses PSRAM during operation.

The usual upload uses these addresses:

| Image | Address |
| --- | --- |
| Bootloader | `0x0` |
| Partition table | `0x8000` |
| OTA metadata | `0x2d000` |
| Application | `0x40000` |

The usual upload does not write to NVS at `0x9000` or `pgpsecret` at `0x29000`.
A first installation uses all four images.
The [quick start](../README.md#build-and-install) gives the PlatformIO procedure.

### Credential selection

The firmware contains the shared credential set from TheAchroma.
The source file is `config/shared-go-plus.json`.
The user report identifies catches and spins with this credential set.

CMake validates the JSON file and generates a header in the compilation directory.
Dependency discovery does not start the generator.
Private `.secrets/` files are not compilation inputs.
The generated image contains the authentication blob.

The loader first selects a credential set in NVS if the read is correct and the MAC is nonzero.
If this condition is incorrect, the loader copies the shared set into RAM.
The loader does not write or erase credential records.
If saved fields are missing or incorrect, the loader replaces all fields together.

The native credential tests use the loader and storage code with an in-memory NVS.
The cases include an empty store and selection of a saved set.
Other cases include incorrect field lengths and removal of a custom set.
The generator tests use a temporary directory with only the public configuration file.
Incorrect data cannot replace an existing generated header.

| Local record | File |
| --- | --- |
| Compilation | `.cache/build-shared-default-final.log` |
| Native tests | `.cache/native-shared-default.log` |
| Image measurements | `.cache/papercolor-shared-default-image.json` |

The tests for 0.4.0 use compilation and host programs.
A test on a board with an empty credential store stays necessary.

## Earlier versions

These records give the results for previous versions.
The setup procedures and test counts in these records apply only to those versions.

### USB installation, November 25, 2026

The device on COM4 was an ESP32-S3 revision 0.2.
The device had 16 MB flash memory and 8 MB PSRAM.
The device had a full 16 MB backup before the first firmware installation.
The backup is in `.cache/device-backups/`.
esptool compared the written-data hash for all four images.

The first USB log showed correct PSRAM and board identification.
The backend showed `credentials required` and started advertising.
This version entered setup mode without a credential set.
The initial start removed incorrect previous core-dump data and generated RF calibration data.

| Local record | File |
| --- | --- |
| Upload | `.cache/papercolor-upload.log` |
| USB log | `.cache/papercolor-boot.log` |

No game connection test occurred during this first installation.

### Shared credential provisioning

Subsequently, on November 25, 2026, the USB importer installed the [set from TheAchroma](https://www.reddit.com/r/pokemongodev/comments/1v86kjn/comment/p6da46l/).
The credential partition had a 16 KB backup before the write.
The importer wrote only `pgpsecret` at `0x29000`.
esptool found the correct data hash.
The application image had no changes.

The next start showed loaded credentials, advertising, and a correct PSRAM test.
The initial local JSON and NVS image are in `.secrets/`.
At that time, no game authentication test result was available.
The user gave the report of catches and spins subsequently.

| Local record | File |
| --- | --- |
| Import | `.cache/papercolor-provision.log` |
| USB log | `.cache/papercolor-provisioned-boot.log` |

### Version 0.1.1

This version changed usual updates to 5 minutes.
Status and button changes kept a 35-second minimum.
The tests included panel delays during BUSY and timer wraparound.
Other cases included an unchanged screen without a connection.
The 17 native suites and format checks gave correct results.

The USB uploader installed 0.1.1 without writes to NVS or `pgpsecret`.
The start log showed loaded credentials and advertising.
The previous 0.1.0 image and ELF file are in `.cache/device-backups/`.

| Local record | File |
| --- | --- |
| Upload | `.cache/papercolor-refresh-upload.log` |
| USB log | `.cache/papercolor-refresh-boot.log` |

At this time, device tests stayed necessary for the display, power data, and game operation.

### Version 0.2.0

This version added the trainer-card renderer.
The screen included the Poké Ball header, color marks, catch-rate ring, and controls in the center.
The ring had a thickness of six pixels.
The footer identified the push and hold actions.

Test results included 17 native suites, eight Python tests, and the renderer tests.
The renderer tests used 20 example screens and 330 input combinations.
The checks included six colors, screen limits, large counts, and catch rates from zero to 100 percent.
The example images had a visual inspection.
The footer had equal space above and below its text pixels.

The USB uploader installed 0.2.0 on COM4.
The previous 0.1.1 image and ELF file are in `.cache/device-backups/`.
The 75-second log showed correct application start and image confirmation after 60 seconds.
The log contained no panic, abort, stack-canary, brownout, or watchdog error.

SHA-256 for 0.2.0:

```text
a7ea54a015550fa517d16a053af82e4b2328e4ac20a4ca90ecf7d39bf2b03daa
```

| Local record | File |
| --- | --- |
| Upload | `.cache/papercolor-trainer-upload.log` |
| USB log | `.cache/papercolor-trainer-boot.log` |
| Test data | `.cache/papercolor-trainer-flash-result.json` |

### Version 0.2.1

This version increased the three color-mark thicknesses from six to 12 pixels.
The side marks kept a length of 48 pixels.
The top mark kept a length of 56 pixels.
The catch-rate ring kept a thickness of six pixels.

The tests used 20 example screens and 330 input combinations.
The connected-state image had a visual inspection.
Static RAM was 51,428 bytes.
Linked flash memory was 1,104,142 bytes.
The firmware image was 1,104,544 bytes.

SHA-256 for 0.2.1:

```text
75f47127360042f23a5fc18815e3cb600dff24d7a2e972e3dce0baa0e08640fc
```

The USB uploader installed 0.2.1 on COM4.
The previous 0.2.0 files are in the backup directory.
The 75-second log showed image confirmation after 60 seconds and no panic or watchdog error.

| Local record | File |
| --- | --- |
| Upload | `.cache/papercolor-markers-upload.log` |
| USB log | `.cache/papercolor-markers-boot.log` |
| Test data | `.cache/papercolor-markers-flash-result.json` |

### Version 0.3.0

This version added a catch cooldown for each connection and the `WAIT` state.
The intervals were 30, 60, 120, and 300 seconds.
Spins and other phones stayed available.
A new game notification was necessary after interval expiry.

The parser and scheduler tests included duplicate signals, queued catches, phone isolation, expired context, and transmission errors.
Other cases included spins, manual resets, a new connection with the same identifier, and cooldown-level resets after a catch.
The 17 native suites and eight Python tests gave correct results.
The renderer used 22 example screens and 330 input combinations.
The `WAIT` images for one and multiple phones had a visual inspection.

Static RAM was 51,748 bytes.
Linked flash memory was 1,105,462 bytes.
The firmware image was 1,105,856 bytes.
The previous 0.2.1 image and ELF file are in the backup directory.

The USB uploader installed 0.3.0 on COM4.
The 75-second log showed credentials, advertising, PSRAM, and the unchanged refresh intervals.
The device confirmed the image after 60 seconds.
The log contained no panic, abort, brownout, stack-canary, or watchdog error.

| Local record | File |
| --- | --- |
| Upload | `.cache/papercolor-backoff-upload.log` |
| USB log | `.cache/papercolor-backoff-boot.log` |
| Test data | `.cache/papercolor-backoff-flash-result.json` |

Device tests for game notifications and cooldown timing stay necessary.
