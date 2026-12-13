/* Parameters of the geofence module (owner: Anggota C). */
#ifndef CONFIG_H
#define CONFIG_H

#define GEO_AREA_COUNT        10
#define GEO_DEFAULT_AREA      1
#define GEO_NAME_LEN          20

/* Metres per 1e-6 degree at latitude -6.89 (111320 m per degree x cos) */
#define GEO_M_PER_E6_LAT      0.11132f
#define GEO_M_PER_E6_LON      0.11052f

/* Dead band around the boundary: about 2 x 2.5 m CEP (u-blox NEO-6M) */
#define GEO_MARGIN_M          5.0f
/* Consecutive 1 Hz samples needed to confirm a transition */
#define GEO_CONFIRM_OUT       5
#define GEO_CONFIRM_IN        3
/* Time outside (after warning) before emergency is triggered */
#define GEO_EMERGENCY_MS      10000UL

/* Largest polygon extent that keeps int32 ray casting free of overflow:
   40000 x 40000 = 1.6e9 < 2147483647 (about 4.4 km) */
#define GEO_MAX_SPAN_E6       40000L
#endif
