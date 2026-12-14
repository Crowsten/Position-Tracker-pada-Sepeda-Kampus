#include "alert.h"

void alert_init(alert_t *alert, alert_handler_t handler)
{
    alert->handler = handler;
    alert->warning = false;
    alert->emergency = false;
}

void alert_dispatch(alert_t *alert, const geo_status_t *status)
{
    if (status->warning != alert->warning) {
        alert->warning = status->warning;
        alert->handler(status->warning ? ALERT_WARNING_ON : ALERT_WARNING_OFF, status);
    }
    if (status->emergency != alert->emergency) {
        alert->emergency = status->emergency;
        alert->handler(status->emergency ? ALERT_EMERGENCY_ON : ALERT_EMERGENCY_OFF, status);
    }
}
