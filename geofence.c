#include <math.h>
#include <string.h>
#include "geofence.h"
#include "geofence_areas.h"
#include "filter.h"

static geofence_t active_fence;

static void load_area(uint8_t area_id, geo_area_t *area)
{
    memcpy_P(area, &GEO_AREAS[area_id - 1U], sizeof(*area));
}

static void load_point(const geo_point_t *src, geo_point_t *dst)
{
    dst->lat_e6 = (int32_t)pgm_read_dword(&src->lat_e6);
    dst->lon_e6 = (int32_t)pgm_read_dword(&src->lon_e6);
}

void geofence_get_info(uint8_t area_id, char name[GEO_NAME_LEN], uint8_t *count)
{
    geo_area_t area;
    if (area_id < 1U || area_id > GEO_AREA_COUNT || name == 0 || count == 0) {
        return;
    }
    load_area(area_id, &area);
    memcpy(name, area.name, GEO_NAME_LEN);
    *count = area.count;
}

void geofence_get_vertex(uint8_t area_id, uint8_t index, geo_point_t *point)
{
    geo_area_t area;
    if (area_id < 1U || area_id > GEO_AREA_COUNT || point == 0) {
        return;
    }
    load_area(area_id, &area);
    if (index >= area.count) {
        return;
    }
    load_point(&area.points[index], point);
}

static void segment_distance_sq(const geo_point_t *p, const geo_point_t *a,
                                const geo_point_t *b, float *dist_sq)
{
    float ax = (float)(a->lon_e6 - p->lon_e6) * GEO_M_PER_E6_LON;
    float ay = (float)(a->lat_e6 - p->lat_e6) * GEO_M_PER_E6_LAT;
    float dx = (float)(b->lon_e6 - a->lon_e6) * GEO_M_PER_E6_LON;
    float dy = (float)(b->lat_e6 - a->lat_e6) * GEO_M_PER_E6_LAT;
    float len_sq = dx * dx + dy * dy;
    float t = 0.0f;

    if (len_sq > 0.0f) {
        t = -(ax * dx + ay * dy) / len_sq;
        if (t < 0.0f) t = 0.0f;
        if (t > 1.0f) t = 1.0f;
    }
    ax += t * dx;
    ay += t * dy;
    *dist_sq = ax * ax + ay * ay;
}

void geofence_locate(uint8_t area_id, int32_t lat_e6, int32_t lon_e6,
                     bool *inside, float *distance_m)
{
    geo_area_t area;
    geo_point_t p = { lat_e6, lon_e6 };
    geo_point_t a, b;
    float best = -1.0f, d;
    bool odd = false;
    uint8_t i;

    if (inside == 0 || distance_m == 0) {
        return;
    }
    if (area_id < 1U || area_id > GEO_AREA_COUNT) {
        *inside = false;
        *distance_m = -1.0f;
        return;
    }

    load_area(area_id, &area);
    load_point(&area.points[area.count - 1U], &a);

    for (i = 0; i < area.count; i++, a = b) {
        load_point(&area.points[i], &b);

        segment_distance_sq(&p, &a, &b, &d);
        if (best < 0.0f || d < best) best = d;

        if ((a.lat_e6 > p.lat_e6) != (b.lat_e6 > p.lat_e6)) {
            if (p.lon_e6 < a.lon_e6 && p.lon_e6 < b.lon_e6) {
                odd = !odd;
            } else if (p.lon_e6 <= a.lon_e6 || p.lon_e6 <= b.lon_e6) {
                int32_t dy = b.lat_e6 - a.lat_e6;
                int32_t lhs = (b.lon_e6 - a.lon_e6) * (p.lat_e6 - a.lat_e6);
                int32_t rhs = (p.lon_e6 - a.lon_e6) * dy;
                if ((dy > 0) ? (lhs > rhs) : (lhs < rhs)) odd = !odd;
            }
        }
    }

    *inside = odd;
    *distance_m = sqrtf(best);
}

static void reset_state(geofence_t *fence, uint8_t area_id)
{
    memset(fence, 0, sizeof(*fence));
    fence->status.area_id = area_id;
    fence->status.state = GEO_UNKNOWN;
    fence->status.distance_m = -1.0f;
}

void geofence_init_state(geofence_t *fence)
{
    if (fence != 0) {
        reset_state(fence, GEO_DEFAULT_AREA);
    }
}

void geofence_set_area_state(geofence_t *fence, uint8_t area_id, bool *ok)
{
    bool valid_id = (area_id >= 1U && area_id <= GEO_AREA_COUNT);
    if (ok != 0) {
        *ok = valid_id;
    }
    if (fence != 0 && valid_id && area_id != fence->status.area_id) {
        reset_state(fence, area_id);
    }
}

void geofence_update_state(geofence_t *fence, int32_t lat_e6, int32_t lon_e6,
                           bool valid, uint32_t now_ms, geo_status_t *out)
{
    geo_status_t *s;
    bool inside;

    if (fence == 0) {
        return;
    }
    s = &fence->status;

    if (valid) {
        geofence_locate(s->area_id, lat_e6, lon_e6, &inside, &s->distance_m);

        if (s->distance_m <= GEO_MARGIN_M) {
            fence->in_count = 0;
            fence->out_count = 0;
        } else if (inside) {
            fence->out_count = 0;
            if (fence->in_count < GEO_CONFIRM_IN) fence->in_count++;
            if (fence->in_count >= GEO_CONFIRM_IN) {
                s->state = GEO_INSIDE;
                s->warning = false;
                s->emergency = false;
            }
        } else {
            fence->in_count = 0;
            if (fence->out_count < GEO_CONFIRM_OUT) fence->out_count++;
            if (fence->out_count >= GEO_CONFIRM_OUT && s->state != GEO_OUTSIDE) {
                s->state = GEO_OUTSIDE;
                s->warning = true;
                fence->outside_since_ms = now_ms;
            }
        }
    } else {
        fence->in_count = 0;
        fence->out_count = 0;
    }

    if (s->state == GEO_OUTSIDE &&
        (uint32_t)(now_ms - fence->outside_since_ms) >= GEO_EMERGENCY_MS) {
        s->emergency = true;
    }

    if (out != 0) {
        *out = *s;
    }
}

void geofence_init(void)
{
    geofence_init_state(&active_fence);
}

void geofence_set_area(uint8_t area_id, bool *ok)
{
    geofence_set_area_state(&active_fence, area_id, ok);
}

void geofence_update(const gps_raw_t *raw)
{
    filter_t filtered;
    bool pos_valid;

    if (raw == 0) {
        return;
    }

    filter_get_result(&filtered);
    pos_valid = (filtered.valid != 0U) && raw->has_fix && !raw->is_timeout;

    geofence_update_state(&active_fence,
                          filtered.latitude_filtered,
                          filtered.longitude_filtered,
                          pos_valid,
                          raw->timestamp_ms,
                          0);
}

void geofence_get_status(geo_status_t *output)
{
    if (output != 0) {
        *output = active_fence.status;
    }
}