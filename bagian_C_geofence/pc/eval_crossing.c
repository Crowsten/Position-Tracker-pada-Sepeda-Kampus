/* Uji 2. Usage: eval_crossing log.csv [crossing_time_ms]
   Without a time, the walk is assumed to stay inside (false warning test). */
#include <stdlib.h>
#include "log_format.h"

int main(int argc, char **argv)
{
    log_row_t r;
    bool ok, was_warning = false, was_emergency = false;
    unsigned long crossing, warning_at = 0, emergency_at = 0;
    bool got_warning = false, got_emergency = false;
    int false_warnings = 0;
    FILE *in;

    if (argc < 2) { printf("Cara pakai: %s log.csv [waktu_melintas_ms]\n", argv[0]); return 1; }
    in = fopen(argv[1], "r");
    if (in == NULL) { printf("Gagal membuka file log.\n"); return 1; }
    crossing = argc > 2 ? strtoul(argv[2], NULL, 10) : (unsigned long)-1;

    for (read_row(in, &r, &ok); ok; read_row(in, &r, &ok)) {
        if (r.warning && !was_warning) {
            if (r.time_ms < crossing) false_warnings++;
            else if (!got_warning) { got_warning = true; warning_at = r.time_ms; }
        }
        if (r.emergency && !was_emergency && r.time_ms >= crossing && !got_emergency) {
            got_emergency = true;
            emergency_at = r.time_ms;
        }
        was_warning = r.warning;
        was_emergency = r.emergency;
    }
    fclose(in);
    printf("Jumlah peringatan palsu : %d\n", false_warnings);
    if (argc > 2 && got_warning) printf("Keterlambatan peringatan: %.1f detik\n", (warning_at - crossing) / 1000.0);
    if (argc > 2 && !got_warning) printf("Peringatan tidak muncul setelah melintas.\n");
    if (got_emergency) printf("Keterlambatan darurat   : %.1f detik\n", (emergency_at - crossing) / 1000.0);
    return 0;
}
