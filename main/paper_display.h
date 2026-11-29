#pragma once
#include "esp_err.h"
esp_err_t paper_display_init();
void paper_display_start();
void paper_display_error(const char *message);
