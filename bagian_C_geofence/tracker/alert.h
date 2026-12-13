/* Defined interface to the warning and emergency subsystems */
#ifndef ALERT_H
#define ALERT_H
#include "geofence.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    ALERT_WARNING_ON, ALERT_WARNING_OFF,
    ALERT_EMERGENCY_ON, ALERT_EMERGENCY_OFF
} alert_event_t;

typedef void (*alert_handler_t)(alert_event_t event, const geo_status_t *status);

typedef struct {
    alert_handler_t handler;
    bool warning;
    bool emergency;
} alert_t;

void alert_init(alert_t *alert, alert_handler_t handler);
/* Calls the handler only when warning or emergency changes */
void alert_dispatch(alert_t *alert, const geo_status_t *status);

#ifdef __cplusplus
}
#endif
#endif
