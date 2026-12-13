#include "menu.h"
#include "platform.h"

/* Every message starts with '#' so the PC logger can skip it */

static void print_flash(text_out_t out, const char *text)
{
    char c;
    while ((c = (char)pgm_read_byte(text++)) != '\0') out(c);
}

static void print_ram(text_out_t out, const char *text)
{
    while (*text != '\0') out(*text++);
}

static void print_number(text_out_t out, uint8_t n)
{
    if (n >= 10) out((char)('0' + n / 10));
    out((char)('0' + n % 10));
}

static void print_area(text_out_t out, uint8_t area_id)
{
    char name[GEO_NAME_LEN];
    uint8_t count;
    geofence_get_info(area_id, name, &count);
    print_number(out, area_id);
    print_flash(out, PSTR(". "));
    print_ram(out, name);
    out('\n');
}

void menu_init(menu_t *menu)
{
    menu->length = 0;
    menu->overflow = false;
}

void menu_print(text_out_t out)
{
    uint8_t i;
    print_flash(out, PSTR("# === PILIH AREA GEOFENCE ===\n"));
    for (i = 1; i <= GEO_AREA_COUNT; i++) {
        print_flash(out, PSTR("# "));
        print_area(out, i);
    }
    print_flash(out, PSTR("# Ketik 1-10 lalu Enter (m = tampilkan menu)\n"));
}

/* value = 0 means the text is not a valid area number */
static void parse_area(const char *text, uint8_t length, uint8_t *value)
{
    uint8_t i, n = 0;
    *value = 0;
    if (length == 0 || length > 2) return;
    for (i = 0; i < length; i++) {
        if (text[i] < '0' || text[i] > '9') return;
        n = (uint8_t)(n * 10 + (text[i] - '0'));
    }
    if (n >= 1 && n <= GEO_AREA_COUNT) *value = n;
}

void menu_feed(menu_t *menu, char c, geofence_t *fence, text_out_t out)
{
    uint8_t area;
    bool ok;

    if (c == ' ' || c == '\t') return;
    if (c != '\n' && c != '\r') {
        if (menu->length < MENU_BUFFER_LEN) menu->buffer[menu->length++] = c;
        else menu->overflow = true;
        return;
    }
    if (menu->length == 0) return;          /* blank line or second half of CRLF */

    if (menu->length == 1 && (menu->buffer[0] == 'm' || menu->buffer[0] == 'M')) {
        menu_print(out);
    } else {
        parse_area(menu->buffer, menu->length, &area);
        if (area == 0 || menu->overflow) {
            print_flash(out, PSTR("# Input tidak valid. Masukkan angka 1-10. Area tidak berubah.\n"));
        } else {
            geofence_set_area(fence, area, &ok);
            print_flash(out, PSTR("# Area aktif: "));
            print_area(out, area);
        }
    }
    menu_init(menu);
}
