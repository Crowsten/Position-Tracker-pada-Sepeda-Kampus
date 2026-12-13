/* STUB milik Anggota B: ganti dengan versi asli. */
#ifndef FILTER_H
#define FILTER_H
#include "gps.h"

typedef struct {
    gps_raw_t raw;
    int32_t   lat_e6;
    int32_t   lon_e6;
    bool      valid;     /* false: no fix, corrupt, or rejected jump */
} gps_filtered_t;
#endif
