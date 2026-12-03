#include "paper_display.h"
#include "protocol_bridge.h"
#include "esp_log.h"
#include "esp_pm.h"
#include "sdkconfig.h"

namespace {
void configure_power() {
    // Keep APB at 80 MHz: M5GFX uses direct peripheral access without PM locks.
    // FreeRTOS restores the configured working speed whenever either core has work.
    esp_pm_config_t config = {};
    config.max_freq_mhz = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
    config.min_freq_mhz = 80;
    config.light_sleep_enable = false;
    esp_err_t result = esp_pm_configure(&config);
    if (result == ESP_OK)
        ESP_LOGI("paper", "CPU power management: idle 80 MHz, active %d MHz, APB 80 MHz",
                 config.max_freq_mhz);
    else
        ESP_LOGW("paper", "CPU power management unavailable: %s", esp_err_to_name(result));
}
} // namespace

extern "C" void app_main() {
    esp_err_t result = paper_display_init();
    if (result != ESP_OK) {
        ESP_LOGE("paper", "PaperColor initialization failed: %s", esp_err_to_name(result));
        return;
    }
    configure_power();
    result = paper_protocol_start(PAPER_GO_PLUS);
    if (result != ESP_OK) {
        ESP_LOGE("paper", "Protocol initialization failed: %s", esp_err_to_name(result));
        paper_display_error("Restart, then check USB logs.");
        return;
    }
    paper_display_start();
}
