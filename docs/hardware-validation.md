# Hardware checklist

The [README](../README.md) gives the installation procedure.
The [test records](build-validation.md) give the results for each version.
The compiled firmware is **0.8.2**.
The last USB installation with a verification record is **0.8.2**.

The December 2, 2026 USB tests installed the current power image and passed startup, standby, sound-command, and saved-mute checks.
The user reported clear sound and normal button, LED, and screen response.
The live game check confirmed a connection and three accepted catch responses, with one catch and two flee outcomes.
Saved-data partitions stayed unchanged during upload, and the first export retained all 2,031 previous journal records.
The [power image test record](build-validation.md#power-image-device-checks-december-2-2026) identifies the installed image and remaining measurements.

The user report includes catches and spins with previous firmware.
The 0.5.0 USB test kept journal records from two boots.
The export program did not reset the device.
The user saw LED light with the 0.5.1 brightness correction.

The 0.7.0 tests gave correct results for speaker initialization, USB sound commands, and the saved mute setting after a restart.
The user heard the start cues.
The 0.8.0 USB demo includes all seven game effects.
The user accepted the sound volume of 200.

The user accepted the 0.8.2 button color marks on November 29, 2026.

An earlier 0.8.2 image with code review fixes passed USB installation and startup checks on November 29, 2026.
The firmware confirmed operation after 60 seconds, and the diagnostic recorder reported no errors or dropped records.
All 2,027 records from the previous export remained available.
The [test records](build-validation.md#code-review-fixes) identify the installed image and startup warnings.
The final source checks include further persistence fixes that still need device tests.

Hardware tests stay necessary for version 0.8.2 with an empty credential store.
Tests for cooldown timing, multiple phones, battery data, and power consumption also stay necessary.

## Preparation

1. Record the board model.
2. Record the firmware version.
3. Record the phone OS.
4. If you use custom credentials, keep a backup in a different location.
5. Record the result of each test.

### Read USB logs

1. Replace `COM7` with the USB port name for the device.
2. Start the monitor.

   ```sh
   python -m platformio device monitor --port COM7 --baud 115200
   ```

## Default start

1. Compile the default firmware.
2. Install the firmware on a board with an empty credential store.
3. Make sure that the screen shows `Ready to pair`.
4. Make sure that the status LED is blue.
5. Make sure that the USB log contains `GO Plus identity: bundled shared default`.
6. Make sure that the USB log contains `credentials loaded`.
7. Make sure that the PSRAM test result is correct.

A missing `pgpsecret` namespace message can occur before the loader selects the shared credential set.
This message is usual for an empty store if the application then starts correctly.

## Custom credential set

This test is optional for an installation that uses the shared credential set.

1. Import a custom credential set through USB.
2. Restart the device.
3. Make sure that the USB log contains `GO Plus identity: stored credentials`.
4. Install a usual firmware update.
5. Make sure that the custom credential set stays active.
6. Make sure that the device keeps the bonds, settings, and saved counts.

## Game operation

1. Pair the device in Pokémon GO.
2. Make sure that the status LED is green.
3. Make sure that the screen shows `Connected`.
4. Cause a Pokémon catch attempt.
5. Cause a PokéStop spin.
6. Compare the counts with the game Journal.

A correct result on one phone does not give compatibility data for all iOS or Android versions.

## Buttons and screen

The [button color mark table](../assets/ui/README.md#button-color-marks) gives the dimensions and positions for 0.8.2.

1. With the USB connector at the bottom, examine the color marks.
2. Compare the color marks with the dimensions and positions in the table.
3. Push button A at the top left one time.
4. Make sure that the catch setting changes.
5. Push button B at the bottom left one time.
6. Make sure that the spin setting changes.
7. Push top-center button C one time.
8. Make sure that the screen changes between session and lifetime counts.
9. Make sure that the catch and spin icons and setting text are in the center of their areas.
10. Disconnect the game.
11. Connect the game again.
12. Make sure that the device keeps the phone settings.

## Audio cues

1. Enable sound with the [USB sound command](audio-cues.md#usb-sound-test).
2. Make sure that two short tones occur.
3. Hold green button A for 1.5 seconds.
4. Make sure that one low confirmation tone occurs.
5. Make sure that the catch setting stays the same.
6. Restart the device.
7. Make sure that no start cue occurs.
8. Hold button A for 1.5 seconds again.
9. Make sure that two short confirmation tones occur.
10. Cause a Pokémon prompt and a PokéStop prompt.
11. Compare the target cues, send cues, and outcome cues with the game and LEDs.
12. Make sure that audio continues during a screen refresh.

The [audio guide](audio-cues.md) gives the cue meanings and rate limits.
The USB demo gives the seven game effects without game actions.
Examine the cue sequence and relative sound levels.

The usual refresh policy also applies to button C.

## Refresh and response

The December 3 unchanged-content changes passed host tests and compilation but still need installation and device checks.
Use real count, battery, or status changes when checking routine refresh intervals.
The normal connected status shows elapsed minutes, which count as changes.

1. Monitor a minimum of three panel refreshes.
2. Make sure that usual updates use an interval of 5 minutes.
3. Make sure that all updates obey the minimum interval of 35 seconds.
4. During BUSY, push a button.
5. Make sure that the status LED shows white immediately.
6. Make sure that Bluetooth continues to operate.
7. Make sure that no watchdog reset occurs.
8. Make sure that the next screen image shows the applicable state.

### Unchanged content

1. Keep the displayed counts, battery, charging indication, and status unchanged for more than five minutes.
2. Make sure that no extra `display` journal event occurs.
3. Cause a visible change.
4. Make sure that the next eligible update displays the new content.
5. Immediately after a refresh, press C twice within the 35-second minimum interval.
6. With other displayed content unchanged, make sure that the reverted view does not cause another refresh.

For a connected test, use a stable status that does not show changing connection minutes, such as a warning.
Changes to connection minutes must still update the normal connected status.

## Catch cooldown

1. Set automatic catch to `ON`.
2. Set automatic spin to `ON`.
3. With no Poké Balls, cause a catch attempt.
4. Make sure that catch attempts stop during the cooldown.
5. After more errors, measure the intervals of 30, 60, 120, and 300 seconds.
6. Make sure that the maximum interval is 300 seconds.
7. During a cooldown, cause usual Pokémon notifications.
8. Make sure that these notifications do not remove the cooldown.
9. During a cooldown, cause duplicate red signals.
10. Make sure that these signals do not extend the cooldown.
11. Make sure that enabled spins stay available.
12. After an out-of-range spin, make sure that a catch cooldown does not start.
13. After the game catches a Pokémon, make sure that the cooldown level is zero.
14. Change catch to `OFF`.
15. Change catch to `ON`.
16. Make sure that a manual setting change removes the cooldown.

The screen shows `WAIT` at the next screen update.
The first 30-second interval can end before the screen changes.
The game controls phone notifications.
The firmware controls accessory presses.

## Debug LEDs

1. Connect Pokémon GO.
2. Enable automatic catch.
3. Enable automatic spin.
4. Make sure that the status LED stays green between events.
5. Cause a Pokémon prompt.
6. Make sure that the status LED flashes green.
7. Make sure that the activity LED shows white when the device sends its response.
8. Compare the outcome color with the game result and journal.
9. Cause a PokéStop prompt.
10. Make sure that the status LED flashes blue.
11. Make sure that the activity LED shows white, then blue after items arrive.
12. Disable automatic catch.
13. Cause a Pokémon prompt.
14. Make sure that the status LED flashes green and the activity LED shows amber.
15. Make sure that no white activity indication occurs for this skipped response.
16. Enable automatic catch.
17. Compare any timeout indication with the `response_timeout` journal event.
18. Do these checks during a panel refresh.

The [LED guide](led-debugging.md) gives all outcome colors.
With multiple phones, the journal identifies the connection for each event.

## Multiple phones

1. Enable more game connections in the companion application.
2. Connect a second phone.
3. Examine the settings and counts for each phone.
4. Make sure that buttons A and B change all active game connections.
5. Cause a catch cooldown on one phone.
6. Make sure that the other phone can continue.
7. Make sure that the status text gives the number of phones in a cooldown.

## Pause and saved counts

1. Hold button C for 2 seconds.
2. Make sure that game connections close.
3. Make sure that Bluetooth advertising stops.
4. Hold button C for 2 seconds again.
5. Connect the game with the existing bond.
6. Disconnect the game usually.
7. Restart the device.
8. Make sure that lifetime counts stay.
9. Make sure that session counts are zero.

Sudden power removal can remove pending counts.

## Battery and power

1. Connect USB power.
2. Compare the battery percentage with the PMIC data.
3. Compare the charge indication with the PMIC data.
4. Compare the BLE Battery Service value with the device value.
5. Disconnect USB power.
6. Do steps 2 to 4 again.
7. Measure the current.
8. Measure the temperature during operation.

Measured data is necessary for a battery-runtime statement.

### Power optimization comparison

Startup checks confirmed the CPU configuration and reported disabled microSD power.
Current and battery-runtime measurements are still necessary.
Use the previous firmware and the optimized firmware with the same phone, battery charge, and sound setting.
Disconnect USB for battery current measurements.

1. Make sure that startup reports `Unused microSD power disabled`.
2. Make sure that startup reports `CPU power management: idle 80 MHz, active 160 MHz, APB 80 MHz`.
3. Measure average current during advertising and during a game connection without targets.
4. Measure average current during catches, spins, sound playback, and screen refreshes.
5. Compare response timing, successful operations, and connection errors between the two images.
6. Test reconnection and multiple phones.
7. Test buttons and sound during a screen refresh.
8. Compare battery runtime under the same workload.

The generated SDK configuration must contain `CONFIG_PM_ENABLE=y` and `CONFIG_BT_CTRL_MODEM_SLEEP=y`.
It must also contain `CONFIG_BT_CTRL_LPCLK_SEL_MAIN_XTAL=y`.
The [development instructions](development.md#sdk-configuration-changes) explain configuration regeneration for existing checkouts.

### Task waits and speaker standby

The December 2 USB checks passed standby, mute persistence, and command tests after port reopening.
Physical cable reconnection, PokéStop feedback, and current measurements still need tests.
Use a USB journal export to examine the `audio_power` events.

1. Enable sound.
2. Wait at least 11 seconds without audio cues.
3. Make sure that the journal records speaker standby.
4. Use the USB sound test.
5. Make sure that the first cue has no click or missing samples.
6. Compare cue latency and volume with the previous firmware.
7. Repeat the test after multiple standby cycles.
8. Disable sound.
9. Make sure that the final confirmation cue finishes before standby.
10. Use the USB sound test with sound disabled.
11. Make sure that the saved sound setting stays disabled.
12. Test USB commands after cable removal and reconnection.
13. Test the target flashes, white send indication, outcome colors, and response timeout.
14. Test the catch cooldown blink and physical button indication.
15. Do the power comparison again with these source changes.

## Companion and OTA

1. Examine the companion settings and diagnostics.
2. Hold button B for 3 seconds.
3. Upload the `paper_catch` firmware image for this board during the 2-minute update interval.
4. Make sure that the device confirms the image after 60 seconds.
5. Use an image with a different project identifier for the OTA test.
6. Make sure that the OTA service rejects this image.

Default firmware has a credential set.
The USB importer is the method for a custom credential set.

## Connection recovery

1. Disconnect the accessory in Pokémon GO.
2. Remove the previous phone bond.
3. Pair the accessory again.

Forget Pairings removes default NVS records but keeps custom credentials in `pgpsecret`.
A full erase removes custom credentials also.
A new default installation makes the shared credential set available again.
A credential-partition initialization error does not cause an automatic erase.

Before you share logs, remove private credential data.

## Diagnostic journal

1. Install firmware 0.5.0 or a subsequent version.
2. Disconnect USB.
3. Connect Pokémon GO.
4. Change a catch or spin setting with its button.
5. Cause game catch and spin events.
6. Wait a minimum of 12 seconds after these events.
7. Restart the device.
8. Connect USB.
9. Export the journal with the [diagnostic procedure](diagnostics.md#export-the-journal).
10. Make sure that records from each boot are available.
11. Make sure that the setting-change records agree with the button inputs.
12. Make sure that the response records give the sent or skipped result.
13. Make sure that `storage_ready` is `true`.
14. Make sure that `queue_dropped`, `storage_errors`, and `read_errors` are zero.
15. Export the journal while game events continue.
16. Make sure that game operation continues during the export.

A hard reset can remove pending records from the last usual write interval.
The export program does not request a device reset.
