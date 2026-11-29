# LED signals

Firmware 0.6.0 controls the two RGB LEDs independently.
The status LED is the LED that stays blue or green between game events.
The other LED is the activity LED.
The LED task continues during screen drawing and panel refreshes.
The global LED setting enables or disables both LEDs.

## Status LED

| Signal | Meaning |
| --- | --- |
| Steady blue | Ready for a game connection |
| Steady green | Game connection active |
| Green flashes | The game sent a Pokémon prompt |
| Blue flashes | The game sent a PokéStop prompt |
| White pulse | A physical button input, approximately 350 ms |
| Amber | No active credential set |
| Off | Bluetooth paused, LEDs disabled, or an interval between target flashes |

A target indication uses two 250 ms flashes, with dark intervals, during 800 ms.
All Pokémon prompts use green.
The LED shows target prompts even when an automatic response is disabled.
The status LED keeps its flash timing when the same connection sends a new prompt with the same color.
Those prompts cannot stop an active flash.

## Activity LED

| Signal | Meaning |
| --- | --- |
| White | The Bluetooth stack accepted a button notification |
| Green | Catch result from the game |
| Blue | Items received from the game |
| Red | Flee result from the game |
| Amber | Game warning, send error, skipped response, canceled response, or response timeout |
| Amber pulse every 2 seconds | Catch cooldown, when no other activity indication is active |
| Off | No active response indication, or LEDs disabled |

A queued response does not cause white.
White starts only after the Bluetooth stack accepts the notification.
A fast outcome keeps the white send indication for approximately 350 ms.
White then changes to the outcome color.

The activity LED keeps the outcome color for approximately 2 seconds.
A new target on the same connection can remove the previous outcome after approximately 400 ms.
A new send can replace the previous outcome immediately.
The catch cooldown pulse uses 200 ms in each 2-second interval.

After 15 seconds without an outcome, white changes to amber.
The journal records `response_timeout` with the connection identifier and action kind.
This timer does not cause a new button press or change catch cooldowns.
A subsequent outcome can replace amber.

## Interpret a sequence

For a Pokémon, the usual sequence is a green status flash, white activity, then green or red activity.
Green activity means a catch.
Red activity means a flee.

For a PokéStop, the usual sequence is a blue status flash, white activity, then blue activity.
Blue activity means that the game sent an item result.
The accessory does not receive the item list.

A target flash with amber activity and no white can identify a skipped response.
The journal gives the cause, such as an off setting, catch cooldown, or prompt duration.
If white continues, examine the journal for a game outcome.

An unknown game pattern can cause a sent response without a target flash.
The journal identifies that action as `unknown`.

With multiple phones, the status LED shows the latest target prompts.
While white is active, the activity LED follows the latest sent response.
An outcome from a different connection does not replace that white indication.
The [journal](diagnostics.md) identifies connections and records all events.

## Device checks

1. Use the [hardware checklist](hardware-validation.md#debug-leds).
2. Export the journal after a sequence that needs inspection.
3. Compare the target prompt, queued response, send result, and game outcome.

The LEDs are diagnostic indications.
The game controls target selection and outcome timing.
