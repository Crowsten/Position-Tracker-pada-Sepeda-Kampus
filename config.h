#ifndef CONFIG_H
#define CONFIG_H

/* Shared configuration. Distances: metres; speeds: metres/second. */
#define GPS_RX_PIN              4
#define GPS_TX_PIN              3  /* Not connected to GPS RX. */
#define GPS_BAUD_RATE           9600UL
#define PC_BAUD_RATE            115200UL
#define GPS_RING_SIZE           128U /* Power of two, one slot reserved. */
#define GPS_LINE_SIZE           96U  /* Includes terminating NUL. */
#define GPS_TIMEOUT_MS          3000UL
#define GPS_RMC_WAIT_MS         250UL /* Prefer GGA metadata when available. */
#define GPS_READ_BUDGET         32U

/* 0 = physical GPS; 1 = NMEA injected by PC via USB Serial. */
#ifndef GPS_INPUT_SYNTHETIC
#define GPS_INPUT_SYNTHETIC     0
#endif

#endif
