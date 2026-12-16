// esp_netif: only the types and the two lookups dns_server.c uses. Every interface reports the
// SoftAP default address 192.168.4.1, as the firmware's "WIFI_AP_DEF" netif does.
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#define IPADDR_ANY ((uint32_t)0x00000000UL)
typedef struct { uint32_t addr; } esp_ip4_addr_t;
typedef struct { esp_ip4_addr_t ip, netmask, gw; } esp_netif_ip_info_t;
typedef struct esp_netif_obj esp_netif_t;
typedef int esp_err_t;
static inline esp_netif_t *esp_netif_get_handle_from_ifkey(const char *if_key) {
    (void)if_key;
    return (esp_netif_t *)0;
}
static inline esp_err_t esp_netif_get_ip_info(esp_netif_t *netif, esp_netif_ip_info_t *ip_info) {
    (void)netif;
    memset(ip_info, 0, sizeof *ip_info);
    ip_info->ip.addr = 0x0104A8C0u;  /* 192.168.4.1, network byte order on little-endian */
    return 0;
}
