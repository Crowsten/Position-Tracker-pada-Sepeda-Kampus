
#ifndef GPS_H
#define GPS_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint32_t bytes_received;
    uint32_t gga_accepted;
    uint32_t rmc_accepted;
    uint32_t unsupported_sentences;
    uint32_t checksum_errors;
    uint32_t malformed_sentences;
    uint32_t ring_overflows;
    uint32_t line_overflows;
    uint32_t duplicate_positions;
    uint32_t valid_positions;
    uint32_t no_fix_sentences;
    uint32_t timeouts;
    uint32_t dropped_pending_positions;
    uint32_t uart_overflows;
} gps_stats_t;

void gps_init(void);

void gps_feed_byte(uint8_t received_byte);

void gps_notify_uart_overflow(void);

void gps_process(uint32_t current_time_ms);

void gps_get_data(gps_raw_t *output);

void gps_get_stats(gps_stats_t *output);

#ifdef __cplusplus
}
#endif

#endif
