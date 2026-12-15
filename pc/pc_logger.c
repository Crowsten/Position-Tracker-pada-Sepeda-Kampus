// Program PC untuk Anggota B.
//
//   pc_logger --port COM3 --out data.csv [--seconds 300] [--area N]
//                                  baca dari Arduino lewat Serial
//                                  (--area N memilih area geofence 1-10 lewat menu Arduino)
//   pc_logger --replay rekaman.txt --out data.csv          putar ulang rekaman teks
//   pc_logger --stats data.csv                             hitung statistik dari CSV tersimpan
//
// Saat merekam (Windows): tekan tombol apa saja untuk memberi PENANDA, misalnya tepat saat
// melintasi batas area. time_ms baris terakhir dicetak, untuk dipakai eval_crossing.
//
// Baris yang diterima: "B,time_ms,raw_lat_e6,...". Baris lain (diawali "#" atau "A,") diabaikan.
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#include <conio.h>
#endif

#include "log_row.h"
#include "log_stats.h"
#include "serial_port.h"

#define LINE_SIZE 256
#define MARKER_MAX 32
#define SERIAL_BAUD_RATE 115200UL
#define AREA_ID_MAX 10               // sama dengan GEO_AREA_COUNT di config.h

static const char *CSV_HEADER =
    "time_ms,raw_lat_e6,raw_lon_e6,filt_lat_e6,filt_lon_e6,"
    "fix_status,rejected,filter_valid,area_id,geo_status,warning,emergency";

static volatile sig_atomic_t stop_requested = 0;

static void handle_interrupt(int signal_number)
{
    (void)signal_number;
    stop_requested = 1;
}

static void print_usage(void)
{
    fprintf(stderr,
            "Pemakaian:\n"
            "  pc_logger --port COM3 --out data.csv [--seconds N] [--area N]\n"
            "  pc_logger --replay rekaman.txt --out data.csv\n"
            "  pc_logger --stats data.csv\n");
}

// Memproses satu baris "B,...": simpan ke CSV dan masukkan ke statistik.
static void process_logger_line(const char *fields_text, FILE *output_file,
                                log_stats_t *stats, size_t *bad_line_count, int *is_ok)
{
    log_row_t row;
    int row_is_valid;

    *is_ok = 1;
    log_parse_fields(fields_text, &row, &row_is_valid);
    if (!row_is_valid) {
        (*bad_line_count)++;
        return;
    }

    if (output_file != 0) {
        fprintf(output_file, "%s\n", fields_text);
        fflush(output_file);  // data tetap aman walau dihentikan dengan Ctrl+C
    }
    log_stats_add_row(stats, &row, is_ok);
}

// Menghapus CR/LF di akhir teks.
static void trim_line_ending(char *text)
{
    size_t length = strlen(text);

    while (length > 0U && (text[length - 1U] == '\r' || text[length - 1U] == '\n')) {
        length--;
        text[length] = '\0';
    }
}

static void run_stats_mode(const char *csv_path)
{
    FILE *input_file;
    char line[LINE_SIZE];
    log_stats_t stats;
    log_row_t row;
    int row_is_valid;
    int is_ok;
    size_t bad_line_count = 0;

    input_file = fopen(csv_path, "r");
    if (input_file == 0) {
        fprintf(stderr, "Tidak bisa membuka %s\n", csv_path);
        return;
    }

    log_stats_init(&stats);
    while (fgets(line, sizeof(line), input_file) != 0) {
        trim_line_ending(line);
        if (line[0] == '\0' || strncmp(line, "time_ms", 7) == 0) {
            continue;  // lewati baris kosong dan header
        }
        log_parse_fields(line, &row, &row_is_valid);
        if (!row_is_valid) {
            bad_line_count++;
            continue;
        }
        log_stats_add_row(&stats, &row, &is_ok);
        if (!is_ok) {
            fprintf(stderr, "Memori tidak cukup.\n");
            break;
        }
    }
    fclose(input_file);

    log_stats_print(&stats);
    printf("baris CSV rusak diabaikan : %lu\n", (unsigned long)bad_line_count);
    log_stats_free(&stats);
}

// Memilih area geofence lewat menu Arduino: kirim "N" lalu Enter.
// Aman dikirim walau Arduino tidak ter-reset, karena memilih area yang sama tidak berbahaya.
static void send_area_command(serial_port_t *port, int area_id)
{
    char command[16];
    int is_ok;

    snprintf(command, sizeof(command), "%d\n", area_id);
    serial_write_text(port, command, &is_ok);
    if (is_ok) {
        fprintf(stderr, "\nMemilih area %d di Arduino.\n", area_id);
    } else {
        fprintf(stderr, "\nGagal mengirim pilihan area ke Arduino.\n");
    }
}

// Mode serial dan replay: satu kode, sumber baris berbeda.
static void run_capture_mode(const char *port_name, const char *replay_path,
                             const char *output_path, long duration_seconds, int area_id)
{
    serial_port_t port;
    FILE *replay_file = 0;
    FILE *output_file;
    char line[LINE_SIZE];
    int status;
    int is_ok;
    log_stats_t stats;
    size_t bad_line_count = 0;
    size_t ignored_line_count = 0;
    time_t start_time;
    // Mode serial: tunggu baris boot Arduino dulu, karena baris di buffer USB
    // sebelum reset berasal dari sesi lama. Mode replay langsung merekam.
    int boot_was_seen = (port_name == 0);
    size_t stale_line_count = 0;
    char last_fields[LINE_SIZE] = "";
    char markers[MARKER_MAX][LINE_SIZE];
    int marker_count = 0;
    int marker_index;

    output_file = fopen(output_path, "w");
    if (output_file == 0) {
        fprintf(stderr, "Tidak bisa menulis %s\n", output_path);
        return;
    }
    fprintf(output_file, "%s\n", CSV_HEADER);

    if (port_name != 0) {
        serial_open(port_name, SERIAL_BAUD_RATE, &port, &is_ok);
        if (!is_ok) {
            fprintf(stderr, "Tidak bisa membuka port %s\n", port_name);
            fclose(output_file);
            return;
        }
        fprintf(stderr, "Membaca dari %s. Tekan Ctrl+C untuk berhenti.\n", port_name);
        fprintf(stderr, "Menunggu Arduino boot...\n");
    } else {
        replay_file = fopen(replay_path, "r");
        if (replay_file == 0) {
            fprintf(stderr, "Tidak bisa membuka %s\n", replay_path);
            fclose(output_file);
            return;
        }
    }

    log_stats_init(&stats);
    signal(SIGINT, handle_interrupt);
    start_time = time(NULL);

    while (!stop_requested) {
#ifdef _WIN32
        // Penanda waktu melintas: dicek tiap putaran (paling lama 200 ms karena batas waktu baca port).
        if (port_name != 0 && _kbhit()) {
            // Buang semua tombol yang menumpuk (ditekan cepat atau ditahan): satu tekanan = satu penanda.
            while (_kbhit()) {
                (void)_getch();
            }
            if (last_fields[0] == '\0') {
                fprintf(stderr, "\nPENANDA diabaikan: belum ada baris B.\n");
            } else if (marker_count > 0 && strcmp(markers[marker_count - 1], last_fields) == 0) {
                // Baris B yang sama sudah ditandai: abaikan tekanan ganda dalam 1 detik yang sama.
            } else if (marker_count < MARKER_MAX) {
                memcpy(markers[marker_count], last_fields, sizeof(last_fields));
                marker_count++;
                fprintf(stderr, "\nPENANDA %d: %s\n", marker_count, last_fields);
            }
        }
#endif
        if (duration_seconds > 0 && (long)(time(NULL) - start_time) >= duration_seconds) {
            break;
        }
        if (port_name != 0) {
            serial_read_line(&port, line, sizeof(line), &status);
            if (status == SERIAL_TIMEOUT) {
                continue;
            }
            if (status == SERIAL_ERROR) {
                fprintf(stderr, "Kesalahan membaca port.\n");
                break;
            }
        } else {
            if (fgets(line, sizeof(line), replay_file) == 0) {
                break;  // akhir rekaman
            }
            trim_line_ending(line);
        }

        // Baris "# B,time_ms,..." dicetak setup() setelah reset (GPS_Geofence.ino).
        // shortcut: bila Arduino tidak ter-reset saat port dibuka, rekaman tidak pernah dimulai;
        // tekan tombol reset sekali bila pesan "menunggu" tidak hilang.
        if (!boot_was_seen) {
            // strstr, bukan awalan: saat reset kadang ada byte sampah sebelum "#".
            if (strstr(line, "# B,") != 0) {
                boot_was_seen = 1;
                fprintf(stderr, "Arduino selesai boot, mulai merekam.\n");
                // Dikirim setelah boot: perintah yang dikirim saat Arduino reset akan hilang.
                // Byte menunggu di buffer RX Arduino sampai loop() membaca menu.
                if (area_id > 0) {
                    send_area_command(&port, area_id);
                }
            } else {
                stale_line_count++;
            }
            continue;
        }

        if (strncmp(line, "B,", 2) == 0) {
            process_logger_line(line + 2, output_file, &stats, &bad_line_count, &is_ok);
            snprintf(last_fields, sizeof(last_fields), "%s", line + 2);
            if (!is_ok) {
                fprintf(stderr, "Memori tidak cukup.\n");
                break;
            }
            if (stats.total_rows % 10U == 0U && stats.total_rows > 0U) {
                fprintf(stderr, "baris tersimpan: %lu\r", (unsigned long)stats.total_rows);
            }
        } else {
            ignored_line_count++;
            // Tampilkan pesan Arduino (menu, "# Area aktif", peringatan) agar bisa dicek saat merekam.
            if (port_name != 0 && line[0] == '#') {
                fprintf(stderr, "\n[Arduino] %s\n", line);
            }
        }
    }

    if (port_name != 0) {
        serial_close(&port);
    }
    if (replay_file != 0) {
        fclose(replay_file);
    }
    fclose(output_file);

    fprintf(stderr, "\n");
    log_stats_print(&stats);
    printf("baris B rusak diabaikan  : %lu\n", (unsigned long)bad_line_count);
    printf("baris lain diabaikan     : %lu\n", (unsigned long)ignored_line_count);
    if (port_name != 0) {
        printf("baris sebelum boot dibuang: %lu\n", (unsigned long)stale_line_count);
        if (!boot_was_seen) {
            printf("PERINGATAN: baris boot Arduino tidak terlihat, tidak ada data direkam.\n");
        }
    }
    printf("baris B tersimpan di CSV : %lu\n", (unsigned long)stats.total_rows);
    printf("CSV tersimpan di         : %s\n", output_path);
    if (marker_count > 0) {
        printf("\nPenanda (kolom pertama = time_ms untuk eval_crossing):\n");
        printf("  %s\n", CSV_HEADER);
    }
    for (marker_index = 0; marker_index < marker_count; marker_index++) {
        printf("  %d: %s\n", marker_index + 1, markers[marker_index]);
    }
    log_stats_free(&stats);
}

int main(int argc, char *argv[])
{
    const char *port_name = 0;
    const char *replay_path = 0;
    const char *output_path = 0;
    const char *stats_path = 0;
    long duration_seconds = 0;
    long area_id = 0;
    int area_was_given = 0;
    int index;

    for (index = 1; index < argc; index++) {
        if (strcmp(argv[index], "--port") == 0 && index + 1 < argc) {
            port_name = argv[++index];
        } else if (strcmp(argv[index], "--replay") == 0 && index + 1 < argc) {
            replay_path = argv[++index];
        } else if (strcmp(argv[index], "--out") == 0 && index + 1 < argc) {
            output_path = argv[++index];
        } else if (strcmp(argv[index], "--stats") == 0 && index + 1 < argc) {
            stats_path = argv[++index];
        } else if (strcmp(argv[index], "--seconds") == 0 && index + 1 < argc) {
            duration_seconds = strtol(argv[++index], 0, 10);
        } else if (strcmp(argv[index], "--area") == 0 && index + 1 < argc) {
            area_id = strtol(argv[++index], 0, 10);
            area_was_given = 1;
        } else {
            print_usage();
            return 1;
        }
    }

    if (area_was_given && (area_id < 1 || area_id > AREA_ID_MAX || port_name == 0)) {
        fprintf(stderr, "--area harus 1 sampai %d dan hanya dipakai bersama --port.\n", AREA_ID_MAX);
        return 1;
    }

    if (stats_path != 0 && port_name == 0 && replay_path == 0) {
        run_stats_mode(stats_path);
    } else if ((port_name != 0) != (replay_path != 0) && output_path != 0 && stats_path == 0) {
        run_capture_mode(port_name, replay_path, output_path, duration_seconds, (int)area_id);
    } else {
        print_usage();
        return 1;
    }
    return 0;
}