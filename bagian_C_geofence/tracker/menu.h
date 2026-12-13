/* Non-blocking terminal menu: one character per call, never waits */
#ifndef MENU_H
#define MENU_H
#include "geofence.h"

#ifdef __cplusplus
extern "C" {
#endif

#define MENU_BUFFER_LEN 8

typedef void (*text_out_t)(char c);

typedef struct {
    char    buffer[MENU_BUFFER_LEN];
    uint8_t length;
    bool    overflow;
} menu_t;

void menu_init(menu_t *menu);
void menu_print(text_out_t out);
void menu_feed(menu_t *menu, char c, geofence_t *fence, text_out_t out);

#ifdef __cplusplus
}
#endif
#endif
