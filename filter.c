#include "filter.h"
#include "config.h"

// 10^-6 derajat = 11.132 cm.
#define CENTIMETERS_PER_MICRODEGREE_X1000   11132L

// Batas selisih koordinat dari titik referensi sekitar 11 km. Mencegah overflow int32_t dan menolak koordinat yang tidak masuk akal
#define MAX_OFFSET_MICRODEGREES             100000L

static filter_t filter_result;

static int32_t window_x_cm[FILTER_WINDOW_SIZE];
static int32_t window_y_cm[FILTER_WINDOW_SIZE];
static uint8_t window_sample_count;
static uint8_t window_next_index;

static uint8_t has_accepted_position;
static int32_t last_accepted_x_cm;
static int32_t last_accepted_y_cm;
static uint32_t last_accepted_timestamp_ms;
static uint8_t consecutive_reject_count;

void filter_init(void)
{
    filter_result.latitude_filtered = 0;
    filter_result.longitude_filtered = 0;
    filter_result.x_cm = 0;
    filter_result.y_cm = 0;
    filter_result.valid = 0;
    filter_result.rejected = 0;

    window_sample_count = 0;
    window_next_index = 0;
    has_accepted_position = 0;
    consecutive_reject_count = 0;
}

void filter_update(const gps_raw_t *raw)
{
    int32_t delta_latitude;
    int32_t delta_longitude;
    int32_t x_cm;
    int32_t y_cm;
    int32_t delta_x_cm;
    int32_t delta_y_cm;
    int32_t allowed_distance_cm;
    int32_t sum_x_cm = 0;
    int32_t sum_y_cm = 0;
    uint32_t elapsed_ms;
    uint8_t index;

    if (raw == 0) {
        return;
    }

    // Tanpa fix atau timeout: posisi terakhir dipertahankan, ditandai tidak valid.
    if (!raw->has_fix || raw->is_timeout) {
        filter_result.valid = 0;
        filter_result.rejected = 0;
        return;
    }

    // proses ketika ada data baru
    if (!raw->new_data) {
        return;
    }

    // Konversi offset terhadap titik referensi
    delta_latitude = raw->latitude_e6 - FILTER_REFERENCE_LATITUDE_E6;
    delta_longitude = raw->longitude_e6 - FILTER_REFERENCE_LONGITUDE_E6;
    if (delta_latitude > MAX_OFFSET_MICRODEGREES || delta_latitude < -MAX_OFFSET_MICRODEGREES ||
        delta_longitude > MAX_OFFSET_MICRODEGREES || delta_longitude < -MAX_OFFSET_MICRODEGREES) {
        filter_result.rejected = 1;
        return;
    }
    y_cm = (delta_latitude * CENTIMETERS_PER_MICRODEGREE_X1000) / 1000L;
    x_cm = (((delta_longitude * FILTER_LONGITUDE_SCALE_PERMILLE) / 1000L)
            * CENTIMETERS_PER_MICRODEGREE_X1000) / 1000L;

    //Pergeseran dibatasi kecepatan maksimum
    if (has_accepted_position) {
        elapsed_ms = raw->timestamp_ms - last_accepted_timestamp_ms;
        if (elapsed_ms > GPS_TIMEOUT_MS) {
            elapsed_ms = GPS_TIMEOUT_MS;
        }
        allowed_distance_cm = (FILTER_MAX_SPEED_MPS * (int32_t)elapsed_ms) / 10L;

        delta_x_cm = x_cm - last_accepted_x_cm;
        delta_y_cm = y_cm - last_accepted_y_cm;
        if (delta_x_cm < 0) {
            delta_x_cm = -delta_x_cm;
        }
        if (delta_y_cm < 0) {
            delta_y_cm = -delta_y_cm;
        }

        if (delta_x_cm > allowed_distance_cm || delta_y_cm > allowed_distance_cm) {
            consecutive_reject_count++;
            if (consecutive_reject_count < FILTER_MAX_CONSECUTIVE_REJECTS) {
                filter_result.rejected = 1;
                return;
            }
            window_sample_count = 0;
            window_next_index = 0;
        }
    }
    
    //Posisi yang sudah diterima di rapihkan dengan rata" pergerakan
    has_accepted_position = 1;
    consecutive_reject_count = 0;
    last_accepted_x_cm = x_cm;
    last_accepted_y_cm = y_cm;
    last_accepted_timestamp_ms = raw->timestamp_ms;

    window_x_cm[window_next_index] = x_cm;
    window_y_cm[window_next_index] = y_cm;
    window_next_index = (uint8_t)((window_next_index + 1U) % FILTER_WINDOW_SIZE);
    if (window_sample_count < FILTER_WINDOW_SIZE) {
        window_sample_count++;
    }
    for (index = 0; index < window_sample_count; index++) {
        sum_x_cm += window_x_cm[index];
        sum_y_cm += window_y_cm[index];
    }
    filter_result.x_cm = sum_x_cm / (int32_t)window_sample_count;
    filter_result.y_cm = sum_y_cm / (int32_t)window_sample_count;

    //konversi ke derajat untuk geofence dan log
    filter_result.latitude_filtered = FILTER_REFERENCE_LATITUDE_E6
        + (filter_result.y_cm * 1000L) / CENTIMETERS_PER_MICRODEGREE_X1000;
    filter_result.longitude_filtered = FILTER_REFERENCE_LONGITUDE_E6
        + (((filter_result.x_cm * 1000L) / CENTIMETERS_PER_MICRODEGREE_X1000) * 1000L)
          / FILTER_LONGITUDE_SCALE_PERMILLE;

    filter_result.valid = 1;
    filter_result.rejected = 0;
}

void filter_get_result(filter_t *output)
{
    if (output != 0) {
        *output = filter_result;
    }
}