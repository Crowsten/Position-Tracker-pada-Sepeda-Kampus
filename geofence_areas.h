/* Polygon data. Include ONLY from geofence.c.
   Format: { latitude x 1e6, longitude x 1e6 }, vertices in order around the area. */
#ifndef GEOFENCE_AREAS_H
#define GEOFENCE_AREAS_H
#include "geofence.h"
#include "platform.h"

/* Grid ITB 4 baris (Utara -> Selatan) x 2 kolom (Barat -> Timur) */
static const geo_point_t AREA_01[] PROGMEM = {
    { -6887869, 107608276 },
    { -6887869, 107610502 },
    { -6888964, 107610502 },
    { -6888964, 107608276 },
};
static const geo_point_t AREA_02[] PROGMEM = {
    { -6887869, 107610502 },
    { -6887869, 107612766 },
    { -6888964, 107612766 },
    { -6888964, 107610502 },
};
static const geo_point_t AREA_03[] PROGMEM = {
    { -6888964, 107608276 },
    { -6888964, 107610502 },
    { -6890306, 107610502 },
    { -6890306, 107608276 },
};
static const geo_point_t AREA_04[] PROGMEM = {
    { -6888964, 107610502 },
    { -6888964, 107612766 },
    { -6890306, 107612766 },
    { -6890306, 107610502 },
};
static const geo_point_t AREA_05[] PROGMEM = {
    { -6890306, 107608276 },
    { -6890306, 107610502 },
    { -6891741, 107610502 },
    { -6891741, 107608276 },
};
static const geo_point_t AREA_06[] PROGMEM = {
    { -6890306, 107610502 },
    { -6890306, 107612766 },
    { -6891741, 107612766 },
    { -6891741, 107610502 },
};
static const geo_point_t AREA_07[] PROGMEM = {
    { -6891741, 107608276 },
    { -6891741, 107610502 },
    { -6893336, 107610502 },
    { -6893336, 107608276 },
};
static const geo_point_t AREA_08[] PROGMEM = {
    { -6891741, 107610502 },
    { -6891741, 107612766 },
    { -6893336, 107612766 },
    { -6893336, 107610502 },
};

/* Test Case 1 */
static const geo_point_t AREA_09[] PROGMEM = {
    { -6889840, 107610398 },
    { -6889840, 107611633 },
    { -6891059, 107611633 },
    { -6891059, 107610398 },
};

/* Test Case 2 */
static const geo_point_t AREA_10[] PROGMEM = {
    { -6888657, 107608933 },
    { -6888657, 107610339 },
    { -6889967, 107610339 },
    { -6889967, 107608933 },
};

typedef struct {
    char name[GEO_NAME_LEN];
    const geo_point_t *points;
    uint8_t count;
} geo_area_t;

#define AREA_ENTRY(name, array) { name, array, sizeof(array) / sizeof((array)[0]) }

static const geo_area_t GEO_AREAS[GEO_AREA_COUNT] PROGMEM = {
    AREA_ENTRY("ITB Utara-Barat", AREA_01),
    AREA_ENTRY("ITB Utara-Timur", AREA_02),
    AREA_ENTRY("ITB Tengah-U-Barat", AREA_03),
    AREA_ENTRY("ITB Tengah-U-Timur", AREA_04),
    AREA_ENTRY("ITB Tengah-S-Barat", AREA_05),
    AREA_ENTRY("ITB Tengah-S-Timur", AREA_06),
    AREA_ENTRY("ITB Selatan-Barat", AREA_07),
    AREA_ENTRY("ITB Selatan-Timur", AREA_08),
    AREA_ENTRY("Test Case 1", AREA_09),
    AREA_ENTRY("Test Case 2", AREA_10),
};
#endif