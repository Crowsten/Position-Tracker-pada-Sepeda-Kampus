#ifndef GEOFENCE_H
#define GEOFENCE_H

#include "types.h"
#include "config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Antarmuka utama terhubung ke pipeline scheduler (B -> C -> Logger) */
void geofence_init(void);
void geofence_set_area(uint8_t area_id, bool *ok);
void geofence_update(const gps_raw_t *raw);
void geofence_get_status(geo_status_t *output);

/* Fungsi stateful & helper murni untuk pengujian unit dan plot PC */
void geofence_init_state(geofence_t *fence);
void geofence_set_area_state(geofence_t *fence, uint8_t area_id, bool *ok);
void geofence_update_state(geofence_t *fence, int32_t lat_e6, int32_t lon_e6,
                           bool valid, uint32_t now_ms, geo_status_t *out);
void geofence_locate(uint8_t area_id, int32_t lat_e6, int32_t lon_e6,
                     bool *inside, float *distance_m);
void geofence_get_info(uint8_t area_id, char name[GEO_NAME_LEN], uint8_t *count);
void geofence_get_vertex(uint8_t area_id, uint8_t index, geo_point_t *point);

#ifdef __cplusplus
}
#endif

#endif