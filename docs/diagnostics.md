# Diagnostic journal

Firmware 0.5.0 records diagnostic events without a USB connection.
The journal uses the `paper_diag` namespace in default NVS.
A microSD card is not necessary.
The [README](../README.md) gives the firmware installation procedure.
The [0.5.0 test records](build-validation.md#usb-installation-and-journal-test) give correct results for USB export and saved records after a restart.

## Export the journal

1. Install the Python packages from `tools/requirements.txt`.
2. Connect the device with a USB data cable.
3. Close other USB monitors.
4. Replace `COM7` with the device port.
5. Export the journal.

   ```sh
   python tools/diagnostics.py --port COM7 --output .cache/papercolor-diagnostics.jsonl
   ```

The [export program](../tools/diagnostics.py) does not request a reset or erase.
It writes the output file only after a full response with the correct record count.
Live console messages are not part of the output file.
The program reads USB data in blocks of bytes and assembles JSONL lines in memory.
The program adds field names in each event's `detail` object.

Without `--output`, the program makes a file in `.cache/diagnostics/`.
The default timeout is 30 seconds.
The `--timeout` option changes this interval.
The command does not change game settings.

## Storage and timing

The journal has 64 blocks with a maximum of 32 records in each block.
The maximum capacity is 2,048 events.
When a new block is necessary, the recorder replaces the oldest block.
Thus, the journal can have fewer than 2,048 events after rollover.
The retention period depends on event frequency.

The usual write interval is 10 seconds.
A full block can cause a write after a minimum interval of one second.
An export or companion restart can request a flush immediately.
The writer retries storage errors.
It does not erase NVS to repair a journal error.

A sudden reset or power loss can remove pending records.
A storage error or queue overflow can cause more record loss.
The export contains error and loss counters.
The export also includes pending records in RAM.
The recorder sets these counters to zero at each restart.
The `health` events keep previous counter values when the writer saves those events.

Usual firmware updates keep the journal.
Forget Pairings, an NVS reset, and a full flash erase remove the journal.
Crash dumps use a different flash partition.

## Record time

Each event has a `boot` identifier and `ms` elapsed since that boot.
The device does not set calendar dates for events.
The host adds `retrieved_at_utc` to the export header.
This value gives the retrieval time only.

The `conn` field is a temporary Bluetooth connection identifier, not a phone identity.
The value `65535` identifies an event without a connection.
The system can use the same connection identifier after disconnection.

## Export fields

The first JSONL object has `type: begin`.
The last object has `type: end` and the event count.
The objects between them have `type: event`.
The `request` field identifies one export request.
The export schema is version 1.

| Field | Meaning |
| --- | --- |
| `seq` | Increasing event position in the journal. Records can be missing |
| `boot` | Device start identifier |
| `ms` | Elapsed milliseconds for that boot |
| `firmware` | Firmware version that made the record |
| `event` | Event name |
| `conn` | Temporary connection identifier |
| `a`, `b` | Numeric arguments for that event |
| `detail` | Field names that the host adds from `a` and `b` |

| Header or end field | Meaning |
| --- | --- |
| `storage_ready` | The recorder opened its store in flash memory |
| `flushed` | The export flush request completed correctly |
| `pending` | Number of unsaved records in the active block at snapshot time |
| `queue_dropped` | Current-boot records that the recorder could not accept |
| `storage_errors` | Current-boot errors when the recorder opened or wrote storage |
| `read_errors` | Incorrect blocks or read errors found during this boot |

## Event names

| Event | Arguments `a` and `b` |
| --- | --- |
| `boot` | Reset reason and reserved zero |
| `identity` | Credential source enum and reserved zero |
| `game_event` | PGPemu game event enum and reserved zero |
| `game_packet` | Packet length and total pattern milliseconds |
| `prompt` | Action kind and catch mode plus spin flag |
| `response_request` | Action kind and selected delay milliseconds |
| `response_queued` | Action kind and scheduled delay milliseconds |
| `response_skipped` | Action kind and skip reason |
| `response_canceled` | Action kind and reserved zero |
| `response_sent` | Action kind and ESP-IDF send result |
| `response_timeout` | Action kind and elapsed milliseconds without a game outcome |
| `led_ready` | Configured LED count and task interval in milliseconds, or zero for event notifications |
| `audio_ready` | Master volume and speaker, sound, and storage flags |
| `audio_cue` | Cue identifier and playback queue result |
| `audio_setting` | Sound enabled flag and save result |
| `audio_dropped` | Cue identifier and cause: 1 for full queue, 2 for old cue |
| `audio_power` | Speaker state: 0 for standby, 1 for awake, 2 for start failure. The second field is reserved zero. |
| `cooldown_start` | Cooldown seconds and level from 1 to 4 |
| `cooldown_end` | End reason and reserved zero |
| `button` | ASCII button letter and hold milliseconds or zero for a click |
| `setting_changed` | Setting kind and previous value and new value |
| `settings_loaded` | Catch mode and spin flag and storage-read result |
| `settings_saved` | Phone slot and save result |
| `control_setting` | Companion opcode and phone slot and value |
| `display` | Catch, spin, and totals modes and connection and warning states |
| `health` | Dropped-record count and storage-error count |

The host gives action kinds as `unknown`, `catch`, or `spin`.
An A-button hold record at 500 ms identifies the click suppression threshold.
An A-button hold record at 1,500 ms identifies a sound command.
Catch modes are `0` for off, `1` for all, and `2` for new Pokémon only.
Skip reasons include `setting_off`, `catch_cooldown`, `prompt_too_short`, `target_changed`, and `disconnected`.

A canceled response means that the scheduler removed a pending press.
A correct send result means that the Bluetooth stack accepted the notification.
The game result is a subsequent event.

The LED model records `response_timeout` after 15 seconds without a game outcome for the latest sent response.
This diagnostic timer does not send a retry or change catch cooldowns.
A subsequent game outcome can replace the amber indication.
The [LED guide](led-debugging.md) gives the color sequence.

For `audio_ready`, bit 0 identifies speaker initialization, bit 1 identifies enabled sound, and bit 2 identifies storage access.
The host adds field names for these flags and the audio cue identifiers.

Audio cue 11 identifies items received in firmware 0.8.0.
Cue 5 identifies a catch in 0.8.0 and either successful outcome in 0.7.0.
USB demo cues use the reserved connection identifier, with no game-event records.

A correct `audio_cue` result means that the speaker driver accepted the tones.
It does not measure sound output.
The [audio guide](audio-cues.md) gives the sound commands and cue meanings.

The records do not contain credential values, Bluetooth addresses, phone names, or packet contents.
The journal does not record general ESP-IDF console text.

## Inspect a missed response

1. Find the applicable boot and connection.
2. Find the `game_packet` and `prompt` events.
3. Examine the `response_request` delay.
4. Find the subsequent queued, skipped, canceled, or sent event.
5. Examine the skip reason or send result.
6. Examine the cooldown events for that connection.
7. Compare button inputs, companion commands, setting changes, and restored settings.
8. Compare the `display` event with the setting-change time.

A missing `game_packet` means that the recorder has no LED-pattern message for that interval.
Record loss also removes event records.
Examine the loss counters with the event records.

The [hardware checklist](hardware-validation.md#diagnostic-journal) gives the device tests.
