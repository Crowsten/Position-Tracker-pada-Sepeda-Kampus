#include "gps.h"
#include "config.h"
#include <string.h>
#include <stddef.h>

#if GPS_RING_SIZE < 2 || GPS_RING_SIZE > 256 || (GPS_RING_SIZE & (GPS_RING_SIZE - 1))
#error GPS_RING_SIZE must be a power of two between 2 and 256
#endif
#if GPS_LINE_SIZE < 83 || GPS_LINE_SIZE > 255
#error GPS_LINE_SIZE must be between 83 and 255
#endif
#define RING_MASK (GPS_RING_SIZE - 1U)
#define MAX_FIELDS 20U

typedef struct {
    uint32_t utc_ms;
    int32_t latitude_e6;
    int32_t longitude_e6;
    uint16_t hdop_x100;
    uint8_t satellites;
    bool has_fix;
    bool is_gga;
} parsed_sentence_t;

static uint8_t ring_buffer[GPS_RING_SIZE];
static uint8_t ring_head, ring_tail;
static char line_buffer[GPS_LINE_SIZE];
static uint8_t line_length;
static bool collecting_line, saw_cr;
static gps_raw_t raw_data;
static gps_stats_t stats;
static bool clock_started, state_reported;
static uint32_t last_valid_ms;
static bool epoch_active, epoch_published, epoch_no_fix;
static uint32_t epoch_utc_ms;
static bool pending_rmc;
static parsed_sentence_t pending_sentence;
static uint32_t pending_since_ms;

static void reset_line(void) {
    collecting_line = false;
    saw_cr = false;
    line_length = 0;
}

static void reset_epoch(void) {
    epoch_active = false;
    epoch_published = false;
    epoch_no_fix = false;
    pending_rmc = false;
    epoch_utc_ms = GPS_UTC_UNKNOWN;
}

static void is_digit(char character, bool *valid) {
    *valid = character >= '0' && character <= '9';
}

static void hex_value(char character, uint8_t *value, bool *valid) {
    *valid = true;
    if (character >= '0' && character <= '9') *value = (uint8_t)(character - '0');
    else if (character >= 'A' && character <= 'F') *value = (uint8_t)(character - 'A' + 10);
    else if (character >= 'a' && character <= 'f') *value = (uint8_t)(character - 'a' + 10);
    else { *value = 0; *valid = false; }
}

/* Unsigned integer with bounds and explicit overflow protection. */
static void parse_unsigned(const char *field, uint32_t limit, uint32_t *value, bool *valid) {
    uint32_t result = 0;
    bool digit;
    *valid = false;
    if (!*field) return;
    while (*field) {
        uint8_t number;
        is_digit(*field, &digit);
        if (!digit) return;
        number = (uint8_t)(*field++ - '0');
        if (result > limit / 10U || (result == limit / 10U && number > limit % 10U)) return;
        result = result * 10U + number;
    }
    *value = result;
    *valid = true;
}

/* Decimal syntax: digits, optional '.', then at least one digit.
 * Store two fractional digits; further digits are validated and truncated. */
static void parse_decimal_x100(const char *field, uint32_t limit, uint32_t *value, bool *valid) {
    uint32_t whole = 0, fraction = 0;
    uint8_t fraction_count = 0;
    bool digit;
    const char *cursor = field;
    *valid = false;
    is_digit(*cursor, &digit);
    if (!digit) return;
    while (*cursor && *cursor != '.') {
        uint8_t number;
        is_digit(*cursor, &digit);
        if (!digit) return;
        number = (uint8_t)(*cursor++ - '0');
        if (whole > (limit / 100U) / 10U ||
            (whole == (limit / 100U) / 10U && number > (limit / 100U) % 10U)) return;
        whole = whole * 10U + number;
    }
    if (*cursor == '.') {
        ++cursor;
        if (!*cursor) return;
        while (*cursor) {
            is_digit(*cursor, &digit);
            if (!digit) return;
            if (fraction_count < 2U) {
                fraction = fraction * 10U + (uint8_t)(*cursor - '0');
                ++fraction_count;
            }
            ++cursor;
        }
    }
    while (fraction_count < 2U) { fraction *= 10U; ++fraction_count; }
    if (fraction > limit - whole * 100U) return;
    *value = whole * 100U + fraction;
    *valid = true;
}

static void parse_utc(const char *field, uint32_t *value, bool *valid) {
    uint8_t index, hour, minute, second, fraction_count = 0;
    uint16_t fraction = 0;
    bool digit;
    *valid = false;
    for (index = 0; index < 6U; ++index) {
        is_digit(field[index], &digit);
        if (!digit) return;
    }
    hour = (uint8_t)((field[0] - '0') * 10 + field[1] - '0');
    minute = (uint8_t)((field[2] - '0') * 10 + field[3] - '0');
    second = (uint8_t)((field[4] - '0') * 10 + field[5] - '0');
    if (hour > 23U || minute > 59U || second > 59U) return;
    field += 6;
    if (*field == '.') {
        ++field;
        if (!*field) return;
        while (*field) {
            is_digit(*field, &digit);
            if (!digit) return;
            if (fraction_count < 3U) {
                fraction = (uint16_t)(fraction * 10U + (uint8_t)(*field - '0'));
                ++fraction_count;
            }
            ++field;
        }
    } else if (*field) return;
    while (fraction_count < 3U) { fraction *= 10U; ++fraction_count; }
    *value = ((uint32_t)hour * 3600UL + (uint32_t)minute * 60UL + second) * 1000UL + fraction;
    *valid = true;
}

static void parse_date(const char *field, bool *valid) {
    uint8_t index, day, month, year, days;
    bool digit;
    *valid = false;
    for (index = 0; index < 6U; ++index) {
        is_digit(field[index], &digit);
        if (!digit) return;
    }
    if (field[6] != '\0') return;
    day = (uint8_t)((field[0] - '0') * 10 + field[1] - '0');
    month = (uint8_t)((field[2] - '0') * 10 + field[3] - '0');
    year = (uint8_t)((field[4] - '0') * 10 + field[5] - '0');
    if (month < 1U || month > 12U || day < 1U) return;
    if (month == 2U) days = (year % 4U == 0U) ? 29U : 28U; /* Assumes 2000-2099. */
    else if (month == 4U || month == 6U || month == 9U || month == 11U) days = 30U;
    else days = 31U;
    *valid = day <= days;
}

/* NMEA ddmm.mmmm / dddmm.mmmm -> signed microdegrees.
 * No floating point or 64-bit operations. Round to nearest microdegree. */
static void parse_coordinate(const char *field, const char *hemisphere,
                             bool latitude, int32_t *value, bool *valid) {
    uint8_t degree_digits = latitude ? 2U : 3U;
    uint8_t index, minute_whole, fraction_count = 0;
    uint16_t degrees = 0, max_degrees = latitude ? 90U : 180U;
    uint32_t fraction = 0, minute_micro, magnitude;
    bool digit, negative, any_fraction_nonzero = false;
    *valid = false;
    if (!hemisphere[0] || hemisphere[1]) return;
    if (latitude) {
        if (hemisphere[0] != 'N' && hemisphere[0] != 'S') return;
        negative = hemisphere[0] == 'S';
    } else {
        if (hemisphere[0] != 'E' && hemisphere[0] != 'W') return;
        negative = hemisphere[0] == 'W';
    }
    for (index = 0; index < degree_digits + 2U; ++index) {
        is_digit(field[index], &digit);
        if (!digit) return;
        if (index < degree_digits) degrees = (uint16_t)(degrees * 10U + (uint8_t)(field[index] - '0'));
    }
    minute_whole = (uint8_t)((field[degree_digits] - '0') * 10 + field[degree_digits + 1U] - '0');
    field += degree_digits + 2U;
    if (*field == '.') {
        ++field;
        if (!*field) return;
        while (*field) {
            is_digit(*field, &digit);
            if (!digit) return;
            if (*field != '0') any_fraction_nonzero = true;
            if (fraction_count < 6U) {
                fraction = fraction * 10UL + (uint8_t)(*field - '0');
                ++fraction_count;
            }
            ++field;
        }
    } else if (*field) return;
    if (degrees > max_degrees || minute_whole >= 60U) return;
    if (degrees == max_degrees && (minute_whole != 0U || any_fraction_nonzero)) return;
    while (fraction_count < 6U) { fraction *= 10UL; ++fraction_count; }
    minute_micro = (uint32_t)minute_whole * 1000000UL + fraction;
    magnitude = (uint32_t)degrees * 1000000UL + (minute_micro + 30UL) / 60UL;
    *value = negative ? -(int32_t)magnitude : (int32_t)magnitude;
    *valid = true;
}

static void parse_position(char **fields, uint8_t first, parsed_sentence_t *parsed, bool *valid) {
    bool latitude_valid, longitude_valid;
    *valid = false;
    if (!fields[first][0] && !fields[first + 1U][0] &&
        !fields[first + 2U][0] && !fields[first + 3U][0]) {
        *valid = !parsed->has_fix;
        return;
    }
    parse_coordinate(fields[first], fields[first + 1U], true, &parsed->latitude_e6, &latitude_valid);
    parse_coordinate(fields[first + 2U], fields[first + 3U], false, &parsed->longitude_e6, &longitude_valid);
    *valid = latitude_valid && longitude_valid;
}

/* Preserve empty NMEA fields; strtok() would skip them. */
static void split_fields(char *body, char **fields, uint8_t *count, bool *valid) {
    char *cursor = body;
    *count = 1;
    *valid = false;
    fields[0] = body;
    while (*cursor) {
        if (*cursor == ',') {
            if (*count >= MAX_FIELDS) return;
            *cursor = '\0';
            fields[*count] = cursor + 1;
            ++*count;
        }
        ++cursor;
    }
    *valid = true;
}

static void parse_gga(char **fields, uint8_t count, parsed_sentence_t *parsed, bool *valid) {
    uint32_t number;
    bool ok;
    *valid = false;
    if (count < 15U) return;
    parse_unsigned(fields[6], 8U, &number, &ok);
    if (!ok) return;
    /* Qualities 6-8 are estimated/manual/simulation, not accepted as GPS fix. */
    parsed->has_fix = number >= 1U && number <= 5U;
    if (fields[1][0]) { parse_utc(fields[1], &parsed->utc_ms, &ok); if (!ok) return; }
    else if (parsed->has_fix) return;
    parse_position(fields, 2U, parsed, &ok);
    if (!ok) return;
    if (fields[7][0]) {
        parse_unsigned(fields[7], 99U, &number, &ok);
        if (!ok || (parsed->has_fix && number == 0U)) return;
        parsed->satellites = (uint8_t)number;
    } else if (parsed->has_fix) return;
    if (fields[8][0]) {
        parse_decimal_x100(fields[8], UINT16_MAX - 1U, &number, &ok);
        if (!ok) return;
        parsed->hdop_x100 = (uint16_t)number;
    } else if (parsed->has_fix) return;
    *valid = true;
}

static void parse_rmc(char **fields, uint8_t count, parsed_sentence_t *parsed, bool *valid) {
    bool ok;
    uint32_t unused_value;
    *valid = false;
    if (count < 12U || !fields[2][0] || fields[2][1]) return;
    if (fields[2][0] != 'A' && fields[2][0] != 'V') return;
    parsed->has_fix = fields[2][0] == 'A';
    /* Optional NMEA mode N = invalid; E/M/S = estimated/manual/simulator. */
    if (count >= 13U && fields[12][0]) {
        char mode = fields[12][0];
        if (fields[12][1] || !strchr("ADEMNSPRF", mode)) return;
        if (mode == 'N' || mode == 'E' || mode == 'M' || mode == 'S') parsed->has_fix = false;
    }
    if (fields[1][0]) { parse_utc(fields[1], &parsed->utc_ms, &ok); if (!ok) return; }
    else if (parsed->has_fix) return;
    parse_position(fields, 3U, parsed, &ok);
    if (!ok) return;
    /* Speed (knots) and course are checked, not exported: B computes m/s. */
    if (fields[7][0]) { parse_decimal_x100(fields[7], UINT32_MAX, &unused_value, &ok); if (!ok) return; }
    if (fields[8][0]) { parse_decimal_x100(fields[8], 35999UL, &unused_value, &ok); if (!ok) return; }
    if (fields[9][0]) { parse_date(fields[9], &ok); if (!ok) return; }
    else if (parsed->has_fix) return;
    *valid = true;
}

static void publish_position(const parsed_sentence_t *parsed, uint32_t now) {
    raw_data.status_changed = !state_reported || !raw_data.has_fix || raw_data.is_timeout;
    raw_data.has_fix = true;
    raw_data.is_timeout = false;
    raw_data.new_data = true;
    raw_data.timestamp_ms = now;
    raw_data.utc_time_ms = parsed->utc_ms;
    raw_data.latitude_e6 = parsed->latitude_e6;
    raw_data.longitude_e6 = parsed->longitude_e6;
    raw_data.satellites = parsed->satellites;
    raw_data.hdop_x100 = parsed->hdop_x100;
    state_reported = true;
    epoch_published = true;
    pending_rmc = false;
    ++stats.valid_positions;
}

static void publish_no_fix(const parsed_sentence_t *parsed, uint32_t now) {
    raw_data.status_changed = !state_reported || raw_data.has_fix || raw_data.is_timeout;
    raw_data.has_fix = false;
    raw_data.is_timeout = false;
    raw_data.new_data = false;
    if (raw_data.status_changed) raw_data.timestamp_ms = now;
    raw_data.utc_time_ms = parsed->utc_ms;
    raw_data.satellites = parsed->satellites;
    raw_data.hdop_x100 = parsed->hdop_x100;
    /* Last valid coordinates intentionally retained; never use if !has_fix. */
    state_reported = true;
}

static void accept_sentence(const parsed_sentence_t *parsed, uint32_t now) {
    last_valid_ms = now;
    if (parsed->is_gga) ++stats.gga_accepted;
    else ++stats.rmc_accepted;

    if (parsed->utc_ms != GPS_UTC_UNKNOWN && (!epoch_active || parsed->utc_ms != epoch_utc_ms)) {
        if (pending_rmc) ++stats.dropped_pending_positions;
        reset_epoch();
        epoch_active = true;
        epoch_utc_ms = parsed->utc_ms;
    }
    if (!parsed->has_fix) {
        ++stats.no_fix_sentences;
        pending_rmc = false;
        if (epoch_active) epoch_no_fix = true;
        publish_no_fix(parsed, now);
        return;
    }
    if (epoch_no_fix) { ++stats.duplicate_positions; return; }
    if (epoch_published) {
        ++stats.duplicate_positions;
        /* Enrich a previously published RMC sample without emitting a new point. */
        if (parsed->is_gga && raw_data.has_fix && raw_data.utc_time_ms == parsed->utc_ms) {
            raw_data.satellites = parsed->satellites;
            raw_data.hdop_x100 = parsed->hdop_x100;
        }
        return;
    }
    if (parsed->is_gga) publish_position(parsed, now);
    else if (!pending_rmc) {
        pending_sentence = *parsed;
        pending_since_ms = now;
        pending_rmc = true;
    } else ++stats.duplicate_positions;
}

static void parse_line(uint32_t now) {
    char *star, *cursor, *fields[MAX_FIELDS];
    uint8_t checksum = 0, high, low, field_count;
    bool ok, high_valid, low_valid;
    parsed_sentence_t parsed;
    line_buffer[line_length] = '\0';
    if (line_buffer[0] != '$') { ++stats.malformed_sentences; return; }
    star = strchr(line_buffer + 1, '*');
    if (!star || strlen(star + 1) != 2U) { ++stats.malformed_sentences; return; }
    hex_value(star[1], &high, &high_valid);
    hex_value(star[2], &low, &low_valid);
    if (!high_valid || !low_valid) { ++stats.checksum_errors; return; }
    for (cursor = line_buffer + 1; cursor < star; ++cursor) checksum ^= (uint8_t)*cursor;
    if (checksum != (uint8_t)((high << 4U) | low)) { ++stats.checksum_errors; return; }
    *star = '\0';
    /* Standard talker IDs have two uppercase letters, e.g. GP, GN, GL. */
    if (star - (line_buffer + 1) < 5 || line_buffer[1] < 'A' || line_buffer[1] > 'Z' ||
        line_buffer[2] < 'A' || line_buffer[2] > 'Z' || line_buffer[6] != ',') {
        ++stats.unsupported_sentences;
        return;
    }
    if (strncmp(line_buffer + 3, "GGA", 3U) != 0 && strncmp(line_buffer + 3, "RMC", 3U) != 0) {
        ++stats.unsupported_sentences;
        return;
    }
    memset(&parsed, 0, sizeof(parsed));
    parsed.utc_ms = GPS_UTC_UNKNOWN;
    parsed.satellites = GPS_SATELLITES_UNKNOWN;
    parsed.hdop_x100 = GPS_HDOP_UNKNOWN;
    parsed.is_gga = strncmp(line_buffer + 3, "GGA", 3U) == 0;
    split_fields(line_buffer + 1, fields, &field_count, &ok);
    if (!ok) { ++stats.malformed_sentences; return; }
    if (parsed.is_gga) parse_gga(fields, field_count, &parsed, &ok);
    else parse_rmc(fields, field_count, &parsed, &ok);
    if (!ok) { ++stats.malformed_sentences; return; }
    accept_sentence(&parsed, now);
}

static void process_byte(uint8_t received_byte, uint32_t now) {
    if (received_byte == '$') {
        if (collecting_line) ++stats.malformed_sentences;
        line_length = 0;
        saw_cr = false;
        collecting_line = true;
        line_buffer[line_length++] = '$';
        return;
    }
    if (!collecting_line) return;
    if (received_byte == '\n') {
        parse_line(now);
        reset_line();
        return;
    }
    if (saw_cr) { ++stats.malformed_sentences; reset_line(); return; }
    if (received_byte == '\r') { saw_cr = true; return; }
    if (received_byte < 32U || received_byte > 126U) { ++stats.malformed_sentences; reset_line(); return; }
    if (line_length >= GPS_LINE_SIZE - 1U) { ++stats.line_overflows; reset_line(); return; }
    line_buffer[line_length++] = (char)received_byte;
}

void gps_init(void) {
    ring_head = ring_tail = 0;
    reset_line();
    reset_epoch();
    memset(&raw_data, 0, sizeof(raw_data));
    memset(&stats, 0, sizeof(stats));
    raw_data.utc_time_ms = GPS_UTC_UNKNOWN;
    raw_data.hdop_x100 = GPS_HDOP_UNKNOWN;
    raw_data.satellites = GPS_SATELLITES_UNKNOWN;
    clock_started = state_reported = false;
    last_valid_ms = 0;
    pending_since_ms = 0;
}

void gps_feed_byte(uint8_t received_byte) {
    uint8_t next = (uint8_t)((ring_head + 1U) & RING_MASK);
    ++stats.bytes_received;
    if (next == ring_tail) {
        ++stats.ring_overflows;
        ring_head = ring_tail = 0;
        reset_line();
        if (received_byte != '$') return;
        next = 1U;
    }
    ring_buffer[ring_head] = received_byte;
    ring_head = next;
}

void gps_notify_uart_overflow(void) {
    ++stats.uart_overflows;
    ring_head = ring_tail = 0;
    reset_line();
}

void gps_process(uint32_t current_time_ms) {
    if (!clock_started) { clock_started = true; last_valid_ms = current_time_ms; }
    if (raw_data.new_data || raw_data.status_changed) return;
    while (ring_tail != ring_head) {
        uint8_t received_byte = ring_buffer[ring_tail];
        ring_tail = (uint8_t)((ring_tail + 1U) & RING_MASK);
        process_byte(received_byte, current_time_ms);
        if (raw_data.new_data || raw_data.status_changed) return;
    }
    if (!raw_data.is_timeout && (uint32_t)(current_time_ms - last_valid_ms) >= GPS_TIMEOUT_MS) {
        if (collecting_line) ++stats.malformed_sentences;
        reset_line();
        reset_epoch();
        raw_data.has_fix = false;
        raw_data.is_timeout = true;
        raw_data.status_changed = true;
        raw_data.new_data = false;
        raw_data.timestamp_ms = current_time_ms;
        raw_data.utc_time_ms = GPS_UTC_UNKNOWN;
        raw_data.satellites = GPS_SATELLITES_UNKNOWN;
        raw_data.hdop_x100 = GPS_HDOP_UNKNOWN;
        state_reported = true;
        ++stats.timeouts;
        return;
    }
    if (pending_rmc && (uint32_t)(current_time_ms - pending_since_ms) >= GPS_RMC_WAIT_MS) {
        publish_position(&pending_sentence, current_time_ms);
    }
}

void gps_get_data(gps_raw_t *output) {
    if (!output) return;
    *output = raw_data;
    raw_data.new_data = false;
    raw_data.status_changed = false;
}

void gps_get_stats(gps_stats_t *output) {
    if (output) *output = stats;
}
