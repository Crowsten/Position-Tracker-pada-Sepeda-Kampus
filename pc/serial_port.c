#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "serial_port.h"

#include <stdio.h>
#include <string.h>

#ifndef _WIN32
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#endif

// Membaca beberapa byte dari port. bytes_read = 0 artinya timeout, is_ok = 0 artinya error.
static void read_chunk(serial_port_t *port, size_t *bytes_read, int *is_ok)
{
#ifdef _WIN32
    DWORD received = 0;

    *is_ok = 1;
    if (!ReadFile(port->handle, port->read_buffer, (DWORD)sizeof(port->read_buffer),
                  &received, NULL)) {
        *is_ok = 0;
        *bytes_read = 0;
        return;
    }
    *bytes_read = (size_t)received;
#else
    ssize_t received;

    *is_ok = 1;
    received = read(port->file_descriptor, port->read_buffer, sizeof(port->read_buffer));
    if (received < 0) {
        *is_ok = 0;
        *bytes_read = 0;
        return;
    }
    *bytes_read = (size_t)received;
#endif
}

void serial_open(const char *port_name, unsigned long baud_rate, serial_port_t *port, int *is_ok)
{
    *is_ok = 0;
    memset(port, 0, sizeof(*port));

#ifdef _WIN32
    {
        char device_path[64];
        DCB settings;
        COMMTIMEOUTS timeouts;

        // Awalan \\.\ diperlukan agar COM10 ke atas juga bisa dibuka.
        snprintf(device_path, sizeof(device_path), "\\\\.\\%s", port_name);
        port->handle = CreateFileA(device_path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (port->handle == INVALID_HANDLE_VALUE) {
            return;
        }

        memset(&settings, 0, sizeof(settings));
        settings.DCBlength = sizeof(settings);
        if (!GetCommState(port->handle, &settings)) {
            CloseHandle(port->handle);
            return;
        }
        settings.BaudRate = (DWORD)baud_rate;
        settings.ByteSize = 8;
        settings.Parity = NOPARITY;
        settings.StopBits = ONESTOPBIT;
        // GetCommState mewarisi pengaturan program lain (flow control, DSR sensitivity)
        // yang bisa menahan atau membuang data. Set eksplisit: tanpa flow control, DTR/RTS aktif.
        settings.fBinary = TRUE;
        settings.fParity = FALSE;
        settings.fOutxCtsFlow = FALSE;
        settings.fOutxDsrFlow = FALSE;
        settings.fDtrControl = DTR_CONTROL_ENABLE;
        settings.fDsrSensitivity = FALSE;
        settings.fOutX = FALSE;
        settings.fInX = FALSE;
        settings.fNull = FALSE;
        settings.fRtsControl = RTS_CONTROL_ENABLE;
        settings.fAbortOnError = FALSE;
        if (!SetCommState(port->handle, &settings)) {
            CloseHandle(port->handle);
            return;
        }

        // ReadFile kembali setelah jeda 20 ms antar-byte atau paling lama 200 ms.
        timeouts.ReadIntervalTimeout = 20;
        timeouts.ReadTotalTimeoutMultiplier = 0;
        timeouts.ReadTotalTimeoutConstant = 200;
        timeouts.WriteTotalTimeoutMultiplier = 0;
        timeouts.WriteTotalTimeoutConstant = 0;
        if (!SetCommTimeouts(port->handle, &timeouts)) {
            CloseHandle(port->handle);
            return;
        }
    }
#else
    {
        struct termios settings;
        speed_t speed_constant;

        switch (baud_rate) {
        case 9600UL:   speed_constant = B9600;   break;
        case 19200UL:  speed_constant = B19200;  break;
        case 38400UL:  speed_constant = B38400;  break;
        case 57600UL:  speed_constant = B57600;  break;
        case 115200UL: speed_constant = B115200; break;
        default:       return;
        }

        port->file_descriptor = open(port_name, O_RDWR | O_NOCTTY);
        if (port->file_descriptor < 0) {
            return;
        }
        if (tcgetattr(port->file_descriptor, &settings) != 0) {
            close(port->file_descriptor);
            return;
        }
        settings.c_iflag = 0;
        settings.c_oflag = 0;
        settings.c_lflag = 0;
        settings.c_cflag = CS8 | CREAD | CLOCAL;
        settings.c_cc[VMIN] = 0;
        settings.c_cc[VTIME] = 2;  // batas waktu baca 0,2 detik
        cfsetispeed(&settings, speed_constant);
        cfsetospeed(&settings, speed_constant);
        if (tcsetattr(port->file_descriptor, TCSANOW, &settings) != 0) {
            close(port->file_descriptor);
            return;
        }
    }
#endif

    port->is_open = 1;
    *is_ok = 1;
}

void serial_read_line(serial_port_t *port, char *line, size_t line_size, int *status)
{
    size_t bytes_read;
    int is_ok;
    unsigned char character;
    size_t copy_length;

    if (!port->is_open || line_size == 0U) {
        *status = SERIAL_ERROR;
        return;
    }

    for (;;) {
        if (port->read_position >= port->read_length) {
            read_chunk(port, &bytes_read, &is_ok);
            if (!is_ok) {
                *status = SERIAL_ERROR;
                return;
            }
            if (bytes_read == 0U) {
                *status = SERIAL_TIMEOUT;
                return;
            }
            port->read_length = bytes_read;
            port->read_position = 0;
        }

        character = port->read_buffer[port->read_position];
        port->read_position++;

        if (character == '\n') {
            port->pending_line[port->pending_length] = '\0';
            copy_length = port->pending_length;
            if (copy_length >= line_size) {
                copy_length = line_size - 1U;
            }
            memcpy(line, port->pending_line, copy_length);
            line[copy_length] = '\0';
            port->pending_length = 0;
            *status = SERIAL_LINE_READY;
            return;
        }
        if (character != '\r' && port->pending_length < (sizeof(port->pending_line) - 1U)) {
            port->pending_line[port->pending_length] = (char)character;
            port->pending_length++;
        }
    }
}

void serial_write_text(serial_port_t *port, const char *text, int *is_ok)
{
    size_t length = strlen(text);

    *is_ok = 0;
    if (!port->is_open) {
        return;
    }
#ifdef _WIN32
    {
        DWORD written = 0;

        if (!WriteFile(port->handle, text, (DWORD)length, &written, NULL) ||
            written != (DWORD)length) {
            return;
        }
    }
#else
    {
        ssize_t written = write(port->file_descriptor, text, length);

        if (written < 0 || (size_t)written != length) {
            return;
        }
    }
#endif
    *is_ok = 1;
}

void serial_close(serial_port_t *port)
{
    if (!port->is_open) {
        return;
    }
#ifdef _WIN32
    CloseHandle(port->handle);
#else
    close(port->file_descriptor);
#endif
    port->is_open = 0;
}