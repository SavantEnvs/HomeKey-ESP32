#pragma once
// No tasks on the host: the fuzz harness calls the request parser directly.
typedef void *TaskHandle_t;
#define xTaskCreate(fn, name, stack, arg, prio, handle) ((void)(fn), (void)(arg), *(handle) = 0)
#define xTaskCreatePinnedToCore(fn, name, stack, arg, prio, handle, core) ((void)(fn), (void)(arg), *(handle) = 0)
#define vTaskDelete(handle) ((void)(handle))
