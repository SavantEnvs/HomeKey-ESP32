// Captive-portal DNS server (components/dns_server/dns_server.c): parse_dns_request(), the parser
// dns_server_task runs on every UDP datagram to port 53 while the setup SoftAP is up. The function
// is static, so the source file is compiled into this harness (host shims in mayhem/shims/dns).
// The handle carries the firmware's one rule, DNS_SERVER_CONFIG_SINGLE("*", "WIFI_AP_DEF")
// (main/main.cpp), and the buffers are the task's: rx_buffer[128] filled by
// recvfrom(..., sizeof(rx_buffer) - 1, ...) and NUL-terminated, reply[DNS_MAX_LEN].
#include "dns_server.c"

static dns_server_handle_t g_handle;

int LLVMFuzzerInitialize(int *argc, char ***argv) {
    (void)argc; (void)argv;
    g_handle = calloc(1, sizeof(struct dns_server_handle) + sizeof(dns_entry_pair_t));
    g_handle->started = true;
    g_handle->num_of_entries = 1;
    g_handle->entry[0].name = "*";
    g_handle->entry[0].if_key = "WIFI_AP_DEF";
    return 0;
}

int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size) {
    char rx_buffer[128];
    char reply[DNS_MAX_LEN];
    // recvfrom() in dns_server_task never delivers more than sizeof(rx_buffer) - 1 bytes.
    if (size > sizeof(rx_buffer) - 1) return -1;
    memcpy(rx_buffer, data, size);
    rx_buffer[size] = 0;
    parse_dns_request(rx_buffer, size, reply, sizeof(reply), g_handle);
    return 0;
}
