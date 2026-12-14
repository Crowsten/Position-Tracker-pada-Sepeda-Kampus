#ifndef CONFIG_H
#define CONFIG_H

// konfigurasi GPS (Hezkiel)
#define GPS_RX_PIN              4
#define GPS_TX_PIN              3  /* Not connected to GPS RX. */
#define GPS_BAUD_RATE           9600UL
#define PC_BAUD_RATE            115200UL
#define GPS_RING_SIZE           128U /* Power of two, one slot reserved. */
#define GPS_LINE_SIZE           96U  /* Includes terminating NUL. */
#define GPS_TIMEOUT_MS          3000UL
#define GPS_RMC_WAIT_MS         250UL /* Prefer GGA metadata when available. */
#define GPS_READ_BUDGET         32U

// Jonathan Filter & Logger
#define FILTER_REFERENCE_LATITUDE_E6      (-6891500L)
#define FILTER_REFERENCE_LONGITUDE_E6     (107610700L)
#define FILTER_LONGITUDE_SCALE_PERMILLE   993L
#define FILTER_MAX_SPEED_MPS              8L
#define FILTER_WINDOW_SIZE                5U
#define FILTER_MAX_CONSECUTIVE_REJECTS    3U
#define LOGGER_LINE_SIZE                  96U

// Faiz Geofence, Alert & Menu
#define GEO_AREA_COUNT          10U
#define GEO_DEFAULT_AREA        1U
#define GEO_NAME_LEN            20U
#define GEO_M_PER_E6_LAT        0.11132f
#define GEO_M_PER_E6_LON        0.11052f
#define GEO_MARGIN_M            5.0f
#define GEO_CONFIRM_OUT         5U
#define GEO_CONFIRM_IN          3U
#define GEO_EMERGENCY_MS        10000UL
#define GEO_MAX_SPAN_E6         40000L

#define PIN_WARNING             13U  /* LED_BUILTIN pada Arduino Uno */
#define PIN_EMERGENCY           8U   /* Buzzer atau relay subsistem darurat */
#define MENU_BUFFER_LEN         8U

#ifndef GPS_INPUT_SYNTHETIC
#define GPS_INPUT_SYNTHETIC     0
#endif

#endif