#ifndef GEOFENCE_H
#define GEOFENCE_H
#include "filter.h"
#include "config.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    int32_t lat_e6;
    int32_t lon_e6;
} geo_point_t;

typedef enum { GEO_UNKNOWN = 0, GEO_INSIDE, GEO_OUTSIDE } geo_state_t;

/* Output of this module, consumed by logger and alert */
typedef struct {
    uint8_t area_id;     /* 1..GEO_AREA_COUNT */
    uint8_t state;       /* geo_state_t, confirmed */
    bool    warning;
    bool    emergency;
    float   distance_m;  /* to boundary at last valid sample, -1 if none */
} geo_status_t;

/* Internal state; owned by the caller, no dynamic memory */
typedef struct {
    geo_status_t status;
    uint8_t      out_count;
    uint8_t      in_count;
    uint32_t     outside_since_ms;
} geofence_t;

void geofence_init(geofence_t *fence);
void geofence_set_area(geofence_t *fence, uint8_t area_id, bool *ok);
void geofence_update(geofence_t *fence, const gps_filtered_t *pos,
                     uint32_t now_ms, geo_status_t *out);

/* Pure helpers (also used by tests and the PC plotter) */
void geofence_locate(uint8_t area_id, int32_t lat_e6, int32_t lon_e6,
                     bool *inside, float *distance_m);
void geofence_get_info(uint8_t area_id, char name[GEO_NAME_LEN], uint8_t *count);
void geofence_get_vertex(uint8_t area_id, uint8_t index, geo_point_t *point);

#ifdef __cplusplus
}
#endif
#endif
