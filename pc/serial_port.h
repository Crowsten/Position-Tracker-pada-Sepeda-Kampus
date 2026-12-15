#ifndef SERIAL_PORT_H
#define SERIAL_PORT_H

#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
#endif

#define SERIAL_LINE_READY   1
#define SERIAL_TIMEOUT      0
#define SERIAL_ERROR       -1

#define SERIAL_READ_BUFFER_SIZE 256
#define SERIAL_LINE_BUFFER_SIZE 256

typedef struct {
#ifdef _WIN32
    HANDLE handle;
#else
    int file_descriptor;
#endif
    int is_open;
    unsigned char read_buffer[SERIAL_READ_BUFFER_SIZE];
    size_t read_length;
    size_t read_position;
    char pending_line[SERIAL_LINE_BUFFER_SIZE];
    size_t pending_length;
} serial_port_t;

// port_name: "COM3" di Windows, "/dev/ttyUSB0" atau "/dev/ttyACM0" di Linux.
void serial_open(const char *port_name, unsigned long baud_rate, serial_port_t *port, int *is_ok);

// Membaca sampai satu baris lengkap (tanpa CR/LF).
// status = SERIAL_LINE_READY, SERIAL_TIMEOUT (belum ada baris lengkap), atau SERIAL_ERROR.
void serial_read_line(serial_port_t *port, char *line, size_t line_size, int *status);

// Mengirim teks ke Arduino, misalnya "3\n" untuk memilih area lewat menu.
// Catatan: membuka port me-reset Arduino, jadi kirim setelah Arduino selesai boot.
void serial_write_text(serial_port_t *port, const char *text, int *is_ok);

void serial_close(serial_port_t *port);

#endif
