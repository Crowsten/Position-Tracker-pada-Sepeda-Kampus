#ifndef FILTER_H
#define FILTER_H

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void filter_init(void);
void filter_update(const gps_raw_t *raw);
void filter_get_result(filter_t *output);

#ifdef __cplusplus
}
#endif

#endif