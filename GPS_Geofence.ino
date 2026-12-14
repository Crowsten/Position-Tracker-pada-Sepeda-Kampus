#include <Arduino.h>
#include <SoftwareSerial.h>
#include "config.h"
#include "scheduler.h"
#include "filter.h"
#include "geofence.h"
#include "alert.h"
#include "menu.h"
#include "logger.h"

#if !GPS_INPUT_SYNTHETIC
static SoftwareSerial gpsSerial(GPS_RX_PIN, GPS_TX_PIN);
#endif

static alert_t alertState;
static menu_t terminalMenu;

static void printLogLine(const char *line) {
    Serial.println(line);
}

static void writeMenuChar(char c) {
    Serial.write(c);
}

static void onAlertEvent(alert_event_t event, const geo_status_t *status) {
    (void)status;
    switch (event) {
    case ALERT_WARNING_ON:
        digitalWrite(PIN_WARNING, HIGH);
        Serial.println(F("# PERINGATAN: sepeda berada di luar area!"));
        break;
    case ALERT_WARNING_OFF:
        digitalWrite(PIN_WARNING, LOW);
        Serial.println(F("# Peringatan selesai."));
        break;
    case ALERT_EMERGENCY_ON:
        digitalWrite(PIN_EMERGENCY, HIGH);
        Serial.println(F("# DARURAT: subsistem emergency diaktifkan!"));
        break;
    case ALERT_EMERGENCY_OFF:
        digitalWrite(PIN_EMERGENCY, LOW);
        Serial.println(F("# Status darurat dinonaktifkan."));
        break;
    }
}

static void updateGeofenceAndAlert(const gps_raw_t *raw) {
    geo_status_t status;
    geofence_update(raw);
    geofence_get_status(&status);
    alert_dispatch(&alertState, &status);
}

static void serviceTerminalMenu(uint32_t current_time_ms) {
    (void)current_time_ms;
#if !GPS_INPUT_SYNTHETIC
    while (Serial.available() > 0) {
        menu_feed_active(&terminalMenu, (char)Serial.read(), writeMenuChar);
    }
#endif
}

static void initializeHardware(void) {
    Serial.begin(PC_BAUD_RATE);
#if !GPS_INPUT_SYNTHETIC
    gpsSerial.begin(GPS_BAUD_RATE);
#endif
    pinMode(PIN_WARNING, OUTPUT);
    pinMode(PIN_EMERGENCY, OUTPUT);
    digitalWrite(PIN_WARNING, LOW);
    digitalWrite(PIN_EMERGENCY, LOW);

    Serial.println(F("# B,time_ms,raw_lat_e6,raw_lon_e6,filt_lat_e6,filt_lon_e6,fix_status,rejected,filter_valid,area_id,geo_status,warning,emergency"));
    Serial.print(F("# sizeof(gps_raw_t)="));
    Serial.println(sizeof(gps_raw_t));
    Serial.print(F("# sizeof(gps_stats_t)="));
    Serial.println(sizeof(gps_stats_t));
    Serial.print(F("# sizeof(geofence_t)="));
    Serial.println(sizeof(geofence_t));
#if GPS_INPUT_SYNTHETIC
    Serial.println(F("# SOURCE=PC_SYNTHETIC"));
#else
    Serial.println(F("# SOURCE=GPS_UART"));
#endif
}

static void initializeScheduler(void) {
    filter_init();
    geofence_init();
    alert_init(&alertState, onAlertEvent);
    menu_init(&terminalMenu);
    logger_init(printLogLine);

    /* Urutan hook: filter (B) -> geofence & alert (C) -> logger (B) -> menu (C). */
    scheduler_hooks_t hooks = {
        filter_update,
        updateGeofenceAndAlert,
        logger_write,
        serviceTerminalMenu
    };
    scheduler_init(&hooks);

#if !GPS_INPUT_SYNTHETIC
    menu_print(writeMenuChar);
#endif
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