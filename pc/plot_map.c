/* Pemakaian: plot_map log.csv peta.svg [area 1-10] */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "geofence.h"
#include "log_row.h"

#define WIDTH  900.0
#define HEIGHT 900.0
#define PAD    60.0

typedef struct {
    int32_t min_lat, max_lat, min_lon, max_lon;
    double scale;
} view_t;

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

static void extend(view_t *v, int32_t lat, int32_t lon)
{
    if (lat < v->min_lat) v->min_lat = lat;
    if (lat > v->max_lat) v->max_lat = lat;
    if (lon < v->min_lon) v->min_lon = lon;
    if (lon > v->max_lon) v->max_lon = lon;
}

static void project(const view_t *v, int32_t lat, int32_t lon, double *x, double *y)
{
    *x = PAD + (double)(lon - v->min_lon) * (double)GEO_M_PER_E6_LON * v->scale;
    *y = PAD + (double)(v->max_lat - lat) * (double)GEO_M_PER_E6_LAT * v->scale;
}

static void draw_track(FILE *in, FILE *svg, const view_t *v, bool filtered)
{
    log_row_t r;
    double x, y;
    rewind(in);
    fprintf(svg, "<polyline fill='none' stroke='%s' stroke-width='%s' points='",
            filtered ? "blue" : "gray", filtered ? "2" : "1");
    while (read_next_row(in, &r)) {
        if (filtered) {
            if (!r.has_filtered || !r.filter_valid) continue;
            project(v, r.filtered_latitude_e6, r.filtered_longitude_e6, &x, &y);
        } else {
            if (!r.has_raw || r.fix_status != FIX_VALID) continue;
            project(v, r.raw_latitude_e6, r.raw_longitude_e6, &x, &y);
        }
        fprintf(svg, "%.1f,%.1f ", x, y);
    }
    fprintf(svg, "'/>\n");
}

int main(int argc, char **argv)
{
    view_t v = { 90000000L, -90000000L, 180000000L, -180000000L, 1.0 };
    char name[GEO_NAME_LEN];
    uint8_t area, count, i;
    geo_point_t p;
    log_row_t r;
    double x, y, sx, sy;
    FILE *in, *svg;

    if (argc < 3) {
        printf("Cara pakai: %s log.csv peta.svg [area 1-10]\n", argv[0]);
        return 1;
    }
    area = (uint8_t)(argc > 3 ? atoi(argv[3]) : 1);
    if (area < 1U || area > GEO_AREA_COUNT) {
        printf("Area harus 1-10.\n");
        return 1;
    }
    in = fopen(argv[1], "r");
    if (in == NULL) {
        printf("Gagal membuka file log.\n");
        return 1;
    }
    svg = fopen(argv[2], "w");
    if (svg == NULL) {
        printf("Gagal membuat file peta.\n");
        fclose(in);
        return 1;
    }

    geofence_get_info(area, name, &count);
    for (i = 0; i < count; i++) {
        geofence_get_vertex(area, i, &p);
        extend(&v, p.lat_e6, p.lon_e6);
    }
    while (read_next_row(in, &r)) {
        if (r.has_raw && r.fix_status == FIX_VALID) {
            extend(&v, r.raw_latitude_e6, r.raw_longitude_e6);
        }
        if (r.has_filtered && r.filter_valid) {
            extend(&v, r.filtered_latitude_e6, r.filtered_longitude_e6);
        }
    }
    sx = (WIDTH - 2.0 * PAD) / ((double)(v.max_lon - v.min_lon) * (double)GEO_M_PER_E6_LON);
    sy = (HEIGHT - 2.0 * PAD) / ((double)(v.max_lat - v.min_lat) * (double)GEO_M_PER_E6_LAT);
    v.scale = sx < sy ? sx : sy;

    fprintf(svg, "<svg xmlns='http://www.w3.org/2000/svg' width='900' height='900'>\n"
                 "<rect width='100%%' height='100%%' fill='white'/>\n"
                 "<text x='20' y='25'>Peta lintasan - %s</text>\n"
                 "<text x='20' y='45'>Hijau: batas | Abu: mentah | Biru: terfilter | "
                 "Oranye: peringatan | Merah: darurat</text>\n", name);
    fprintf(svg, "<polygon fill='#e8f5e9' stroke='green' stroke-width='2' points='");
    for (i = 0; i < count; i++) {
        geofence_get_vertex(area, i, &p);
        project(&v, p.lat_e6, p.lon_e6, &x, &y);
        fprintf(svg, "%.1f,%.1f ", x, y);
    }
    fprintf(svg, "'/>\n");
    draw_track(in, svg, &v, false);
    draw_track(in, svg, &v, true);

    rewind(in);
    while (read_next_row(in, &r)) {
        if (!r.has_filtered || !r.filter_valid || !r.warning) continue;
        project(&v, r.filtered_latitude_e6, r.filtered_longitude_e6, &x, &y);
        fprintf(svg, "<circle cx='%.1f' cy='%.1f' r='4' fill='%s'/>\n",
                x, y, r.emergency ? "red" : "orange");
    }
    fprintf(svg, "<line x1='20' y1='875' x2='%.1f' y2='875' stroke='black' stroke-width='3'/>\n"
                 "<text x='20' y='865'>50 m</text>\n</svg>\n", 20.0 + 50.0 * v.scale);
    fclose(in);
    fclose(svg);
    printf("Peta tersimpan di %s\n", argv[2]);
    return 0;
}