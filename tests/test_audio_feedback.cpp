#include "../main/audio_feedback.h"
#include <assert.h>
#include <stdio.h>

int main() {
    AudioPolicy policy;
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_POKEMON_IN_RANGE, 0, 0) == AudioCue::Pokemon);
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_NEW_POKEMON_IN_RANGE, 0, 500) == AudioCue::None);
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_POKESTOP_IN_RANGE, 0, 500) == AudioCue::Stop);
    assert(policy.select(DIAG_RESPONSE_QUEUED, 1, 1000, 500) == AudioCue::None);
    assert(policy.select(DIAG_RESPONSE_SENT, 1, 0, 1500) == AudioCue::Sent);
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_CAUGHT, 0, 1600) == AudioCue::Success);
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_FLED, 0, 1700) == AudioCue::Fled);
    assert(policy.select(DIAG_RESPONSE_SENT, 1, 1, 1800) == AudioCue::Warning);
    assert(policy.select(DIAG_COOLDOWN_START, 30, 1, 1900) == AudioCue::None);
    assert(policy.select(DIAG_RESPONSE_TIMEOUT, 1, 15000, 11800) == AudioCue::Warning);
    assert(policy.select(DIAG_AUDIO_CUE, 1, 1, 12000) == AudioCue::None);
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_ITEMS_RECEIVED, 0, 12000) == AudioCue::Items);
    assert(audio_sample(AudioCue::Success) == AudioSample::Caught);
    assert(audio_sample(AudioCue::Items) == AudioSample::Items);
    assert(audio_sample(AudioCue::Pokemon) != audio_sample(AudioCue::Stop));
    assert(audio_sample(AudioCue::Sent) != audio_sample(AudioCue::Fled));
    assert(audio_sample(AudioCue::Test) == AudioSample::Caught);
    assert(audio_sample(AudioCue::Ready) == AudioSample::None);
    // A wrapped timer must reopen a rate gate, while a stale callback must not.
    policy = {};
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_POKEMON_IN_RANGE, 0, UINT32_MAX - 500) ==
           AudioCue::Pokemon);
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_POKEMON_IN_RANGE, 0, 100) == AudioCue::None);
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_POKEMON_IN_RANGE, 0, 500) == AudioCue::Pokemon);
    assert(policy.select(DIAG_GAME_EVENT, PGP_EVENT_POKEMON_IN_RANGE, 0, 400) == AudioCue::None);
    AudioMuteHold hold;
    assert(!hold.update(true, false));
    assert(hold.update(true, true));
    assert(!hold.update(true, true));
    assert(!hold.update(false, false));
    assert(hold.update(true, true));
    puts("Audio mapping, rate limits, timer wrap, and hold latch passed");
}
