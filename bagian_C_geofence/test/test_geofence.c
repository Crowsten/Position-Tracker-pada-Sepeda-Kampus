#include <stdio.h>
#include <stdlib.h>
#include "geofence.h"
#include "menu.h"

static int failures = 0;

static void check(const char *name, bool passed)
{
    printf("[%s] %s\n", passed ? "LULUS" : "GAGAL", name);
    if (!passed) failures++;
}

static void silent(char c) { (void)c; }

static void feed(menu_t *m, geofence_t *f, const char *text)
{
    while (*text != '\0') menu_feed(m, *text++, f, silent);
}

/* Feed n samples, one per second */
static void run(geofence_t *f, int32_t lat, bool valid, int n, uint32_t *t, geo_status_t *s)
{
    gps_filtered_t pos = {0};
    pos.lat_e6 = lat;
    pos.lon_e6 = 107610200L;
    pos.valid = valid;
    while (n-- > 0) { *t += 1000; geofence_update(f, &pos, *t, s); }
}

int main(void)
{
    const int32_t IN = -6890000L, OUT = -6894000L, EDGE = -6893270L;
    geofence_t f;
    geo_status_t s;
    menu_t m;
    uint32_t t = 0;
    bool inside, spans_ok = true;
    float d;
    uint8_t a, i, count;
    char name[GEO_NAME_LEN];
    geo_point_t p, first;

    for (a = 1; a <= GEO_AREA_COUNT; a++) {
        geofence_get_info(a, name, &count);
        geofence_get_vertex(a, 0, &first);
        for (i = 1; i < count; i++) {
            geofence_get_vertex(a, i, &p);
            if (labs(p.lat_e6 - first.lat_e6) > GEO_MAX_SPAN_E6 ||
                labs(p.lon_e6 - first.lon_e6) > GEO_MAX_SPAN_E6) spans_ok = false;
        }
        if (count < 3) spans_ok = false;
    }
    check("semua poligon valid dan bebas overflow", spans_ok);

    geofence_locate(1, IN, 107610200L, &inside, &d);
    check("titik di dalam", inside);
    geofence_locate(1, OUT, 107610200L, &inside, &d);
    check("titik di luar (jarak sekitar 83 m)", !inside && d > 75 && d < 90);
    geofence_locate(1, IN, 0, &inside, &d);
    check("titik sangat jauh di barat", !inside);

    geofence_init(&f);
    run(&f, IN, true, 3, &t, &s);
    check("konfirmasi di dalam", s.state == GEO_INSIDE && !s.warning);
    run(&f, OUT, true, GEO_CONFIRM_OUT - 1, &t, &s);
    run(&f, IN, true, 1, &t, &s);
    check("lompatan singkat tidak memicu peringatan", !s.warning);
    run(&f, EDGE, true, 20, &t, &s);
    check("derau di tepi batas diabaikan", !s.warning);
    run(&f, OUT, true, GEO_CONFIRM_OUT, &t, &s);
    check("peringatan setelah 5 sampel di luar", s.warning && !s.emergency);
    run(&f, OUT, false, 10, &t, &s);
    check("darurat tetap terpicu walau fix hilang", s.warning && s.emergency);
    run(&f, IN, true, GEO_CONFIRM_IN, &t, &s);
    check("pulih setelah kembali", !s.warning && !s.emergency);

    menu_init(&m);
    feed(&m, &f, "5\r\n");
    check("pilih area 5", f.status.area_id == 5);
    feed(&m, &f, "0\n11\nabc\n-3\n123456789012\n\n");
    check("input tidak valid ditolak", f.status.area_id == 5);
    feed(&m, &f, " 10 \n");
    check("pilih area 10 dengan spasi", f.status.area_id == 10);

    printf("Jumlah gagal: %d\n", failures);
    return failures != 0;
}
