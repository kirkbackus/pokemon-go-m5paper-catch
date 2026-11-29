#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
void paper_led_note(uint16_t event, uint16_t conn, uint32_t a, uint32_t b, uint32_t now);
void paper_led_set_status(bool enabled, bool credentials, uint8_t connections, bool paused, uint8_t waiting);
bool paper_led_start(void);
#ifdef __cplusplus
}
#endif
