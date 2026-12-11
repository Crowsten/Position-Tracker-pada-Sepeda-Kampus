#include "scheduler.h"
#include <string.h>

static scheduler_hooks_t pipeline;

void scheduler_init(const scheduler_hooks_t *hooks) {
    gps_init();
    memset(&pipeline, 0, sizeof(pipeline));
    if (hooks) pipeline = *hooks;
}

void scheduler_feed_byte(uint8_t received_byte) {
    gps_feed_byte(received_byte);
}

void scheduler_notify_uart_overflow(void) {
    gps_notify_uart_overflow();
}

void scheduler_tick(uint32_t current_time_ms) {
    gps_raw_t raw;
    /* Consume every available event, without processing a sample twice. */
    for (;;) {
        gps_process(current_time_ms);
        gps_get_data(&raw);
        if (!raw.new_data && !raw.status_changed) break;
        if (pipeline.filter_update) pipeline.filter_update(&raw);
        if (pipeline.geofence_update) pipeline.geofence_update(&raw);
        if (pipeline.logger_write) pipeline.logger_write(&raw);
    }
    if (pipeline.service) pipeline.service(current_time_ms);
}
