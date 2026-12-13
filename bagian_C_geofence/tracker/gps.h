/* STUB milik Anggota A: ganti dengan versi asli. */
#ifndef GPS_H
#define GPS_H
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t time_utc;   /* hhmmss */
    int32_t  lat_e6;     /* degrees x 1e6 */
    int32_t  lon_e6;
    bool     has_fix;
    uint8_t  satellites;
    uint16_t hdop_x100;
} gps_raw_t;
#endif
