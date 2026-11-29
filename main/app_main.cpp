#include "paper_display.h"
#include "protocol_bridge.h"
#include "esp_log.h"

extern "C" void app_main() {
    esp_err_t result = paper_display_init();
    if (result != ESP_OK) {
        ESP_LOGE("paper", "PaperColor initialization failed: %s", esp_err_to_name(result));
        return;
    }
    result = paper_protocol_start(PAPER_GO_PLUS);
    if (result != ESP_OK) {
        ESP_LOGE("paper", "Protocol initialization failed: %s", esp_err_to_name(result));
        paper_display_error("Restart, then check USB logs.");
        return;
    }
    paper_display_start();
}
