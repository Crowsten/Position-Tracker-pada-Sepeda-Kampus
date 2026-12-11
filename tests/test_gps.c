/* Host-side deterministic tests. Prepared, not executed yet. */
#include "gps.h"
#include "scheduler.h"
#include "config.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static const char *valid_gga = "GPGGA,120000.00,0653.4560,S,10736.6000,E,1,08,0.9,750.0,M,0.0,M,,";
static const char *valid_rmc = "GPRMC,120000.00,A,0653.4560,S,10736.6000,E,0.0,0.0,101226,,,A";
static const char *no_fix_gga = "GPGGA,120001.00,,,,,0,00,99.99,,,,,,";

static void feed_text(const char *text) {
    while (*text) gps_feed_byte((uint8_t)*text++);
}

static void feed_sentence(const char *body, bool bad_checksum) {
    uint8_t checksum = 0;
    const char *cursor;
    char suffix[6];
    for (cursor = body; *cursor; ++cursor) checksum ^= (uint8_t)*cursor;
    if (bad_checksum) checksum ^= 1U;
    snprintf(suffix, sizeof(suffix), "*%02X\r\n", (unsigned)checksum);
    gps_feed_byte('$');
    feed_text(body);
    feed_text(suffix);
}

static void step(uint32_t now, gps_raw_t *raw) {
    gps_process(now);
    gps_get_data(raw);
}

static void test_valid_gga_and_duplicate(void) {
    gps_raw_t raw;
    gps_stats_t stats;
    gps_init();
    feed_sentence(valid_gga, false);
    step(0, &raw);
    assert(raw.has_fix && raw.new_data && raw.status_changed && !raw.is_timeout);
    assert(raw.latitude_e6 == -6890933 && raw.longitude_e6 == 107610000);
    assert(raw.utc_time_ms == 43200000UL && raw.satellites == 8 && raw.hdop_x100 == 90);
    feed_sentence(valid_rmc, false);
    step(80, &raw);
    assert(raw.has_fix && !raw.new_data && !raw.status_changed);
    gps_get_stats(&stats);
    assert(stats.valid_positions == 1 && stats.duplicate_positions == 1);
    puts("PASS valid GGA and duplicate RMC");
}

static void test_checksum_and_fields(void) {
    gps_raw_t raw;
    gps_stats_t stats;
    gps_init();
    feed_sentence(valid_gga, true);
    step(0, &raw);
    assert(!raw.has_fix && !raw.new_data);
    feed_sentence("GPGGA,120001.00,0660.0000,S,10736.6000,E,1,08,0.9,750.0,M,0.0,M,,", false);
    step(100, &raw);
    assert(!raw.new_data);
    feed_sentence("GPGGA,120001.00,,S,10736.6000,E,1,08,0.9,750.0,M,0.0,M,,", false);
    step(200, &raw);
    assert(!raw.new_data);
    feed_text("$GPGGA,broken");
    step(300, &raw);
    feed_sentence(valid_gga, false);
    step(400, &raw);
    assert(raw.new_data && raw.has_fix);
    gps_get_stats(&stats);
    assert(stats.checksum_errors == 1 && stats.malformed_sentences == 3);
    puts("PASS checksum, field validation, and resynchronization");
}

static void test_no_fix_timeout_recovery(void) {
    gps_raw_t raw;
    gps_init();
    feed_sentence(valid_gga, false);
    step(0, &raw);
    feed_sentence(no_fix_gga, false);
    step(1000, &raw);
    assert(!raw.has_fix && !raw.is_timeout && !raw.new_data && raw.status_changed);
    assert(raw.latitude_e6 == -6890933);
    step(3999, &raw);
    assert(!raw.is_timeout && !raw.status_changed);
    step(4000, &raw);
    assert(raw.is_timeout && !raw.has_fix && raw.status_changed);
    step(4100, &raw);
    assert(raw.is_timeout && !raw.status_changed);
    feed_sentence(valid_gga, false);
    step(5000, &raw);
    assert(raw.has_fix && !raw.is_timeout && raw.new_data && raw.status_changed);
    puts("PASS no-fix, timeout and recovery");
}

static void test_rmc_fallback_and_pairing(void) {
    gps_raw_t raw;
    gps_init();
    feed_sentence(valid_rmc, false);
    step(0, &raw);
    assert(!raw.new_data);
    step(GPS_RMC_WAIT_MS - 1U, &raw);
    assert(!raw.new_data);
    step(GPS_RMC_WAIT_MS, &raw);
    assert(raw.new_data && raw.has_fix && raw.satellites == GPS_SATELLITES_UNKNOWN);
    feed_sentence(valid_gga, false);
    step(400, &raw);
    assert(!raw.new_data && raw.satellites == 8 && raw.hdop_x100 == 90);
    gps_init();
    feed_sentence(valid_rmc, false);
    step(0, &raw);
    feed_sentence(valid_gga, false);
    step(100, &raw);
    assert(raw.new_data && raw.satellites == 8);
    step(300, &raw);
    assert(!raw.new_data);
    puts("PASS RMC fallback and GGA pairing");
}

static void test_overflows(void) {
    gps_raw_t raw;
    gps_stats_t stats;
    unsigned index;
    gps_init();
    gps_feed_byte('$');
    for (index = 0; index < GPS_LINE_SIZE + 5U; ++index) gps_feed_byte('X');
    step(0, &raw);
    for (index = 0; index < GPS_RING_SIZE + 5U; ++index) gps_feed_byte('X');
    step(100, &raw);
    gps_notify_uart_overflow();
    feed_sentence(valid_gga, false);
    step(200, &raw);
    assert(raw.new_data && raw.has_fix);
    gps_get_stats(&stats);
    assert(stats.line_overflows == 1 && stats.ring_overflows == 1 && stats.uart_overflows == 1);
    puts("PASS buffer overflows and recovery");
}

static void test_wraparound_and_midnight(void) {
    gps_raw_t raw;
    uint32_t start = UINT32_MAX - 1000U;
    gps_init();
    feed_sentence("GPGGA,235959.00,0653.4560,S,10736.6000,E,1,08,0.9,750.0,M,0.0,M,,", false);
    step(start, &raw);
    assert(raw.new_data && raw.utc_time_ms == 86399000UL);
    feed_sentence("GPGGA,000000.00,0653.4560,S,10736.6000,E,1,08,0.9,750.0,M,0.0,M,,", false);
    step(start + 1000U, &raw);
    assert(raw.new_data && raw.utc_time_ms == 0);
    step(start + 4000U, &raw);
    assert(raw.is_timeout && raw.status_changed);
    puts("PASS UTC midnight and millis rollover");
}

static unsigned stage;
static void filter_hook(const gps_raw_t *raw) { assert(raw->new_data && stage == 0); ++stage; }
static void geo_hook(const gps_raw_t *raw) { assert(raw->new_data && stage == 1); ++stage; }
static void logger_hook(const gps_raw_t *raw) { assert(raw->new_data && stage == 2); ++stage; }
static void service_hook(uint32_t now) { (void)now; assert(stage == 3); ++stage; }

static void test_scheduler_order(void) {
    scheduler_hooks_t hooks = {filter_hook, geo_hook, logger_hook, service_hook};
    stage = 0;
    scheduler_init(&hooks);
    feed_sentence(valid_gga, false);
    scheduler_tick(0);
    assert(stage == 4);
    puts("PASS scheduler B -> C -> logger -> service");
}

int main(void) {
    test_valid_gga_and_duplicate();
    test_checksum_and_fields();
    test_no_fix_timeout_recovery();
    test_rmc_fallback_and_pairing();
    test_overflows();
    test_wraparound_and_midnight();
    test_scheduler_order();
    return 0;
}
