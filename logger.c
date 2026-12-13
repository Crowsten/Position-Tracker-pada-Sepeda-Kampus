#include "logger.h"
#include "filter.h"
#include "config.h"

static char line_buffer[LOGGER_LINE_SIZE];
static uint8_t line_length;
static void (*output_line_callback)(const char *line);

static void append_character(char character)
{
    if (line_length < (LOGGER_LINE_SIZE - 1U)) {
        line_buffer[line_length] = character;
        line_length++;
    }
}

static void append_unsigned(uint32_t value)
{
    char digits[10];
    uint8_t digit_count = 0;

    do {
        digits[digit_count] = (char)('0' + (value % 10U));
        digit_count++;
        value /= 10U;
    } while (value > 0U);

    while (digit_count > 0U) {
        digit_count--;
        append_character(digits[digit_count]);
    }
}

static void append_signed(int32_t value)
{
    if (value < 0) {
        append_character('-');
        append_unsigned(0U - (uint32_t)value);
    } else {
        append_unsigned((uint32_t)value);
    }
}

void logger_init(void (*output_line)(const char *line))
{
    output_line_callback = output_line;
    line_length = 0;
}

void logger_write(const gps_raw_t *raw)
{
    filter_t filter_result;
    logging_t record;

    if (raw == 0 || output_line_callback == 0) {
        return;
    }

    filter_get_result(&filter_result);

    //record log
    record.time_ms = raw->timestamp_ms;
    record.raw_latitude = raw->latitude_e6;
    record.raw_longitude = raw->longitude_e6;
    record.log_filtered_latitude = filter_result.latitude_filtered;
    record.log_filtered_longitude = filter_result.longitude_filtered;

    if (raw->is_timeout) {
        record.fix_status = FIX_TIMEOUT;
    } else if (raw->has_fix) {
        record.fix_status = FIX_VALID;
    } else {
        record.fix_status = FIX_NONE;
    }
    record.rejected = filter_result.rejected;
    record.filter_valid = filter_result.valid;

    // Tunggu faiz
    record.area_id = 0;
    record.geo_status = 0;
    record.warning = 0;
    record.emergency = 0;

    /* Susun satu baris CSV. */
    line_length = 0;
    append_character('B');
    append_character(',');
    append_unsigned(record.time_ms);
    append_character(',');
    if (record.fix_status == FIX_VALID) {
        append_signed(record.raw_latitude);
    }
    append_character(',');
    if (record.fix_status == FIX_VALID) {
        append_signed(record.raw_longitude);
    }
    append_character(',');
    if (record.filter_valid) {
        append_signed(record.log_filtered_latitude);
    }
    append_character(',');
    if (record.filter_valid) {
        append_signed(record.log_filtered_longitude);
    }
    append_character(',');
    append_unsigned(record.fix_status);
    append_character(',');
    append_unsigned(record.rejected);
    append_character(',');
    append_unsigned(record.filter_valid);
    append_character(',');
    append_unsigned(record.area_id);
    append_character(',');
    append_unsigned(record.geo_status);
    append_character(',');
    append_unsigned(record.warning);
    append_character(',');
    append_unsigned(record.emergency);
    line_buffer[line_length] = '\0';

    output_line_callback(line_buffer);
}