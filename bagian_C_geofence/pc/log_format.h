/* Assumed CSV from Anggota B's logger:
   time_ms,raw_lat,raw_lon,filt_lat,filt_lon,fix,area,state,warning,emergency */
#ifndef LOG_FORMAT_H
#define LOG_FORMAT_H
#include <stdbool.h>
#include <stdio.h>

typedef struct {
    unsigned long time_ms;
    long raw_lat, raw_lon, lat, lon;
    int fix, area, state, warning, emergency;
} log_row_t;

/* Skips headers, '#' messages and broken or truncated lines */
static void read_row(FILE *file, log_row_t *r, bool *ok)
{
    char line[160];
    *ok = false;
    while (!*ok && fgets(line, sizeof(line), file) != NULL) {
        *ok = sscanf(line, "%lu,%ld,%ld,%ld,%ld,%d,%d,%d,%d,%d",
                     &r->time_ms, &r->raw_lat, &r->raw_lon, &r->lat, &r->lon,
                     &r->fix, &r->area, &r->state, &r->warning, &r->emergency) == 10;
    }
}
#endif
