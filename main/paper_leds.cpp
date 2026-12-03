#include "paper_leds.h"
#include "led_feedback.h"
#include "task_wait.h"
#include <M5Unified.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace {
LedFeedback feedback;
portMUX_TYPE feedback_lock = portMUX_INITIALIZER_UNLOCKED;
struct Status {
    bool enabled = false, credentials = false, paused = false;
    uint8_t connections = 0, waiting = 0;
} status;
bool button_active = false;
uint32_t button_at = 0;
TaskHandle_t led_task_handle = nullptr;

void wake_led() {
    TaskHandle_t task = __atomic_load_n(&led_task_handle, __ATOMIC_ACQUIRE);
    if (task)
        xTaskNotifyGive(task);
}

void led_task(void *) {
    __atomic_store_n(&led_task_handle, xTaskGetCurrentTaskHandle(), __ATOMIC_RELEASE);
    ESP_LOGI("paper", "Debug LEDs ready: status/target 0, action/result 1");
    paper_diag_record(DIAG_LED_READY, DIAG_NO_CONNECTION, static_cast<uint32_t>(M5.Led.getCount()), 0);
    uint32_t previous[2] = {UINT32_MAX, UINT32_MAX};
    for (;;) {
        portENTER_CRITICAL(&feedback_lock);
        uint32_t now = static_cast<uint32_t>(esp_timer_get_time() / 1000);
        const auto frame = feedback.sample(now);
        const auto state = status;
        bool button = button_active && now - button_at < 350;
        button_active = button;
        uint32_t wait_ms = frame.wait_ms;
        if (button && 350 - (now - button_at) < wait_ms)
            wait_ms = 350 - (now - button_at);
        portEXIT_CRITICAL(&feedback_lock);
        if (frame.timeout)
            paper_diag_record(DIAG_RESPONSE_TIMEOUT, frame.timeout_conn, frame.timeout_kind,
                              LedFeedback::reply_timeout_ms);
        uint32_t color[2] = {};
        if (state.enabled) {
            if (button)
                color[0] = LedFeedback::white;
            else if (frame.target_active)
                color[0] = frame.target;
            else if (!state.credentials)
                color[0] = LedFeedback::amber;
            else if (state.connections)
                color[0] = 0x001900;
            else if (!state.paused)
                color[0] = 0x00001e;
            color[1] = frame.action;
            if (!frame.action_active && state.waiting) {
                uint32_t phase = now % 2000;
                if (phase < 200)
                    color[1] = LedFeedback::amber;
                uint32_t blink_ms = LedFeedback::cooldown_blink_wait_ms(now);
                if (blink_ms < wait_ms)
                    wait_ms = blink_ms;
            }
        }
        if (color[0] != previous[0] || color[1] != previous[1]) {
            for (size_t i = 0; i < 2; ++i) {
                M5.Led.setColor(i, static_cast<uint8_t>(color[i] >> 16), static_cast<uint8_t>(color[i] >> 8),
                                static_cast<uint8_t>(color[i]));
                previous[i] = color[i];
            }
            M5.Led.display();
        }
        if (wait_ms != UINT32_MAX) {
            uint32_t elapsed = static_cast<uint32_t>(esp_timer_get_time() / 1000) - now;
            wait_ms = elapsed >= wait_ms ? 0 : wait_ms - elapsed;
        }
        // Notifications remain pending if a callback arrives before this wait.
        ulTaskNotifyTake(pdTRUE, paper_task_wait_ticks(wait_ms));
    }
}
} // namespace

void paper_led_note(uint16_t event, uint16_t conn, uint32_t a, uint32_t b, uint32_t now) {
    if (event != DIAG_GAME_EVENT && event != DIAG_RESPONSE_SENT && event != DIAG_RESPONSE_SKIPPED &&
        event != DIAG_COOLDOWN_START && event != DIAG_RESPONSE_CANCELED && event != DIAG_BUTTON)
        return;
    portENTER_CRITICAL(&feedback_lock);
    feedback.note(event, conn, a, b, now);
    if (event == DIAG_BUTTON && !(a == 'A' && b == 500)) {
        button_active = true;
        button_at = now;
    }
    portEXIT_CRITICAL(&feedback_lock);
    wake_led();
}
void paper_led_set_status(bool enabled, bool credentials, uint8_t connections, bool paused, uint8_t waiting) {
    portENTER_CRITICAL(&feedback_lock);
    bool changed = status.enabled != enabled || status.credentials != credentials ||
                   status.connections != connections || status.paused != paused || status.waiting != waiting;
    status = {enabled, credentials, paused, connections, waiting};
    portEXIT_CRITICAL(&feedback_lock);
    if (changed)
        wake_led();
}
bool paper_led_start(void) {
    return xTaskCreatePinnedToCore(led_task, "paper_led", 4096, nullptr, 2, nullptr, 1) == pdPASS;
}
