#pragma once
#include <stdint.h>

// Owned by the audio task. The speaker adapter makes lifecycle checks testable
// without changing the board driver's codec, sample rate, or volume settings.
template <class Speaker> class AudioPower {
  public:
    static constexpr uint32_t idle_ms = 10000, drain_ms = 100, playing_retry_ms = 20, warmup_ms = 60;
    explicit AudioPower(Speaker &speaker) : speaker_(speaker) {}

    bool wake(uint32_t now) {
        if (awake_)
            return true;
        ready_ = speaker_.begin();
        if (!ready_) {
            // begin() can leave a partially initialized codec or I2S driver.
            speaker_.end();
            return false;
        }
        awake_ = true;
        used(now);
        return true;
    }
    void used(uint32_t now) { used_at_ = now; }
    bool awake() const { return awake_; }
    bool ready() const { return ready_; }

    uint32_t wait_ms(uint32_t now, bool enabled) const {
        if (!awake_)
            return UINT32_MAX;
        uint32_t age = now - used_at_, interval = enabled ? idle_ms : drain_ms;
        if (age < interval)
            return interval - age;
        // isPlaying can clear before the last DMA samples leave the device.
        // The drain interval above also protects that tail after a mute cue.
        return speaker_.isPlaying() ? playing_retry_ms : 0;
    }
    bool sleep_if_due(uint32_t now, bool enabled) {
        if (wait_ms(now, enabled) != 0)
            return false;
        speaker_.end();
        awake_ = false;
        return true;
    }

  private:
    Speaker &speaker_;
    uint32_t used_at_ = 0;
    bool awake_ = false, ready_ = false;
};
