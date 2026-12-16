// ConfigManager (main/ConfigManager.cpp): the device configuration store behind the web UI.
// Untrusted data reaches it three ways, all exercised here:
//   - the JSON body of POST /config (WebServerManager::handleSaveConfig -> updateFromJson<T>),
//   - an uploaded certificate or key (POST /certificates -> saveCertificate),
//   - the msgpack blobs it loads back from NVS at boot (begin -> loadConfigFromNvs -> deserialize).
// Byte 0 picks the path, the rest is the payload. NVS is an in-memory map, cleared per input, and
// every input gets a fresh ConfigManager, so each result depends only on that input.
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include "ConfigManager.hpp"
#include "nvs.h"

using namespace espConfig;

namespace {
template <typename T>
void json_round_trip(const std::string &payload, bool update) {
  {
    ConfigManager cm;
    if (!cm.begin()) return;
    if (update) {
      cm.updateFromJson<T>(payload);  // what POST /config?type=... runs
    } else if (cm.deserializeFromJson<T>(payload)) {
      cm.saveConfig<T>();
    }
    (void)cm.serializeToJson<T>();
  }
  // Boot again from what was persisted: msgpack serialize -> NVS -> deserialize.
  ConfigManager again;
  if (again.begin()) (void)again.serializeToJson<T>();
}

const char *const kNvsKeys[] = {"MQTTDATA", "MQTTSSLDATA", "MISCDATA", "HTTPSDATA", "AUTOMATIONDATA"};
}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
  if (size < 1) return -1;
  nvs_shim_reset();
  const uint8_t mode = data[0] % 11;
  const std::string payload(reinterpret_cast<const char *>(data + 1), size - 1);
  switch (mode) {
    case 0: json_round_trip<misc_config_t>(payload, true); break;
    case 1: json_round_trip<mqttConfig_t>(payload, true); break;
    case 2: json_round_trip<actions_config_t>(payload, true); break;
    case 3: json_round_trip<automation_config_t>(payload, true); break;
    case 4: json_round_trip<misc_config_t>(payload, false); break;
    case 5: json_round_trip<mqttConfig_t>(payload, false); break;
    case 6: json_round_trip<actions_config_t>(payload, false); break;
    case 7: json_round_trip<automation_config_t>(payload, false); break;
    case 8: {
      // A stored blob: payload[0] picks the NVS key, the rest is its msgpack content. MQTTDATA
      // with useSSL also makes begin() load MQTTSSLDATA, so seed that key with the same bytes.
      if (payload.empty()) return -1;
      const char *key = kNvsKeys[uint8_t(payload[0]) % 5];
      const std::string blob = payload.substr(1);
      nvs_set_blob(1, key, blob.data(), blob.size());
      if (key == kNvsKeys[0]) nvs_set_blob(1, "MQTTSSLDATA", blob.data(), blob.size());
      ConfigManager cm;
      if (!cm.begin()) break;
      (void)cm.serializeToJson<mqttConfig_t>();
      (void)cm.serializeToJson<misc_config_t>();
      (void)cm.serializeToJson<actions_config_t>();
      (void)cm.serializeToJson<automation_config_t>();
      (void)cm.getCertificatesStatus();
      break;
    }
    case 9:
    case 10: {
      // A certificate/key upload: payload[0] picks the slot, the rest is PEM or DER.
      if (payload.empty()) return -1;
      const auto type = static_cast<CertType>(uint8_t(payload[0]) % int(CertType::MAX));
      ConfigManager cm;
      if (!cm.begin()) break;
      if (cm.saveCertificate(type, payload.substr(1))) (void)cm.getCertificatesStatus();
      break;
    }
  }
  return 0;
}
