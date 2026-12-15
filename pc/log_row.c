#include "log_row.h"

#include <stdlib.h>
#include <string.h>

#define MAX_LINE_LENGTH 256

// Mengubah teks menjadi angka bulat. Teks kosong -> is_present = 0.
// is_ok = 0 jika bukan angka atau ada sisa karakter.
static void parse_integer(const char *text, long long *value, int *is_present, int *is_ok)
{
    char *end_pointer = 0;

    *is_ok = 1;
    if (text[0] == '\0') {
        *is_present = 0;
        *value = 0;
        return;
    }

    *is_present = 1;
    *value = strtoll(text, &end_pointer, 10);
    if (end_pointer == text || *end_pointer != '\0') {
        *is_ok = 0;
    }
}

void log_parse_fields(const char *line_fields, log_row_t *row, int *is_valid)
{
    char copy[MAX_LINE_LENGTH];
    char *fields[LOG_ROW_FIELD_COUNT];
    size_t length;
    size_t index;
    int field_count = 1;
    long long value[LOG_ROW_FIELD_COUNT];  // long di MinGW hanya 32 bit, time_ms butuh sampai 2^32 - 1
    int present[LOG_ROW_FIELD_COUNT];
    int ok;
    int field_index;

    *is_valid = 0;
    memset(row, 0, sizeof(*row));

    length = strlen(line_fields);
    if (length == 0 || length >= MAX_LINE_LENGTH) {
        return;
    }
    memcpy(copy, line_fields, length + 1);

    // Buang CR/LF di akhir.
    while (length > 0 && (copy[length - 1] == '\r' || copy[length - 1] == '\n')) {
        length--;
        copy[length] = '\0';
    }

    // Pisahkan berdasarkan koma, kolom kosong tetap dihitung.
    fields[0] = copy;
    for (index = 0; index < length; index++) {
        if (copy[index] == ',') {
            copy[index] = '\0';
            if (field_count >= LOG_ROW_FIELD_COUNT) {
                return;  // kolom terlalu banyak
            }
            fields[field_count] = &copy[index + 1];
            field_count++;
        }
    }
    if (field_count != LOG_ROW_FIELD_COUNT) {
        return;
    }

    for (field_index = 0; field_index < LOG_ROW_FIELD_COUNT; field_index++) {
        parse_integer(fields[field_index], &value[field_index], &present[field_index], &ok);
        if (!ok) {
            return;
        }
    }

    // Kolom yang tidak boleh kosong: time_ms dan kolom 5 sampai 11.
    if (!present[0]) {
        return;
    }
    for (field_index = 5; field_index < LOG_ROW_FIELD_COUNT; field_index++) {
        if (!present[field_index]) {
            return;
        }
    }

    // Koordinat harus lengkap sepasang (lintang dan bujur) atau kosong keduanya.
    if (present[1] != present[2] || present[3] != present[4]) {
        return;
    }

    // Pemeriksaan rentang nilai.
    if (value[0] < 0 || value[0] > 4294967295LL) {
        return;
    }
    if (present[1] && (value[1] < -90000000L || value[1] > 90000000L ||
                       value[2] < -180000000L || value[2] > 180000000L)) {
        return;
    }
    if (present[3] && (value[3] < -90000000L || value[3] > 90000000L ||
                       value[4] < -180000000L || value[4] > 180000000L)) {
        return;
    }
    if (value[5] < 0 || value[5] > 2) {
        return;
    }
    if (value[6] < 0 || value[6] > 1 || value[7] < 0 || value[7] > 1) {
        return;
    }
    if (value[8] < 0 || value[8] > 255 || value[9] < 0 || value[9] > 255) {
        return;
    }
    if (value[10] < 0 || value[10] > 1 || value[11] < 0 || value[11] > 1) {
        return;
    }

    row->time_ms = (uint32_t)value[0];
    row->has_raw = present[1];
    row->raw_latitude_e6 = (int32_t)value[1];
    row->raw_longitude_e6 = (int32_t)value[2];
    row->has_filtered = present[3];
    row->filtered_latitude_e6 = (int32_t)value[3];
    row->filtered_longitude_e6 = (int32_t)value[4];
    row->fix_status = (int)value[5];
    row->rejected = (int)value[6];
    row->filter_valid = (int)value[7];
    row->area_id = (int)value[8];
    row->geo_status = (int)value[9];
    row->warning = (int)value[10];
    row->emergency = (int)value[11];
    *is_valid = 1;
}
