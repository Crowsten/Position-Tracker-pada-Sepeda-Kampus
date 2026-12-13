#ifndef LOG_ROW_H
#define LOG_ROW_H

#include <stdint.h>

// Jumlah kolom setelah awalan "B,". Urutan sama dengan logger.h di Arduino:
// time_ms, raw_lat_e6, raw_lon_e6, filt_lat_e6, filt_lon_e6,
// fix_status, rejected, filter_valid, area_id, geo_status, warning, emergency
#define LOG_ROW_FIELD_COUNT 12

typedef struct {
    uint32_t time_ms;
    int has_raw;  // 1 jika koordinat mentah ada (tidak kosong)
    int32_t raw_latitude_e6;
    int32_t raw_longitude_e6;
    int has_filtered;  // 1 jika koordinat terfilter ada
    int32_t filtered_latitude_e6;
    int32_t filtered_longitude_e6;
    int fix_status;  // 0 = none, 1 = valid, 2 = timeout
    int rejected;
    int filter_valid;
    int area_id;
    int geo_status;
    int warning;
    int emergency;
} log_row_t;

// line_fields: teks 12 kolom CSV tanpa awalan "B," (boleh diakhiri CR/LF).
// is_valid = 1 jika jumlah kolom, angka, dan rentang nilainya benar.
void log_parse_fields(const char *line_fields, log_row_t *row, int *is_valid);

#endif
