// Host stand-in for ESP-IDF's esp_log_buffer.h: hex dumps are logging only, so they are dropped.
#pragma once
#include "esp_log_level.h"
#define ESP_LOG_BUFFER_HEX_LEVEL(tag, buffer, buff_len, level) \
    do { (void)(tag); (void)(buffer); (void)(buff_len); (void)(level); } while (0)
