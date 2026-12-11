<<<<<<< HEAD
#ifndef types_h
#define types_h

#include <stdint.h>
#include <stdbool.h>

// bagian define

// Hezkiel
#define GPS_UTC_UNKNOWN        UINT32_MAX
#define GPS_HDOP_UNKNOWN       UINT16_MAX
#define GPS_SATELLITES_UNKNOWN UINT8_MAX

// Jonathan
#define FIX_NONE     0
#define FIX_VALID    1
#define FIX_TIMEOUT  2

// Faiz


// bagian struct

// Hezkiel
typedef struct {
    uint32_t timestamp_ms;
    uint32_t utc_time_ms;

    int32_t latitude_e6;
    int32_t longitude_e6;

    uint16_t hdop_x100;
    uint8_t satellites;

    bool has_fix;
    bool is_timeout;
    bool new_data;
    bool status_changed;
} gps_raw_t;


// Jonathan
typedef struct {
    int32_t latitude_filtered; // lintang hasil filter ^6
    int32_t longitude_filtered; // bujur hasil filter ^6
    int32_t x_cm; // offset terhadap referensi
    int32_t y_cm;
    uint8_t valid; // posisi sesuai
    uint8_t rejected;
} filter_t;

typedef struct {
    uint32_t time_ms;
    int32_t raw_latitude, raw_longitude;
    int32_t log_filtered_latitude, log_filtered_longitude;
    uint8_t fix_status;
    uint8_t rejected;
    uint8_t area_id;
    uint8_t geo_status;
    uint8_t warning;
    uint8_t emergency;
} logging_t;


// Faiz


#endif
=======
#ifndef types_h
#define types_h

#include <stdint.h>
#include <stdbool.h>

// bagian define

// Hezkiel
#define GPS_UTC_UNKNOWN        UINT32_MAX
#define GPS_HDOP_UNKNOWN       UINT16_MAX
#define GPS_SATELLITES_UNKNOWN UINT8_MAX

// Jonathan


// Faiz


// bagian struct

// Hezkiel
typedef struct {
    uint32_t timestamp_ms;
    uint32_t utc_time_ms;

    int32_t latitude_e6;
    int32_t longitude_e6;

    uint16_t hdop_x100;
    uint8_t satellites;

    bool has_fix;
    bool is_timeout;
    bool new_data;
    bool status_changed;
} gps_raw_t;


// Jonathan
typedef struct {
    int32_t latitude_filtered; // lintang hasil filter ^6
    int32_t longitude_filtered; // bujur hasil filter ^6
    int32_t x_cm; // offset terhadap referensi
    int32_t y_cm;
    uint8_t valid; // posisi sesuai
    uint8_t rejected;
} filter_t;

typedef struct {
    uint32_t time_ms;
    int32_t raw_latitude, raw_longitude;
    int32_t log_filtered_latitude, log_filtered_longitude;
    uint8_t fix_status;
    uint8_t rejected;
    uint8_t area_id;
    uint8_t geo_status;
    uint8_t warning;
    uint8_t emergency;
} logging_t;


// Faiz


#endif
>>>>>>> origin/main
