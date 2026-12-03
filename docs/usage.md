# Usage reference

The [quick start](../README.md#quick-start) gives installation and pairing instructions.
The [button table](../README.md#buttons) gives physical controls.

## Multiple phones and Bluetooth pause

One game connection is the default setting.
The PGPemu companion application can increase the limit to four game connections.
It can change catch and spin settings for each phone.

Short presses on A and B change settings for all connected game phones.
The firmware saves the settings for each phone.
Sound settings also stay after a restart.

Hold C for 2 seconds to close game connections and stop Bluetooth advertising.
Hold C again to start advertising.
This pause is temporary unless the companion application saves the global setting.

## Screen

The green and blue marks on the left edge identify buttons A and B.
The yellow top mark identifies button C.
The [screen asset instructions](../assets/ui/README.md#button-color-marks) give mark dimensions and positions.

| Icon | Count |
| --- | --- |
| Poké Ball | Pokémon caught |
| Footprint | Pokémon fled |
| PokéStop | Spin results |

The catch rate is the catch count divided by the sum of catches and flees.
An em dash identifies an unavailable value.
The green and blue areas show catch and spin settings.
The yellow area gives button C instructions.

| State | Meaning |
| --- | --- |
| `ON` | Automatic action enabled |
| `OFF` | Automatic action disabled |
| `MIXED` | Different phone settings, or the mode for new Pokémon only |
| `WAIT` | Catch cooldown on one or more enabled phones |

The status text gives the number of phones in a cooldown.

Count and battery updates normally use a 5-minute interval.
Button inputs and status changes can cause an earlier update.
The minimum interval between screen updates is 35 seconds.
After the first frame, unchanged content does not cause another refresh.
The displayed connection minutes count as content, so an otherwise idle connected screen can still update every five minutes.
A panel refresh takes approximately 15 to 30 seconds.
Bluetooth, buttons, LEDs, and audio continue to operate during refreshes.

The [LED guide](led-debugging.md) and [audio guide](audio-cues.md) give faster feedback and diagnostic timing details.

## Catch cooldown

A red balls/range signal after a recent catch attempt can start a catch cooldown.
More errors increase the interval through 30 seconds, 1 minute, 2 minutes, and 5 minutes.
The maximum interval is 5 minutes.
Enabled spins and other phones continue to operate.

After the interval, a new game notification can cause another catch attempt.
A catch result or manual catch-setting change removes the cooldown.
Spin results do not identify received items and do not remove the cooldown.

The cooldown starts immediately.
The screen shows `WAIT` at its next update.
The first 30-second interval can end before the screen changes.
The [architecture guide](architecture.md#catch-cooldown) gives event conditions and scheduler behavior.

## Counts and saved data

Session counts include all phones since the last restart.
Lifetime counts include remembered phones and use NVS.
The firmware saves pending counts after 16 counted events, approximately each minute, on disconnect, and before a controlled restart.
Sudden power loss can remove pending counts.

| Action | Effect on saved data |
| --- | --- |
| Usual USB or companion update | Keeps credentials, bonds, settings, lifetime counts, and diagnostic journal |
| Restart | Resets session counts |
| Forget one phone | Removes that phone's settings, bond, and lifetime counts |
| Forget Pairings | Removes bonds, settings, counts, and diagnostic journal. Keeps custom credentials |
| Full erase | Removes all saved records, including custom credentials |

A new default installation makes the shared credential set available again.
The [architecture guide](architecture.md#counts-and-memory) gives storage and failed-write behavior.
The [diagnostic guide](diagnostics.md) gives journal retention and export instructions.

## Protocol limits

The accessory receives event signals without Pokémon names, CP, IVs, shiny status, or remaining ball counts.
A balls/range signal can identify no Poké Balls or a PokéStop that is out of range.
A spin result does not identify the items received.
Pokémon GO selects the target.
The firmware cannot select PokéStops before Pokémon.

GO Plus + authentication and Great/Ultra Ball selection are not available.

## Firmware updates

For USB updates, repeat the [build and upload commands](../README.md#build-and-install).

For a companion update:

1. Hold B for 3 seconds.
2. In the companion application, select the Paper Catch `firmware.bin` image for this board.
3. Upload the image during the 2-minute update interval.

The firmware image is `.pio/build/papercolor/firmware.bin`.
The OTA service examines the `paper_catch` project identifier.
A new image confirms operation after 60 seconds.
The OTA system can load the previous image after an error during start.
