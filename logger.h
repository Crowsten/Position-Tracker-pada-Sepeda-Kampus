#ifndef LOGGER_H
#define LOGGER_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Format baris CSV (satu baris per data GPS baru atau perubahan status):
// B,time_ms,raw_lat_e6,raw_lon_e6,filt_lat_e6,filt_lon_e6,fix_status,rejected,
//   filter_valid,area_id,geo_status,warning,emergency
//
// fix_status  : 0 = tanpa fix (FIX_NONE), 1 = valid (FIX_VALID), 2 = timeout (FIX_TIMEOUT)
// rejected    : 1 = sampel ditolak gerbang kecepatan filter
// filter_valid: 1 = kolom filt_* berisi posisi terfilter yang sah
// geo_status  : 0 = tidak diketahui, 1 = di dalam area, 2 = di luar area (geo_state_t)
// warning, emergency: 0 atau 1
//
// Kolom raw_* kosong bila fix_status bukan 1. Kolom filt_* kosong bila filter_valid = 0.

void logger_init(void (*output_line)(const char *line));

void logger_write(const gps_raw_t *raw);

#ifdef __cplusplus
}
#endif

#endif