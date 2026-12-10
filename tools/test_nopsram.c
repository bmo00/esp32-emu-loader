// Test build only (tools/build_nopsram.sh): the PSRAM chip is "not found", so the same binary runs as
// on a board without PSRAM (CONFIG_SPIRAM_IGNORE_NOTFOUND goes on without it).
#include "esp_err.h"

esp_err_t __wrap_esp_spiram_init(void) { return ESP_ERR_NOT_FOUND; }
