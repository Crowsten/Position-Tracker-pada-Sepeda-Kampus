#ifndef LOGGER_H
#define LOGGER_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
*Format CSV
* B,time_ms,raw_lat_e6,raw_lon_e6,filt_lat_e6,filt_lon_e6,fix_status,rejected,
*   filter_valid,area_id,geo_status,warning,emergency
*
* raw akan kosong jika tidak ada fix dan filter akan kosong jika tidak valid
*/

void logger_init(void (*output_line)(const char *line));

void logger_write(const gps_raw_t *raw);

#ifdef __cplusplus
}
#endif

#endif