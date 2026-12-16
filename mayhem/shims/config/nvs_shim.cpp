// In-memory implementation of the nvs.h stand-in (one namespace, as ConfigManager uses).
#include "nvs.h"
#include <cstring>
#include <map>
#include <string>
#include <vector>

namespace {
struct Entry { char type; std::vector<uint8_t> bytes; };
std::map<std::string, Entry> &store() { static std::map<std::string, Entry> s; return s; }
// ESP-IDF limits: keys are at most 15 characters, a blob spans at most ~508000 bytes.
bool bad_key(const char *key) { return !key || strlen(key) > 15; }
esp_err_t get(const char *key, char type, void *out, size_t want) {
  if (bad_key(key)) return ESP_ERR_INVALID_ARG;
  auto it = store().find(key);
  if (it == store().end() || it->second.type != type) return ESP_ERR_NVS_NOT_FOUND;
  if (it->second.bytes.size() != want) return ESP_ERR_NVS_INVALID_LENGTH;
  memcpy(out, it->second.bytes.data(), want);
  return ESP_OK;
}
esp_err_t set(const char *key, char type, const void *v, size_t len) {
  if (bad_key(key)) return ESP_ERR_INVALID_ARG;
  const uint8_t *p = static_cast<const uint8_t *>(v);
  store()[key] = Entry{type, std::vector<uint8_t>(p, p + len)};
  return ESP_OK;
}
}  // namespace

extern "C++" {
esp_err_t nvs_open(const char *, nvs_open_mode_t, nvs_handle_t *out) { *out = 1; return ESP_OK; }
void nvs_close(nvs_handle_t) {}
esp_err_t nvs_get_stats(const char *, nvs_stats_t *s) {
  if (!s) return ESP_ERR_INVALID_ARG;
  *s = nvs_stats_t{store().size(), 1000, 1000, 1000 + store().size(), 1};
  return ESP_OK;
}
esp_err_t nvs_get_blob(nvs_handle_t, const char *key, void *out, size_t *len) {
  if (bad_key(key) || !len) return ESP_ERR_INVALID_ARG;
  auto it = store().find(key);
  if (it == store().end() || it->second.type != 'b') return ESP_ERR_NVS_NOT_FOUND;
  size_t have = it->second.bytes.size();
  if (!out) { *len = have; return ESP_OK; }
  if (*len < have) { *len = have; return ESP_ERR_NVS_INVALID_LENGTH; }
  memcpy(out, it->second.bytes.data(), have);
  *len = have;
  return ESP_OK;
}
esp_err_t nvs_set_blob(nvs_handle_t, const char *key, const void *v, size_t len) { return set(key, 'b', v, len); }
esp_err_t nvs_get_str(nvs_handle_t h, const char *key, char *out, size_t *len) {
  if (bad_key(key) || !len) return ESP_ERR_INVALID_ARG;
  auto it = store().find(key);
  if (it == store().end() || it->second.type != 's') return ESP_ERR_NVS_NOT_FOUND;
  size_t have = it->second.bytes.size();
  if (!out) { *len = have; return ESP_OK; }
  if (*len < have) return ESP_ERR_NVS_INVALID_LENGTH;
  memcpy(out, it->second.bytes.data(), have);
  *len = have;
  (void)h;
  return ESP_OK;
}
esp_err_t nvs_set_str(nvs_handle_t, const char *key, const char *v) { return set(key, 's', v, strlen(v) + 1); }
esp_err_t nvs_erase_key(nvs_handle_t, const char *key) {
  if (bad_key(key)) return ESP_ERR_INVALID_ARG;
  return store().erase(key) ? ESP_OK : ESP_ERR_NVS_NOT_FOUND;
}
esp_err_t nvs_commit(nvs_handle_t) { return ESP_OK; }
esp_err_t nvs_get_u8(nvs_handle_t, const char *key, uint8_t *out) { return get(key, '1', out, 1); }
esp_err_t nvs_set_u8(nvs_handle_t, const char *key, uint8_t v) { return set(key, '1', &v, 1); }
esp_err_t nvs_get_u16(nvs_handle_t, const char *key, uint16_t *out) { return get(key, '2', out, 2); }
esp_err_t nvs_set_u16(nvs_handle_t, const char *key, uint16_t v) { return set(key, '2', &v, 2); }
void nvs_shim_reset(void) { store().clear(); }
}
