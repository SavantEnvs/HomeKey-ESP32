#pragma once
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>
// lwIP's address formatters; only used for log text in dns_server_task.
#define inet_ntoa_r(addr, buf, buflen) ((void)(buf))
#define inet6_ntoa_r(addr, buf, buflen) ((void)(buf))
