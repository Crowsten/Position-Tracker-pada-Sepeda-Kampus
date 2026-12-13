/* DEMO bagian C dengan posisi simulasi. Wrapper final dibuat Anggota A. */
#include "geofence.h"
#include "alert.h"
#include "menu.h"

const uint8_t PIN_WARNING = LED_BUILTIN;
const uint8_t PIN_EMERGENCY = 8;      /* buzzer or relay */

geofence_t fence;
alert_t alert;
menu_t menu;

void writeChar(char c) { Serial.write(c); }

void onAlert(alert_event_t event, const geo_status_t *status)
{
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

void setup()
{
    Serial.begin(115200);
    pinMode(PIN_WARNING, OUTPUT);
    pinMode(PIN_EMERGENCY, OUTPUT);
    geofence_init(&fence);
    alert_init(&alert, onAlert);
    menu_init(&menu);
    menu_print(writeChar);
}

void loop()
{
    static uint32_t last = 0;
    static uint8_t step = 0;

    while (Serial.available() > 0) menu_feed(&menu, (char)Serial.read(), &fence, writeChar);

    if (millis() - last >= 1000UL) {
        last = millis();
        gps_filtered_t pos = {};
        geo_status_t status;
        uint8_t k = (step < 60) ? step : (uint8_t)(120 - step);  /* out and back */
        pos.lat_e6 = -6892900L - 15L * k;
        pos.lon_e6 = 107610200L;
        pos.valid = true;
        step = (uint8_t)((step + 1) % 120);

        geofence_update(&fence, &pos, last, &status);
        alert_dispatch(&alert, &status);
        Serial.print(F("# status="));
        Serial.print(status.state == GEO_INSIDE ? F("DI DALAM") :
                     status.state == GEO_OUTSIDE ? F("DI LUAR") : F("BELUM DIKETAHUI"));
        Serial.print(F(" jarak_batas_m="));
        Serial.println(status.distance_m, 1);
    }
}
