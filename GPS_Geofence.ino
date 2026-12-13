#include <Arduino.h>
#include <SoftwareSerial.h>
#include "config.h"
#include "scheduler.h"
#include "filter.h"
#include "logger.h"

#if !GPS_INPUT_SYNTHETIC
static SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);
#endif

/* Dipanggil oleh logger (B) dengan satu baris CSV siap kirim. */
static void printLogLine(const char *line) {
    Serial.println(line);
}

static void initializeHardware(void) {
    Serial.begin(PC_BAUD_RATE);
#if !GPS_INPUT_SYNTHETIC
    gpsSerial.begin(GPS_BAUD_RATE);
#endif
    Serial.println(F("# B,time_ms,raw_lat_e6,raw_lon_e6,filt_lat_e6,filt_lon_e6,fix_status,rejected,filter_valid,area_id,geo_status,warning,emergency"));
    Serial.print(F("# sizeof(gps_raw_t)="));
    Serial.println(sizeof(gps_raw_t));
    Serial.print(F("# sizeof(gps_stats_t)="));
    Serial.println(sizeof(gps_stats_t));
#if GPS_INPUT_SYNTHETIC
    Serial.println(F("# SOURCE=PC_SYNTHETIC"));
#else
    Serial.println(F("# SOURCE=GPS_UART"));
#endif
}

static void initializeScheduler(void) {
    filter_init();
    logger_init(printLogLine);

    /* Urutan hook: filter -> geofence -> logger -> service.
       geofence (NULL) menunggu Faiz; service (NULL) untuk menu nanti. */
    scheduler_hooks_t hooks = {filter_update, NULL, logger_write, NULL};
    scheduler_init(&hooks);
}

static void acquireGpsBytes(void) {
    uint8_t count = 0;
#if GPS_INPUT_SYNTHETIC
    while (count < GPS_READ_BUDGET && Serial.available() > 0) {
        scheduler_feed_byte((uint8_t)Serial.read());
        ++count;
    }
#else
    if (gpsSerial.overflow()) scheduler_notify_uart_overflow();
    while (count < GPS_READ_BUDGET && gpsSerial.available() > 0) {
        scheduler_feed_byte((uint8_t)gpsSerial.read());
        ++count;
    }
    if (gpsSerial.overflow()) scheduler_notify_uart_overflow();
#endif
}

static void runScheduler(void) {
    scheduler_tick(millis());
}

void setup(void) {
    initializeHardware();
    initializeScheduler();
}

void loop(void) {
    acquireGpsBytes();
    runScheduler();
}
