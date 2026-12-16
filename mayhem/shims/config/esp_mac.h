// Host stand-in for ESP-IDF's esp_mac.h: a fixed MAC, so config defaults are deterministic.
#pragma once
#include <stdint.h>
#include <string.h>
#include "esp_err.h"
typedef enum { ESP_MAC_WIFI_STA, ESP_MAC_WIFI_SOFTAP, ESP_MAC_BT, ESP_MAC_ETH } esp_mac_type_t;
static inline esp_err_t esp_read_mac(uint8_t *mac, esp_mac_type_t) {
  static const uint8_t k[6] = {0x24, 0x0a, 0xc4, 0x12, 0x34, 0x56};
  memcpy(mac, k, 6);
  return ESP_OK;
}
