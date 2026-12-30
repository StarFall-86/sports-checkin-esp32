#pragma once
#include "esp_err.h"
#include <stdbool.h>
esp_err_t beacon_init(void);
esp_err_t beacon_set_enabled(bool enabled);
void beacon_shutdown(void);
