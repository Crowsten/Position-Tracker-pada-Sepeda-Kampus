#ifndef SCHEDULER_H
#define SCHEDULER_H

#include "gps.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    /* Adapters owned jointly; call sequence is B -> C -> B logger. */
    void (*filter_update)(const gps_raw_t *raw);
    void (*geofence_update)(const gps_raw_t *raw);
    void (*logger_write)(const gps_raw_t *raw);
    void (*service)(uint32_t current_time_ms); /* Non-blocking menu, etc. */
} scheduler_hooks_t;

void scheduler_init(const scheduler_hooks_t *hooks);
void scheduler_feed_byte(uint8_t received_byte);
void scheduler_notify_uart_overflow(void);
void scheduler_tick(uint32_t current_time_ms);

#ifdef __cplusplus
}
#endif
#endif
