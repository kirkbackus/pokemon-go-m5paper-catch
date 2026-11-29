#pragma once
#include <stdbool.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
bool paper_audio_start(void);
void paper_audio_note(uint16_t event, uint16_t conn, uint32_t a, uint32_t b, uint32_t now);
bool paper_audio_toggle(void);
bool paper_audio_command(const char *operation, const char *request);
#ifdef __cplusplus
}
#endif
