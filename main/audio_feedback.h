#pragma once
#include "paper_diag.h"
#include "pgp_control.h"
#include <stdint.h>

enum class AudioCue : uint8_t {
    None,
    Ready,
    Pokemon,
    Stop,
    Sent,
    Success,
    Fled,
    Warning,
    Enabled,
    Muted,
    Test,
    Items,
    Count
};
enum class AudioSample : uint8_t { None, Pokemon, Stop, Sent, Caught, Items, Fled, Warning };
inline AudioSample audio_sample(AudioCue cue) {
    switch (cue) {
    case AudioCue::Pokemon:
        return AudioSample::Pokemon;
    case AudioCue::Stop:
        return AudioSample::Stop;
    case AudioCue::Sent:
        return AudioSample::Sent;
    case AudioCue::Success:
    case AudioCue::Test:
        return AudioSample::Caught;
    case AudioCue::Items:
        return AudioSample::Items;
    case AudioCue::Fled:
        return AudioSample::Fled;
    case AudioCue::Warning:
        return AudioSample::Warning;
    default:
        return AudioSample::None;
    }
}
struct AudioTone {
    uint16_t hz, ms, gap_ms;
};
struct AudioPattern {
    AudioTone tones[2];
    uint8_t count;
};
inline AudioPattern audio_pattern(AudioCue cue) {
    switch (cue) {
    case AudioCue::Ready:
    case AudioCue::Enabled:
        return {{{880, 40, 50}, {880, 40, 0}}, 2};
    case AudioCue::Muted:
        return {{{400, 80, 0}, {}}, 1};
    default:
        return {};
    }
}

class AudioPolicy {
  public:
    static constexpr uint32_t stale_ms = 2000;
    AudioCue select(uint16_t event, uint32_t a, uint32_t b, uint32_t now) {
        AudioCue cue = AudioCue::None;
        if (event == DIAG_GAME_EVENT) {
            switch (a) {
            case PGP_EVENT_POKEMON_IN_RANGE:
            case PGP_EVENT_NEW_POKEMON_IN_RANGE:
                cue = AudioCue::Pokemon;
                break;
            case PGP_EVENT_POKESTOP_IN_RANGE:
                cue = AudioCue::Stop;
                break;
            case PGP_EVENT_CAUGHT:
                cue = AudioCue::Success;
                break;
            case PGP_EVENT_ITEMS_RECEIVED:
                cue = AudioCue::Items;
                break;
            case PGP_EVENT_FLED:
                cue = AudioCue::Fled;
                break;
            case PGP_EVENT_BAG_FULL:
            case PGP_EVENT_BOX_FULL:
            case PGP_EVENT_BALLS_EMPTY:
                cue = AudioCue::Warning;
                break;
            }
        } else if (event == DIAG_RESPONSE_SENT) {
            cue = b == 0 ? AudioCue::Sent : AudioCue::Warning;
        } else if (event == DIAG_RESPONSE_SKIPPED || event == DIAG_RESPONSE_CANCELED ||
                   event == DIAG_COOLDOWN_START || event == DIAG_RESPONSE_TIMEOUT) {
            cue = AudioCue::Warning;
        }
        if (cue == AudioCue::None)
            return cue;
        unsigned index = static_cast<unsigned>(cue);
        uint32_t interval = cue == AudioCue::Warning                            ? 10000
                            : cue == AudioCue::Pokemon || cue == AudioCue::Stop ? 1000
                            : cue == AudioCue::Sent                             ? 200
                                                                                : 250;
        if (valid_[index] && (static_cast<int32_t>(now - last_[index]) < 0 || now - last_[index] < interval))
            return AudioCue::None;
        valid_[index] = true;
        last_[index] = now;
        return cue;
    }

  private:
    bool valid_[static_cast<unsigned>(AudioCue::Count)] = {};
    uint32_t last_[static_cast<unsigned>(AudioCue::Count)] = {};
};

class AudioMuteHold {
  public:
    static constexpr uint32_t threshold_ms = 1500;
    bool update(bool pressed, bool threshold_reached) {
        if (!pressed)
            fired_ = false;
        else if (threshold_reached && !fired_) {
            fired_ = true;
            return true;
        }
        return false;
    }

  private:
    bool fired_ = false;
};
