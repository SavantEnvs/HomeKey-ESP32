// Host stand-ins for the ESP-IDF/lwIP/FreeRTOS headers components/dns_server/dns_server.c includes,
// so the captive-portal DNS parser compiles on the host for fuzz_dns_server. Logging is dropped.
#pragma once
#define ESP_LOGE(tag, ...) ((void)(tag))
#define ESP_LOGW(tag, ...) ((void)(tag))
#define ESP_LOGI(tag, ...) ((void)(tag))
#define ESP_LOGD(tag, ...) ((void)(tag))
#define ESP_LOGV(tag, ...) ((void)(tag))
