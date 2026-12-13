/* Lets the same C code build on AVR (PROGMEM) and on a PC. */
#ifndef PLATFORM_H
#define PLATFORM_H
#include <stdint.h>

#ifdef __AVR__
#include <avr/pgmspace.h>
#else
#define PROGMEM
#define PSTR(s)            (s)
#define pgm_read_byte(p)   (*(const uint8_t *)(p))
#define pgm_read_dword(p)  (*(const uint32_t *)(p))
#define memcpy_P           memcpy
#endif
#endif
