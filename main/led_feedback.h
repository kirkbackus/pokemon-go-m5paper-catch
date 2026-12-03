#pragma once
#include "paper_diag.h"
#include "pgp_control.h"
#include <stdint.h>

// Pure event/timing model. The platform wrapper serializes access.
class LedFeedback {
  public:
    static constexpr uint32_t green = 0x002800, blue = 0x000028, white = 0x1e1e1e, red = 0x280000,
                              amber = 0x230f00;
    static constexpr uint32_t seen_ms = 800, press_min_ms = 350, result_ms = 2000, result_min_ms = 400,
                              reply_timeout_ms = 15000;
    struct Frame {
        uint32_t target = 0, action = 0;
        bool target_active = false, action_active = false, timeout = false;
        uint16_t timeout_conn = DIAG_NO_CONNECTION;
        uint32_t timeout_kind = 0;
        uint32_t wait_ms = UINT32_MAX;
    };

    static uint32_t cooldown_blink_wait_ms(uint32_t now) {
        uint32_t phase = now % 2000;
        uint32_t wait = (phase < 200 ? 200 : 2000) - phase;
        // The absolute blink phase resets when the 32-bit clock wraps.
        uint32_t until_wrap = UINT32_MAX - now;
        return until_wrap < wait ? until_wrap + 1 : wait;
    }

    void note(uint16_t event, uint16_t conn, uint32_t a, uint32_t b, uint32_t now) {
        if (event == DIAG_GAME_EVENT) {
            if (a == PGP_EVENT_GAME_CONNECTED || a == PGP_EVENT_GAME_DISCONNECTED) {
                clear_connection(conn);
            } else if (a == PGP_EVENT_POKEMON_IN_RANGE || a == PGP_EVENT_NEW_POKEMON_IN_RANGE ||
                       a == PGP_EVENT_POKESTOP_IN_RANGE) {
                if (seen_ && static_cast<int32_t>(now - seen_at_) < 0)
                    return;
                uint32_t color = a == PGP_EVENT_POKESTOP_IN_RANGE ? blue : green;
                // Repeated equal prompts must not restart the animation before it can flash.
                if (!seen_ || now - seen_at_ >= seen_ms || color != seen_color_ || conn != seen_conn_) {
                    seen_at_ = now;
                    seen_color_ = color;
                    seen_conn_ = conn;
                }
                seen_ = true;
                if (result_ && conn == result_conn_ && static_cast<int32_t>(now - result_at_) >= 0)
                    result_duration_ = result_min_ms;
            } else if (a == PGP_EVENT_CAUGHT) {
                outcome(green, conn, now);
            } else if (a == PGP_EVENT_ITEMS_RECEIVED) {
                outcome(blue, conn, now);
            } else if (a == PGP_EVENT_FLED) {
                outcome(red, conn, now);
            } else if (a == PGP_EVENT_BAG_FULL || a == PGP_EVENT_BOX_FULL || a == PGP_EVENT_BALLS_EMPTY) {
                outcome(amber, conn, now);
            }
        } else if (event == DIAG_RESPONSE_SENT) {
            if (waiting_ && static_cast<int32_t>(now - sent_at_) < 0)
                return;
            if (b == 0) {
                waiting_ = true;
                waiting_conn_ = conn;
                waiting_kind_ = a;
                sent_at_ = now;
                pending_ = result_ = false;
            } else {
                outcome(amber, conn, now);
            }
        } else if (event == DIAG_RESPONSE_SKIPPED || event == DIAG_COOLDOWN_START) {
            outcome(amber, conn, now);
        } else if (event == DIAG_RESPONSE_CANCELED && !waiting_) {
            outcome(amber, conn, now);
        }
    }

    Frame sample(uint32_t now) {
        Frame frame;
        if (seen_ && now - seen_at_ < seen_ms) {
            uint32_t phase = now - seen_at_;
            frame.target_active = true;
            frame.target = phase < 250 || (phase >= 400 && phase < 650) ? seen_color_ : 0;
        } else {
            seen_ = false;
        }
        if (waiting_ && pending_ && now - sent_at_ >= press_min_ms) {
            start_result(pending_color_, waiting_conn_, now);
        } else if (waiting_ && now - sent_at_ >= reply_timeout_ms) {
            frame.timeout = true;
            frame.timeout_conn = waiting_conn_;
            frame.timeout_kind = waiting_kind_;
            start_result(amber, waiting_conn_, now);
        }
        if (waiting_) {
            frame.action_active = true;
            frame.action = white;
        } else if (result_ && now - result_at_ < result_duration_) {
            frame.action_active = true;
            frame.action = result_color_;
        } else {
            result_ = false;
        }
        frame.wait_ms = next_change_ms(now);
        return frame;
    }

  private:
    bool seen_ = false, waiting_ = false, pending_ = false, result_ = false;
    uint16_t seen_conn_ = DIAG_NO_CONNECTION, waiting_conn_ = DIAG_NO_CONNECTION,
             result_conn_ = DIAG_NO_CONNECTION;
    uint32_t seen_at_ = 0, sent_at_ = 0, result_at_ = 0;
    uint32_t seen_color_ = 0, pending_color_ = 0, result_color_ = 0, waiting_kind_ = 0;
    uint32_t result_duration_ = result_ms;

    uint32_t next_change_ms(uint32_t now) const {
        uint32_t wait = UINT32_MAX;
        auto until = [&wait](uint32_t age, uint32_t deadline) {
            uint32_t left = age >= deadline ? 0 : deadline - age;
            if (left < wait)
                wait = left;
        };
        if (seen_) {
            const uint32_t age = now - seen_at_;
            const uint32_t boundary = age < 250 ? 250 : age < 400 ? 400 : age < 650 ? 650 : seen_ms;
            until(age, boundary);
        }
        if (waiting_)
            until(now - sent_at_, pending_ ? press_min_ms : reply_timeout_ms);
        if (result_)
            until(now - result_at_, result_duration_);
        return wait;
    }

    void clear_connection(uint16_t conn) {
        if (seen_conn_ == conn)
            seen_ = false;
        if (waiting_conn_ == conn)
            waiting_ = pending_ = false;
        if (result_conn_ == conn)
            result_ = false;
    }
    void start_result(uint32_t color, uint16_t conn, uint32_t now) {
        waiting_ = pending_ = false;
        result_ = true;
        result_color_ = color;
        result_conn_ = conn;
        result_at_ = now;
        result_duration_ = result_ms;
    }
    void outcome(uint32_t color, uint16_t conn, uint32_t now) {
        // The action LED follows the latest sent response during overlapping phone activity.
        if (waiting_ && waiting_conn_ != conn)
            return;
        if (waiting_ && static_cast<int32_t>(now - sent_at_) < 0)
            return;
        if (waiting_ && now - sent_at_ < press_min_ms) {
            pending_ = true;
            pending_color_ = color;
        } else {
            start_result(color, conn, now);
        }
    }
};
