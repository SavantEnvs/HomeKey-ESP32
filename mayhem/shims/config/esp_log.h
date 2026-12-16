// Host stand-in for ESP-IDF's esp_log.h: log calls are dropped, but their arguments are still
// evaluated so the code under test runs as on the device.
#pragma once
#include "esp_log_level.h"
#ifdef __cplusplus
extern "C" {
#endif
static inline void esp_shim_log(const char *, ...) {}
static inline esp_log_level_t esp_log_get_default_level(void) { return ESP_LOG_INFO; }
#ifdef __cplusplus
}
#endif
#define ESP_SHIM_LOG(tag, fmt, ...) do { (void)(tag); esp_shim_log(fmt, ##__VA_ARGS__); } while (0)
#define ESP_LOGE(tag, fmt, ...) ESP_SHIM_LOG(tag, fmt, ##__VA_ARGS__)
#define ESP_LOGW(tag, fmt, ...) ESP_SHIM_LOG(tag, fmt, ##__VA_ARGS__)
#define ESP_LOGI(tag, fmt, ...) ESP_SHIM_LOG(tag, fmt, ##__VA_ARGS__)
#define ESP_LOGD(tag, fmt, ...) ESP_SHIM_LOG(tag, fmt, ##__VA_ARGS__)
#define ESP_LOGV(tag, fmt, ...) ESP_SHIM_LOG(tag, fmt, ##__VA_ARGS__)
