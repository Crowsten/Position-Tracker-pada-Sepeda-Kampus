/* Uji 2. Pemakaian: eval_crossing log.csv [waktu_melintas_ms] */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "log_row.h"

static bool read_next_row(FILE *file, log_row_t *row)
{
    char line[256];
    int is_valid = 0;
    while (fgets(line, sizeof(line), file) != NULL) {
        const char *fields = (strncmp(line, "B,", 2) == 0) ? (line + 2) : line;
        log_parse_fields(fields, row, &is_valid);
        if (is_valid) {
            return true;
        }
    }
    return false;
}

int main(int argc, char **argv)
{
    log_row_t r;
    bool was_warning = false, was_emergency = false;
    unsigned long crossing, warning_at = 0, emergency_at = 0;
    bool got_warning = false, got_emergency = false;
    int false_warnings = 0;
    FILE *in;

    if (argc < 2) {
        printf("Cara pakai: %s log.csv [waktu_melintas_ms]\n", argv[0]);
        return 1;
    }
    in = fopen(argv[1], "r");
    if (in == NULL) {
        printf("Gagal membuka file log.\n");
        return 1;
    }
    crossing = argc > 2 ? strtoul(argv[2], NULL, 10) : (unsigned long)-1;

    while (read_next_row(in, &r)) {
        if (r.warning && !was_warning) {
            if ((unsigned long)r.time_ms < crossing) false_warnings++;
            else if (!got_warning) { got_warning = true; warning_at = r.time_ms; }
        }
        if (r.emergency && !was_emergency && (unsigned long)r.time_ms >= crossing && !got_emergency) {
            got_emergency = true;
            emergency_at = r.time_ms;
        }
        was_warning = (r.warning != 0);
        was_emergency = (r.emergency != 0);
    }
    fclose(in);

    printf("Jumlah peringatan palsu : %d\n", false_warnings);
    if (argc > 2 && got_warning) {
        printf("Keterlambatan peringatan: %.1f detik\n", (warning_at - crossing) / 1000.0);
    }
    if (argc > 2 && !got_warning) {
        printf("Peringatan tidak muncul setelah melintas.\n");
    }
    if (got_emergency) {
        printf("Keterlambatan darurat   : %.1f detik\n", (emergency_at - crossing) / 1000.0);
    }
    return 0;
}