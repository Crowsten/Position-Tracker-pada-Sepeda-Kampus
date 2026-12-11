#ifndef CONFIG_H
#define CONFIG_H

//konfigurasi
#define GPS_RX_PIN              4
#define GPS_TX_PIN              3  /* Not connected to GPS RX. */
#define GPS_BAUD_RATE           9600UL
#define PC_BAUD_RATE            115200UL
#define GPS_RING_SIZE           128U /* Power of two, one slot reserved. */
#define GPS_LINE_SIZE           96U  /* Includes terminating NUL. */
#define GPS_TIMEOUT_MS          3000UL
#define GPS_RMC_WAIT_MS         250UL /* Prefer GGA metadata when available. */
#define GPS_READ_BUDGET         32U

// Jonathan Filter
#define FILTER_REFERENCE_LATITUDE_E6      (-6891500L)
#define FILTER_REFERENCE_LONGITUDE_E6     (107610700L)
#define FILTER_LONGITUDE_SCALE_PERMILLE   993L
#define FILTER_MAX_SPEED_MPS              8L
#define FILTER_WINDOW_SIZE                5U
#define FILTER_MAX_CONSECUTIVE_REJECTS    3U
#define LOGGER_LINE_SIZE                  96U

#ifndef GPS_INPUT_SYNTHETIC
#define GPS_INPUT_SYNTHETIC     0
#endif

#endif
