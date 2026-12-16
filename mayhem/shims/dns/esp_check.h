#pragma once
#define ESP_RETURN_ON_FALSE(a, err_code, log_tag, ...) do { if (!(a)) return err_code; } while (0)
