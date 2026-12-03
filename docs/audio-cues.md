# Audio cues

Firmware 0.8.2 uses Pokémon GO sound effects for game events.
The internal PaperColor speaker gives these audio cues.
Sound is enabled by default.
The master volume is 200 on a scale from 0 to 255.
The LEDs and audio cues use the same diagnostic events.
The audio task continues during screen refreshes.

## Speaker standby

After 10 seconds without audio, the firmware disables the codec, amplifier, and I2S driver.
Cues within that interval share the active driver.
With sound disabled, the firmware retains a 100 ms drain interval after the final cue before standby.
The task does not enter standby while the driver reports active playback.

The first cue after standby allows at least 60 ms for hardware initialization before playback.
The firmware keeps the same volume, output sample rate, and sound files.
The `audio_power` journal event identifies standby, wake, and failed starts.
Hardware tests must check sound quality and latency after repeated standby cycles.

## Cue meanings

| Cue | Meaning |
| --- | --- |
| Two short middle tones | Start complete or sound enabled |
| `Pokemon appear` | Pokémon prompt received |
| `Pokestop open` | PokéStop prompt received |
| `Click ok` | The Bluetooth stack accepted a button notification |
| `Ball gotcha` | Catch result received |
| `Pokestop item` | Item result received |
| `Pokemon run` | Flee result received |
| `SEQ SE DECIDE4 error` | Warning, skipped response, canceled response, send error, catch cooldown, or response timeout |
| One low tone after an A hold | Sound disabled |

A queued button response does not cause the send sound.
The accepted button notification and the game outcome are separate events.
The game sends a subsequent outcome event.
The sound test does not cause game events or change counts.

## Sound control

1. Hold green button A at the top left for 1.5 seconds.
2. Release the button after the confirmation cue.

Each hold changes sound between on and off.
The firmware saves this setting in NVS.
The setting stays after a restart or usual firmware update.
A short A click changes the automatic catch setting.
The sound setting and LED setting have different controls.

The off confirmation uses one final low tone.
With sound disabled, a restart does not cause the start cue.
The screen does not show the sound setting.

## USB sound test

1. Connect the device with a USB data cable.
2. Close other USB monitors.
3. Replace `COM7` with the device port.
4. Enter the test command.

   ```sh
   python tools/diagnostics.py --port COM7 --sound test
   ```

The test plays the catch-result effect even with sound disabled.
It does not change the saved sound setting.
The response gives the speaker state and playback result.
A correct playback result means that the driver accepted the tones.
It does not measure sound at the speaker.

To hear all seven game effects, enter this command:

```sh
python tools/diagnostics.py --port COM7 --sound demo
```

The sequence is Pokémon, PokéStop, accepted press, catch, items, flee, then warning.
The demo does not change game counts or the saved sound setting.

To enable sound, enter this command:

```sh
python tools/diagnostics.py --port COM7 --sound on
```

To disable sound, enter this command:

```sh
python tools/diagnostics.py --port COM7 --sound off
```

## Timing and limits

Repeated Pokémon cues and PokéStop cues have a minimum interval of one second for each kind.
Send cues have a minimum interval of 200 ms.
Outcome cues have a minimum interval of 250 ms for each kind.
All warning causes use one shared 10-second interval.
These intervals limit repeated sounds without a change to game actions.

The audio queue has a capacity of eight game cues.
The task removes cues that are more than two seconds old.
A full queue can also remove a new cue.
Sound controls use a separate queue with a capacity of four commands.
The journal records playback results and removed cues.
The [diagnostic instructions](diagnostics.md) give the record fields.

The firmware contains seven PCM WAV files in flash memory.
The files use 22,050 Hz mono audio with signed 16-bit samples.
Each effect has a duration of approximately 0.1 to 1.1 seconds.
The preparation program removes edge silence and sets the maximum peak level to 70 percent.
The [audio asset records](../assets/audio/README.md) identify the sources and conversion procedure.

The cues identify generic game events.
They cannot identify a Pokémon species or the items from a PokéStop.
Battery-runtime and sound-level measurements are not available.
