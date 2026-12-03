#include "paper_display.h"
#include "protocol_bridge.h"
#include "refresh_policy.h"
#include "paper_ui.h"
#include "paper_diag.h"
#include "paper_leds.h"
#include "paper_audio.h"
#include "audio_feedback.h"
#include <M5Unified.h>
#include "esp_log.h"
#include "esp_timer.h"
#include <cstdio>
#include <cstring>

namespace {
bool lifetime = false;
int battery = -1;
bool charging = false;

uint32_t now_ms() { return static_cast<uint32_t>(esp_timer_get_time() / 1000); }
class DisplayCanvas : public paper_ui::Canvas {
  public:
    void fill_rect(int x, int y, int w, int h, uint32_t color) override {
        M5.Display.fillRect(x, y, w, h, color);
    }
};
void render(const paper_snapshot_t &s, const paper_ui::Options &options) {
    DisplayCanvas canvas;
    paper_ui::render(canvas, s, options);
    M5.Display.display(); // Starts an asynchronous refresh; never waitDisplay().
}
bool status_changed(const paper_snapshot_t &a, const paper_snapshot_t &b) {
    return a.credentials != b.credentials || a.connections != b.connections || a.paused != b.paused ||
           a.pairing != b.pairing || a.warning != b.warning || a.catch_mode != b.catch_mode ||
           a.spin_mode != b.spin_mode || a.catch_waiting != b.catch_waiting || strcmp(a.notice, b.notice);
}
void display_task(void *) {
    RefreshPolicy refresh;
    ESP_LOGI("paper", "Trainer card UI ready (400x600, six colors)");
    ESP_LOGI("paper", "Catch backoff enabled: 30/60/120/300 s; WAIT follows display refresh");
    ESP_LOGI("paper", "Display refresh: routine %lu s, status/button minimum %lu s",
             static_cast<unsigned long>(RefreshPolicy::periodic_ms / 1000),
             static_cast<unsigned long>(RefreshPolicy::minimum_ms / 1000));
    paper_snapshot_t state = {}, previous = {}, drawn_state = {};
    paper_ui::Options drawn_options;
    uint32_t sample_at = 0, battery_at = 0;
    AudioMuteHold audio_hold;
    for (;;) {
        const uint32_t now = now_ms();
        bool check_content = !refresh.drawn;
        M5.update();
        bool action = false;
        if (M5.BtnA.wasClicked()) {
            paper_diag_record(DIAG_BUTTON, DIAG_NO_CONNECTION, 'A', 0);
            paper_protocol_action(PAPER_TOGGLE_CATCH);
            action = true;
        }
        if (M5.BtnA.wasHold())
            paper_diag_record(DIAG_BUTTON, DIAG_NO_CONNECTION, 'A', 500);
        if (audio_hold.update(M5.BtnA.isPressed(), M5.BtnA.pressedFor(AudioMuteHold::threshold_ms))) {
            paper_diag_record(DIAG_BUTTON, DIAG_NO_CONNECTION, 'A', AudioMuteHold::threshold_ms);
            if (!paper_audio_toggle())
                ESP_LOGE("paper", "Could not queue sound toggle");
        }
        if (M5.BtnB.wasClicked()) {
            paper_diag_record(DIAG_BUTTON, DIAG_NO_CONNECTION, 'B', 0);
            paper_protocol_action(PAPER_TOGGLE_SPIN);
            action = true;
        }
        if (M5.BtnB.wasHold()) {
            paper_diag_record(DIAG_BUTTON, DIAG_NO_CONNECTION, 'B', 3000);
            paper_protocol_action(PAPER_ARM_OTA);
            action = true;
        }
        if (M5.BtnC.wasClicked()) {
            paper_diag_record(DIAG_BUTTON, DIAG_NO_CONNECTION, 'C', 0);
            lifetime = !lifetime;
            action = true;
        }
        if (M5.BtnC.wasHold()) {
            paper_diag_record(DIAG_BUTTON, DIAG_NO_CONNECTION, 'C', 2000);
            paper_protocol_action(PAPER_TOGGLE_RADIO);
            action = true;
        }
        if (action) {
            refresh.request_soon();
        }
        if (!refresh.drawn || action || now - sample_at >= 1000) {
            paper_protocol_snapshot(&state);
            if (status_changed(state, previous))
                refresh.request_soon();
            previous = state;
            sample_at = now;
            check_content = true;
        }
        if (!refresh.drawn || now - battery_at >= 30000) {
            int p = M5.Power.getBatteryLevel();
            battery = p;
            const bool next_charging = M5.Power.isCharging();
            charging = next_charging;
            paper_battery_update(battery, M5.Power.getBatteryVoltage());
            battery_at = now;
            check_content = true;
        }
        paper_led_set_status(paper_status_led_enabled(), state.credentials, state.connections, state.paused,
                             state.catch_waiting);
        const paper_ui::Options options = {lifetime, battery, charging, false};
        if (check_content)
            refresh.update_dirty(!paper_ui::same_content(state, options, drawn_state, drawn_options));
        if (refresh.due(now, M5.Display.displayBusy())) {
            paper_diag_record(DIAG_DISPLAY, DIAG_NO_CONNECTION,
                              state.catch_mode | (state.spin_mode << 8) | (lifetime << 16),
                              state.connections | (state.catch_waiting << 8) | (state.warning << 16) |
                                  (state.paused << 24));
            render(state, options);
            drawn_state = state;
            drawn_options = options;
            refresh.committed(now_ms());
        }
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
} // namespace
esp_err_t paper_display_init() {
    auto cfg = M5.config();
    cfg.fallback_board = m5::board_t::board_M5PaperColor;
    cfg.clear_display = false;
    cfg.internal_mic = false;
    cfg.internal_spk = true;
    cfg.internal_imu = false;
    cfg.internal_rtc = false;
    cfg.output_power = false;
    cfg.external_display_value = 0;
    M5.begin(cfg);
    if (M5.getBoard() != m5::board_t::board_M5PaperColor)
        return ESP_ERR_NOT_SUPPORTED;
    // M5.begin enables the card supply. This firmware keeps all records in NVS.
    if (M5.Power.M5pm1.setGPIOOutput(m5::M5PM1_Class::gpio3, false))
        ESP_LOGI("paper", "Unused microSD power disabled");
    else
        ESP_LOGW("paper", "Could not disable unused microSD power");
    M5.Display.setRotation(0);
    M5.Display.setAutoDisplay(false);
    M5.Display.setEpdMode(epd_mode_t::epd_fastest);
    if (M5.Display.width() != 400 || M5.Display.height() != 600)
        return ESP_ERR_INVALID_SIZE;
    M5.BtnC.setHoldThresh(2000);
    M5.BtnB.setHoldThresh(3000);
    M5.Led.begin();
    // The color values already limit intensity. Extra nonlinear dimming rounds them to zero.
    M5.Led.setBrightness(255);
    M5.Led.setAutoDisplay(false);
    return ESP_OK;
}
void paper_display_start() {
    if (!paper_audio_start())
        ESP_LOGE("paper", "Audio task failed; check USB logs");
    if (!paper_led_start())
        ESP_LOGE("paper", "LED task failed; check USB logs");
    if (xTaskCreatePinnedToCore(display_task, "paper_ui", 8192, nullptr, 1, nullptr, 1) != pdPASS)
        paper_display_error("UI task failed. Restart device.");
}
void paper_display_error(const char *message) {
    ESP_LOGE("paper", "%s", message);
    DisplayCanvas canvas;
    paper_ui::render(canvas, {}, {false, battery, charging, true});
    M5.Display.display();
}
