# Architecture

The [README](../README.md) gives installation and operation procedures.
The [test records](build-validation.md) give the results for each version.

## Protocol code

`components/pgpemu/src/` contains the PGPemu source code.
This code controls the GATT services, authentication, session keys, and game connections.
The code also controls button timers, phone settings, lifetime counts, the companion interface, and OTA.
The [source records](../THIRD_PARTY.md) identify the revision and local changes.

`main/protocol_bridge.{h,c}` is the interface between the protocol code and the display task.
A snapshot contains counts, connection states, settings, error states, and the number of phones in a catch cooldown.
A snapshot does not contain authentication keys.
The protocol selector rejects `PAPER_GO_PLUS_PLUS` with `ESP_ERR_NOT_SUPPORTED`.

## Data access

The callbacks, snapshots, button actions, and lifetime-count writes use a recursive protocol mutex.
This mutex prevents changes to client records during access.
The code releases the mutex before screen operations, panel waits, or PMIC transactions.
The button scheduler uses different critical sections for data that the timer task also uses.

## Settings operations

`components/pgpemu/src/settings_actions.{h,c}` applies setting changes for physical buttons and companion commands.
The callers hold the protocol mutex.
The shared operations validate values, cancel queued responses, reset catch cooldowns, and save changed settings.
Connection-limit changes also update Bluetooth advertising.
Button broadcasts apply the same operation to each active game phone.
Companion toggles also save their result.

`settings.c` provides runtime access to setting values.
Runtime changes stay marked as unsaved until all NVS writes and the commit succeed.
A repeated command retries an unsaved value, even when the runtime value already matches.
A failed save keeps the requested runtime behavior and returns an error.
The physical Bluetooth pause remains temporary unless a subsequent operation saves the global settings.

The companion client-state dump contains connection state and setting values.
It excludes session keys, challenges, and nonces.

## Credential selection

`main/paper_credentials.c` selects the credential set after NVS initialization.
The loader first selects a credential set in `pgpsecret` if the read is correct and the MAC is nonzero.
The read examines the lengths of all fields.

If a saved field is missing or has an incorrect length, the loader selects the shared credential set.
A zero MAC also causes this selection.
The loader replaces all runtime fields together.
The loader does not change the credential records in NVS.
Thus, the loader cannot mix fields from different sets.

`config/shared-go-plus.json` contains the shared credential set and its source link.
CMake starts `tools/generate_shared_credentials.py` to validate this file.
The generator makes `shared_go_plus.h` in the compilation directory.
CMake does not start this generator during dependency discovery.

CMake monitors the JSON file, generator, and validation helper for changes.
These changes cause a new header file.
Private `.secrets/` files are not compilation inputs.
PlatformIO and ESP-IDF compilations use this procedure.

An empty credential store can use the shared set immediately.
A partition initialization error stops the application.
The firmware does not erase the partition after this error.
The USB importer can install a custom credential set.
The companion provisioning operation is not available when a credential set is active.

## Display task

`main/paper_display.cpp` initializes M5Unified for the PaperColor.
The display task operates on core 1.
The task priority is low.
The task examines buttons each 20 ms and gets protocol snapshots each second.
The task reads battery and charge data each 30 seconds.
The BLE Battery Service uses cached PMIC data.

The firmware enables the internal speaker.
The microphone, external displays, RTC, and IMU stay disabled.
The firmware disables power to the unused microSD slot after M5Unified initialization.

`main/app_main.cpp` enables CPU frequency scaling after board initialization.
The CPU uses 80 MHz when both cores are idle and 160 MHz when tasks have work.
The APB clock stays at 80 MHz because M5GFX accesses peripheral registers without power management locks.
Automatic Light-sleep stays disabled.
If CPU configuration fails, the firmware reports a warning and continues at the SDK startup frequency.

The Bluetooth controller uses modem sleep between radio events.
The sleep clock uses the main crystal to keep connection timing accurate.
Bluetooth connection intervals, transmit power, and response timers keep their existing settings.
Current measurements and game tests are necessary before a battery-runtime or performance statement.

`main/paper_leds.cpp` controls the two RGB LEDs in a task on core 1, at priority 2.
The task waits for event notifications or the next color transition, pulse end, or response timeout.
An unchanged status does not wake the task.
The status LED gives connection state and target flashes.
The activity LED gives sent responses and game outcomes.
The global LED brightness value is 255.
Channel values from 0 to 40 limit light intensity.

`paper_diag_record()` gives events to the LED model before it attempts journal queue insertion.
The event callback changes only the timing model, with a short critical section.
The LED task performs all LED writes after initialization.
It updates both colors before one driver transfer.
Thus, journal storage delays do not control the LED sequence.

`main/led_feedback.h` contains the timing model without hardware calls.
The model separates queued notifications from accepted sends.
It keeps a fast white send indication for approximately 350 ms before an outcome color.
After 15 seconds without an outcome, it records one `response_timeout` event and shows amber.
The timeout does not change the automatic response policy.
The [LED guide](led-debugging.md) gives the signals and limits.

## Audio task

`main/paper_audio.cpp` controls the speaker from a separate task on core 1 at priority 1.
The M5Unified speaker driver uses a background task at priority 2 on core 1.
The master volume is 200, and channel 0 uses volume 255.
The driver keeps the PaperColor speaker configuration, with 44,100 Hz stereo output.

`paper_diag_record()` gives events to the audio model before journal queue insertion.
The callback selects a cue and attempts queue insertion without a wait.
The callback does not operate the speaker or write NVS.
The audio task performs speaker calls and setting writes.
Queue insertion also notifies the audio task.
The task waits for notifications instead of examining the queues each 50 ms.

`main/audio_feedback.h` contains cue selection, control tones, rate limits, and the A-hold latch.
Game cues use seven PCM WAV files from `assets/audio/`.
ESP-IDF embeds these files in the application image.
The speaker driver plays the files from flash memory without an MP3 decoder.
The compilation does not access Downloads or the soundboard.

The queue holds eight game cues and removes cues after two seconds.
A separate queue holds four sound commands.
The sound setting uses the `paper_audio` NVS namespace.
The [audio guide](audio-cues.md) gives the cues, controls, and limits.

`main/audio_power.h` controls speaker standby through the existing driver lifecycle.
After 10 seconds without audio, the task calls `Speaker.end()` to disable the codec, amplifier, and I2S driver.
With sound disabled, a 100 ms drain interval protects the final confirmation cue before standby.
The task also checks that the driver has no active playback.
A new cue starts the driver and allows at least 60 ms for hardware initialization before playback.
Failed starts release partial resources, and the next queued cue can retry.

## Diagnostic journal

`main/paper_diagnostics.c` starts a writer task and a USB task after settings NVS initialization.
Protocol callbacks, button handlers, and response timers put numeric events in a queue without a wait.
The queue has a capacity of 128 records.
The recorder counts records that it cannot accept.

`main/diag_store.c` keeps 64 blocks of 32 records in the `paper_diag` NVS namespace.
Each block has a sequence number, firmware version, and CRC.
Each record has a boot identifier and 64-bit elapsed milliseconds.
The recorder updates the active block until that block is full.
It then replaces the oldest block.

The usual write interval is 10 seconds.
The writer waits for a queued record or the next write or health deadline.
A full block can cause an earlier write, with a minimum interval of one second.
An export or companion restart can cause more writes.
The writer retries write errors and keeps pending data in RAM.
Storage errors do not stop game operation.

The USB task accepts `PCDIAG DUMP` with a request identifier.
USB receive interrupts wake the task when command bytes arrive.
Console output keeps its previous bounded behavior.
If driver installation fails, the task reports a warning and uses the previous polling procedure.
It gets a journal snapshot with the storage mutex, then releases the mutex before USB output.
Game callbacks do not wait for USB output.
The export includes pending RAM records and recorder error counters.
The [diagnostic instructions](diagnostics.md) specify the format and limits.

## Renderer and refresh intervals

`main/paper_ui.cpp` makes a fixed 400×600 image with six colors.
M5GFX keeps the framebuffer in PSRAM.
Fonts and icons use one-bit data in the firmware image.
The renderer uses glyph pixel limits to position text.
Large count values use smaller characters.

The renderer calculates the catch rate with a 64-bit denominator.
Zero catch attempts give an unavailable value.
The catch-rate ring has a thickness of six pixels.

The button color marks have a thickness of 12 pixels.
The green and blue side marks have a height of 60 pixels, with top positions at 35 and 116 pixels.
The yellow top mark has a width of 112 pixels and a height of 12 pixels.
The [button color mark table](../assets/ui/README.md#button-color-marks) gives all positions and dimensions.

The policy in `main/refresh_policy.h` enables the first screen update immediately.
Usual updates use 300 seconds.
Buttons and status changes can cause an update before the usual interval.
The minimum interval is 35 seconds.

The policy examines the panel BUSY state before a refresh.
The code does not call `waitDisplay()`.
`paper_ui::same_content()` compares current visible content with the last drawn snapshot and display options.
The comparison uses the renderer's status, battery, and control labels, plus the selected counts and view.
Hidden fields do not cause a refresh.
The displayed connection minutes remain visible content and can cause routine updates.
An unchanged screen does not cause an update, including while connected or after a repeated button request.
A change that returns to the last drawn content clears the pending request without changing the last refresh time.
The panel refresh does not stop Bluetooth or button input.

## Catch cooldown

The button scheduler keeps cooldown data for each connection ID.
For a cooldown, the scheduler must first send a catch press.
The scheduler must receive the red signal a maximum of 15 seconds after that press.
The game target must identify a catch attempt.
A red signal after a spin does not start a catch cooldown.

More errors use intervals of 30, 60, 120, then 300 seconds.
The maximum interval is 300 seconds.
The scheduler clears the attempt context after one result.
Duplicate error signals do not extend the interval.

The scheduler removes queued catch presses when a cooldown starts.
The scheduler also prevents presses for unknown event patterns during the cooldown.
Enabled spins and other phones stay available.
A spin result does not identify the received items.
Thus, a spin result does not remove the cooldown.

The `PGP_EVENT_CAUGHT` event sets the cooldown level to zero.
An explicit catch-setting change also removes the cooldown.
Connection and disconnection hooks clear the temporary data.
The scheduler clears the data before the system gives that connection ID to a different phone.

After expiry, the next applicable game notification can cause a catch attempt.
The scheduler does not send a button notification for an expired target.
The screen shows `WAIT` if one or more enabled phones have a cooldown.
The status text gives the number of these phones.

The screen and cooldown use different timing rules.
A 30-second interval can end before the screen shows `WAIT`.

## Counts and memory

Session counts include all phones since the last restart.
A new connection does not set these counts to zero.
Lifetime counts include remembered phones and pending counts for active phones.
The bond limit in `sdkconfig.defaults` is 15 phones.

The firmware saves pending lifetime data after 16 counted events.
Snapshot maintenance also saves this data approximately each minute.
Disconnection and controlled restarts cause more writes.
After a failed disconnect write, RAM keeps the pending totals by phone address.
The cache has capacity for all 15 remembered phones.
Connection ID reuse does not replace these pending totals.
Periodic maintenance retries the writes, and a reconnecting phone continues from its pending totals.
Forgetting or evicting a phone also removes its pending totals.
If data erasure fails, eviction keeps the remembered phone, bond, and pending totals for retry.
If the final index write fails while forgetting one phone, the address stays available for another attempt.
New and renamed phone records stay marked as unsaved after failed index writes.
A later touch retries the write without changing recency.
Sudden power loss can remove pending counts.

The function to forget one phone removes its lifetime counts.
Forget Pairings erases the default NVS records and the diagnostic journal.
It keeps `pgpsecret`.
A microSD driver is not necessary because NVS keeps the records.
The microSD slot and display use the same SPI bus.

## Flash memory and updates

Usual uploads write the bootloader, partition table, OTA metadata, and application.
The uploads do not write to NVS at `0x9000` or `pgpsecret` at `0x29000`.
The shared credential set is in the application image.
A custom credential set is in NVS.

Each application slot has a capacity of 4 MB.
Companion OTA accepts the `paper_catch` project identifier during a 2-minute update interval.
A new image confirms operation after 60 seconds.
The OTA system can load the previous image after an error during start.

A full erase removes saved custom credentials, bonds, settings, and counts.
A new installation of the default firmware gives access to its shared credential set again.

## Compilation and tests

PlatformIO uses Espressif32 6.10.0 and ESP-IDF 5.4.0.
The root CMake file disables the IDF Component Manager.
The bootstrap program selects both M5Stack components from the specified source revisions.
An ESP-IDF compilation without PlatformIO uses the same CMake project and SDK defaults.
The root CMake file adds the `esp_psram` dependency for M5GFX.
The M5GFX source files have no changes.

For an ESP-IDF compilation without PlatformIO, use IDF 5.4.0 and this procedure:

1. Get the specified libraries.

   ```sh
   python tools/bootstrap.py
   ```

2. Select the processor.

   ```sh
   idf.py set-target esp32s3
   ```

3. Compile the firmware.

   ```sh
   idf.py build
   ```

`tools/test_native.py` starts the protocol and application tests.
`tools/preview_ui.py` starts the renderer tests and makes example PNG files.
The Python tests include import validation, NVS image generation, and header generation without private exports.
The [test records](build-validation.md) give the results.
The [hardware checklist](hardware-validation.md) gives the remaining procedures.
