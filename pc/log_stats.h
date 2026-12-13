#ifndef LOG_STATS_H
#define LOG_STATS_H

#include <stddef.h>
#include <stdint.h>

#include "log_row.h"

typedef struct {
    int32_t *latitude_e6;
    int32_t *longitude_e6;
    size_t count;
    size_t capacity;
} point_list_t;

typedef struct {
    size_t total_rows;
    size_t no_fix_rows;
    size_t timeout_rows;
    size_t rejected_rows;
    size_t filter_invalid_rows;
    size_t warning_rows;
    size_t emergency_rows;
    point_list_t raw_points;
    point_list_t filtered_points;
} log_stats_t;

typedef struct {
    size_t count;
    double mean_latitude_e6;
    double mean_longitude_e6;
    double standard_deviation_east_m;
    double standard_deviation_north_m;
    double rms_radius_m;  // akar rata-rata kuadrat jarak ke titik rata-rata
    double median_radius_m;
    double percentile95_radius_m;
    double max_radius_m;
} scatter_result_t;

void log_stats_init(log_stats_t *stats);
void log_stats_add_row(log_stats_t *stats, const log_row_t *row, int *is_ok);
void log_stats_compute_scatter(const point_list_t *points, scatter_result_t *result, int *is_ok);
void log_stats_print(const log_stats_t *stats);
void log_stats_free(log_stats_t *stats);

#endif
