/* Polygon data. Include ONLY from geofence.c.
   !!! DATA CONTOH, BUKAN HASIL SURVEI. Ganti sebelum uji lapangan. !!!
   Format: { latitude x 1e6, longitude x 1e6 }, vertices in order around the area. */
#ifndef GEOFENCE_AREAS_H
#define GEOFENCE_AREAS_H
#include "geofence.h"
#include "platform.h"

static const geo_point_t AREA_01[] PROGMEM = {
    { -6887200, 107608600 },
    { -6887300, 107611600 },
    { -6890000, 107611900 },
    { -6893200, 107612000 },
    { -6893300, 107608600 },
    { -6890200, 107608400 },
};
static const geo_point_t AREA_02[] PROGMEM = {
    { -6887200, 107608400 },
    { -6887200, 107609600 },
    { -6889200, 107609600 },
    { -6889200, 107608400 },
};
static const geo_point_t AREA_03[] PROGMEM = {
    { -6887200, 107609600 },
    { -6887200, 107610800 },
    { -6889200, 107610800 },
    { -6889200, 107609600 },
};
static const geo_point_t AREA_04[] PROGMEM = {
    { -6887200, 107610800 },
    { -6887200, 107612000 },
    { -6889200, 107612000 },
    { -6889200, 107610800 },
};
static const geo_point_t AREA_05[] PROGMEM = {
    { -6889200, 107608400 },
    { -6889200, 107609600 },
    { -6891200, 107609600 },
    { -6891200, 107608400 },
};
static const geo_point_t AREA_06[] PROGMEM = {
    { -6889200, 107609600 },
    { -6889200, 107610800 },
    { -6891200, 107610800 },
    { -6891200, 107609600 },
};
static const geo_point_t AREA_07[] PROGMEM = {
    { -6889200, 107610800 },
    { -6889200, 107612000 },
    { -6891200, 107612000 },
    { -6891200, 107610800 },
};
static const geo_point_t AREA_08[] PROGMEM = {
    { -6891200, 107608400 },
    { -6891200, 107609600 },
    { -6893200, 107609600 },
    { -6893200, 107608400 },
};
static const geo_point_t AREA_09[] PROGMEM = {
    { -6891200, 107609600 },
    { -6891200, 107610800 },
    { -6893200, 107610800 },
    { -6893200, 107609600 },
};
static const geo_point_t AREA_10[] PROGMEM = {
    { -6891200, 107610800 },
    { -6891200, 107612000 },
    { -6893200, 107612000 },
    { -6893200, 107610800 },
};

typedef struct {
    char name[GEO_NAME_LEN];
    const geo_point_t *points;
    uint8_t count;
} geo_area_t;

#define AREA_ENTRY(name, array) { name, array, sizeof(array) / sizeof((array)[0]) }

static const geo_area_t GEO_AREAS[GEO_AREA_COUNT] PROGMEM = {
    AREA_ENTRY("Kampus Ganesha", AREA_01),
    AREA_ENTRY("Zona Barat Laut", AREA_02),
    AREA_ENTRY("Zona Utara", AREA_03),
    AREA_ENTRY("Zona Timur Laut", AREA_04),
    AREA_ENTRY("Zona Barat", AREA_05),
    AREA_ENTRY("Zona Tengah", AREA_06),
    AREA_ENTRY("Zona Timur", AREA_07),
    AREA_ENTRY("Zona Barat Daya", AREA_08),
    AREA_ENTRY("Zona Selatan", AREA_09),
    AREA_ENTRY("Zona Tenggara", AREA_10),
};
#endif
