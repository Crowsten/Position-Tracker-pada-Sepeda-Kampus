#include <Arduino.h>
#include <SoftwareSerial.h>
#include "config.h"
#include "scheduler.h"

#if !GPS_INPUT_SYNTHETIC
static SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);
#endif

/* Temporary diagnostic output for A. Replace with B's CSV adapter later.
 * Empty data in startup is never represented as a valid position. */
static void printGpsEvent(const gps_raw_t *raw) {
    Serial.print(F("A,"));
    Serial.print(raw->timestamp_ms);
    Serial.print(',');
    if (raw->utc_time_ms != GPS_UTC_UNKNOWN) Serial.print(raw->utc_time_ms);
    Serial.print(',');
    if (raw->has_fix) Serial.print(raw->latitude_e6);
    Serial.print(',');
    if (raw->has_fix) Serial.print(raw->longitude_e6);
    Serial.print(',');
    if (raw->satellites != GPS_SATELLITES_UNKNOWN) Serial.print(raw->satellites);
    Serial.print(',');
    if (raw->hdop_x100 != GPS_HDOP_UNKNOWN) Serial.print(raw->hdop_x100);
    Serial.print(',');
    Serial.print(raw->has_fix ? 1 : 0);
    Serial.print(',');
    Serial.print(raw->is_timeout ? 1 : 0);
    Serial.print(',');
    Serial.print(raw->new_data ? 1 : 0);
    Serial.print(',');
    Serial.println(raw->status_changed ? 1 : 0);
}

static void initializeHardware(void) {
    Serial.begin(PC_BAUD_RATE);
#if !GPS_INPUT_SYNTHETIC
    gpsSerial.begin(GPS_BAUD_RATE);
#endif
    Serial.println(F("# A,timestamp_ms,utc_time_ms,latitude_e6,longitude_e6,satellites,hdop_x100,has_fix,is_timeout,new_data,status_changed"));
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
    scheduler_hooks_t hooks = {NULL, NULL, printGpsEvent, NULL};
    /* B/C integration later: replace NULLs and diagnostic logger with
       real adapter functions; keep the same scheduler interface. */
       // nunggu jocan & faiz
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
