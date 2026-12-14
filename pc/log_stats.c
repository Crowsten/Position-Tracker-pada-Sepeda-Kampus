#include "log_stats.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

// 1e-6 derajat lintang = 0.11132 m (111.32 km per derajat).
#define METERS_PER_MICRODEGREE 0.11132
#define PI_VALUE 3.14159265358979323846

static void point_list_init(point_list_t *list)
{
    list->latitude_e6 = 0;
    list->longitude_e6 = 0;
    list->count = 0;
    list->capacity = 0;
}

static void point_list_add(point_list_t *list, int32_t latitude_e6, int32_t longitude_e6, int *is_ok)
{
    size_t new_capacity;
    int32_t *new_latitudes;
    int32_t *new_longitudes;

    *is_ok = 1;
    if (list->count >= list->capacity) {
        new_capacity = (list->capacity == 0) ? 1024U : list->capacity * 2U;
        new_latitudes = (int32_t *)realloc(list->latitude_e6, new_capacity * sizeof(int32_t));
        if (new_latitudes == 0) {
            *is_ok = 0;
            return;
        }
        list->latitude_e6 = new_latitudes;
        new_longitudes = (int32_t *)realloc(list->longitude_e6, new_capacity * sizeof(int32_t));
        if (new_longitudes == 0) {
            *is_ok = 0;
            return;
        }
        list->longitude_e6 = new_longitudes;
        list->capacity = new_capacity;
    }
    list->latitude_e6[list->count] = latitude_e6;
    list->longitude_e6[list->count] = longitude_e6;
    list->count++;
}

static void point_list_free(point_list_t *list)
{
    free(list->latitude_e6);
    free(list->longitude_e6);
    point_list_init(list);
}

// Shell sort, supaya tidak perlu fungsi pembanding qsort (yang harus bertipe int).
static void sort_doubles(double *values, size_t count)
{
    size_t gap;
    size_t outer;
    size_t inner;
    double temporary;

    for (gap = count / 2U; gap > 0U; gap /= 2U) {
        for (outer = gap; outer < count; outer++) {
            temporary = values[outer];
            for (inner = outer; inner >= gap && values[inner - gap] > temporary; inner -= gap) {
                values[inner] = values[inner - gap];
            }
            values[inner] = temporary;
        }
    }
}

void log_stats_init(log_stats_t *stats)
{
    stats->total_rows = 0;
    stats->no_fix_rows = 0;
    stats->timeout_rows = 0;
    stats->rejected_rows = 0;
    stats->filter_invalid_rows = 0;
    stats->warning_rows = 0;
    stats->emergency_rows = 0;
    point_list_init(&stats->raw_points);
    point_list_init(&stats->filtered_points);
}

void log_stats_add_row(log_stats_t *stats, const log_row_t *row, int *is_ok)
{
    *is_ok = 1;
    stats->total_rows++;

    if (row->fix_status == 0) {
        stats->no_fix_rows++;
    }
    if (row->fix_status == 2) {
        stats->timeout_rows++;
    }
    if (row->rejected) {
        stats->rejected_rows++;
    }
    if (!row->filter_valid) {
        stats->filter_invalid_rows++;
    }
    if (row->warning) {
        stats->warning_rows++;
    }
    if (row->emergency) {
        stats->emergency_rows++;
    }

    if (row->has_raw && row->fix_status == 1) {
        point_list_add(&stats->raw_points, row->raw_latitude_e6, row->raw_longitude_e6, is_ok);
        if (!*is_ok) {
            return;
        }
    }
    if (row->has_filtered && row->filter_valid) {
        point_list_add(&stats->filtered_points, row->filtered_latitude_e6,
                       row->filtered_longitude_e6, is_ok);
    }
}

void log_stats_compute_scatter(const point_list_t *points, scatter_result_t *result, int *is_ok)
{
    size_t index;
    double sum_latitude = 0.0;
    double sum_longitude = 0.0;
    double sum_east_squared = 0.0;
    double sum_north_squared = 0.0;
    double sum_radius_squared = 0.0;
    double east_m;
    double north_m;
    double longitude_scale;
    double *radii;
    size_t percentile_index;

    *is_ok = 0;
    result->count = points->count;
    if (points->count < 2U) {
        return;
    }

    for (index = 0; index < points->count; index++) {
        sum_latitude += (double)points->latitude_e6[index];
        sum_longitude += (double)points->longitude_e6[index];
    }
    result->mean_latitude_e6 = sum_latitude / (double)points->count;
    result->mean_longitude_e6 = sum_longitude / (double)points->count;

    // Skala bujur mengikuti lintang rata-rata (1e-6 derajat -> radian).
    longitude_scale = cos(result->mean_latitude_e6 * 1e-6 * PI_VALUE / 180.0);

    radii = (double *)malloc(points->count * sizeof(double));
    if (radii == 0) {
        return;
    }

    for (index = 0; index < points->count; index++) {
        north_m = ((double)points->latitude_e6[index] - result->mean_latitude_e6)
                  * METERS_PER_MICRODEGREE;
        east_m = ((double)points->longitude_e6[index] - result->mean_longitude_e6)
                 * METERS_PER_MICRODEGREE * longitude_scale;
        sum_east_squared += east_m * east_m;
        sum_north_squared += north_m * north_m;
        radii[index] = sqrt((east_m * east_m) + (north_m * north_m));
        sum_radius_squared += radii[index] * radii[index];
    }

    // Simpangan baku sampel (dibagi n - 1).
    result->standard_deviation_east_m = sqrt(sum_east_squared / (double)(points->count - 1U));
    result->standard_deviation_north_m = sqrt(sum_north_squared / (double)(points->count - 1U));
    result->rms_radius_m = sqrt(sum_radius_squared / (double)points->count);

    sort_doubles(radii, points->count);
    result->median_radius_m = radii[points->count / 2U];
    // Persentil ke-95 dengan metode nearest-rank.
    percentile_index = (size_t)ceil(0.95 * (double)points->count);
    if (percentile_index > 0U) {
        percentile_index--;
    }
    if (percentile_index >= points->count) {
        percentile_index = points->count - 1U;
    }
    result->percentile95_radius_m = radii[percentile_index];
    result->max_radius_m = radii[points->count - 1U];

    free(radii);
    *is_ok = 1;
}

static void print_scatter(const char *label, const scatter_result_t *result, int is_ok)
{
    printf("\n[%s] jumlah titik = %lu\n", label, (unsigned long)result->count);
    if (!is_ok) {
        printf("  data tidak cukup (minimal 2 titik)\n");
        return;
    }
    printf("  rata-rata lintang/bujur (e6) : %.1f / %.1f\n",
           result->mean_latitude_e6, result->mean_longitude_e6);
    printf("  simpangan baku timur/utara   : %.3f m / %.3f m\n",
           result->standard_deviation_east_m, result->standard_deviation_north_m);
    printf("  RMS jarak ke rata-rata       : %.3f m\n", result->rms_radius_m);
    printf("  median jarak ke rata-rata    : %.3f m\n", result->median_radius_m);
    printf("  persentil 95 jarak           : %.3f m\n", result->percentile95_radius_m);
    printf("  jarak maksimum               : %.3f m\n", result->max_radius_m);
}

void log_stats_print(const log_stats_t *stats)
{
    scatter_result_t raw_result;
    scatter_result_t filtered_result;
    int raw_ok;
    int filtered_ok;

    printf("===== Ringkasan log =====\n");
    printf("baris valid          : %lu\n", (unsigned long)stats->total_rows);
    printf("baris tanpa fix      : %lu\n", (unsigned long)stats->no_fix_rows);
    printf("baris timeout        : %lu\n", (unsigned long)stats->timeout_rows);
    printf("sampel ditolak filter: %lu\n", (unsigned long)stats->rejected_rows);
    printf("filter belum valid   : %lu\n", (unsigned long)stats->filter_invalid_rows);
    printf("baris warning        : %lu\n", (unsigned long)stats->warning_rows);
    printf("baris emergency      : %lu\n", (unsigned long)stats->emergency_rows);

    log_stats_compute_scatter(&stats->raw_points, &raw_result, &raw_ok);
    log_stats_compute_scatter(&stats->filtered_points, &filtered_result, &filtered_ok);
    print_scatter("MENTAH", &raw_result, raw_ok);
    print_scatter("TERFILTER", &filtered_result, filtered_ok);

    if (raw_ok && filtered_ok && raw_result.rms_radius_m > 0.0) {
        printf("\nPenurunan RMS (mentah -> terfilter): %.1f %%\n",
               100.0 * (1.0 - (filtered_result.rms_radius_m / raw_result.rms_radius_m)));
    }
}

void log_stats_free(log_stats_t *stats)
{
    point_list_free(&stats->raw_points);
    point_list_free(&stats->filtered_points);
}
