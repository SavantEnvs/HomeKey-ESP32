// Host stand-in for ESP-IDF's hal/spi_types.h (SPI host ids used for config defaults).
#pragma once
typedef enum { SPI1_HOST = 0, SPI2_HOST = 1, SPI3_HOST = 2 } spi_host_device_t;
#define SOC_SPI_PERIPH_NUM 3
