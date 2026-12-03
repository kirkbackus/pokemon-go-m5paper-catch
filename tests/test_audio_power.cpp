#include "../main/audio_power.h"
#include <assert.h>
#include <stdio.h>

struct Speaker {
    bool fail = false, powered = false, playing = false;
    unsigned starts = 0, stops = 0;
    bool begin() {
        ++starts;
        powered = true; // A failed driver start can still power the codec.
        return !fail;
    }
    void end() {
        assert(!playing); // Standby must never cut off a submitted cue.
        ++stops;
        powered = false;
    }
    bool isPlaying() const { return playing; }
};

static void test_bursts_idle_and_wake() {
    Speaker speaker;
    AudioPower<Speaker> power(speaker);
    assert(power.wait_ms(0, true) == UINT32_MAX);
    assert(!power.sleep_if_due(0, false));
    assert(power.wake(0) && speaker.starts == 1);
    power.used(250);
    assert(power.wake(500) && speaker.starts == 1); // A burst keeps the same codec and driver.
    assert(power.wait_ms(10249, true) == 1);
    assert(!power.sleep_if_due(10249, true));
    speaker.playing = true;
    assert(power.wait_ms(10250, true) == AudioPower<Speaker>::playing_retry_ms);
    assert(!power.sleep_if_due(10250, true));
    speaker.playing = false;
    assert(power.sleep_if_due(10250, true) && !speaker.powered && speaker.stops == 1);
    assert(power.ready() && !power.awake());
    assert(power.wait_ms(20000, true) == UINT32_MAX);
    assert(!power.sleep_if_due(20000, true) && speaker.stops == 1);
    assert(power.wake(20000) && speaker.starts == 2 && speaker.powered);
}

static void test_muted_confirmation_and_driver_failure() {
    Speaker speaker;
    AudioPower<Speaker> power(speaker);
    speaker.fail = true;
    assert(!power.wake(0));
    assert(!power.ready() && !power.awake() && !speaker.powered && speaker.stops == 1);
    assert(power.wait_ms(100000, true) == UINT32_MAX); // A failed start must not cause retry polling.
    speaker.fail = false;
    assert(power.wake(100000) && power.ready());
    power.used(100500); // The mute confirmation has finished submitting its samples.
    assert(power.wait_ms(100599, false) == 1);
    assert(!power.sleep_if_due(100599, false)); // Retain the DMA tail even after isPlaying clears.
    assert(power.sleep_if_due(100600, false));
    assert(power.wake(100700)); // A USB test or an unmute command can wake a muted speaker.
    power.used(101000);
    assert(power.wait_ms(101100, true) == 9900); // An unmute restores the usual idle interval.
}

static void test_timer_wrap() {
    Speaker speaker;
    AudioPower<Speaker> power(speaker);
    const uint32_t start = UINT32_MAX - 5000;
    assert(power.wake(start));
    assert(power.wait_ms(start + 9999, true) == 1);
    assert(power.sleep_if_due(start + 10000, true));
    assert(power.wake(UINT32_MAX - 50));
    assert(power.wait_ms(48, false) == 1);
    assert(power.sleep_if_due(49, false));
}

int main() {
    test_bursts_idle_and_wake();
    test_muted_confirmation_and_driver_failure();
    test_timer_wrap();
    puts("Audio standby: bursts, active playback, DMA tail, failure cleanup, restart, and timer wrap passed");
}
