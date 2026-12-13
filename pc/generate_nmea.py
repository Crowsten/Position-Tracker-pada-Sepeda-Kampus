"""Generate deterministic NMEA fixtures and optionally replay them to Arduino.

Standard library for generation. Optional pyserial for live replay only.
Arduino must be built with GPS_INPUT_SYNTHETIC=1 for replay via USB.
"""
import argparse
import csv
import time
from dataclasses import dataclass
from pathlib import Path


@dataclass(frozen=True)
class Event:
    delay_ms: int
    case: str
    data: bytes
    expected: str


def sentence(body: str, bad_checksum: bool = False) -> bytes:
    checksum = 0
    for byte in body.encode("ascii"):
        checksum ^= byte
    if bad_checksum:
        checksum ^= 0x01
    return f"${body}*{checksum:02X}\r\n".encode("ascii")


def gga(utc: str, lat: str = "0653.4560", lon: str = "10736.6000") -> str:
    return f"GPGGA,{utc},{lat},S,{lon},E,1,08,0.9,750.0,M,0.0,M,,"


def rmc(utc: str, lat: str = "0653.4560", lon: str = "10736.6000") -> str:
    return f"GPRMC,{utc},A,{lat},S,{lon},E,0.0,0.0,101226,,,A"


def build_events() -> list[Event]:
    return [
        Event(0, "valid_gga", sentence(gga("120000.00")), "new_data=1; fix=1; lat=-6890933; lon=107610000"),
        Event(80, "same_epoch_rmc", sentence(rmc("120000.00")), "No duplicate position event"),
        Event(850, "checksum_error", sentence(gga("120001.00"), True), "Reject; no new position"),
        Event(80, "incomplete_sentence", b"$GPGGA,120001.10,0653.45", "Discard on next dollar sign"),
        Event(80, "invalid_minutes", sentence(gga("120001.20", "0660.0000")), "Reject; no new position"),
        Event(80, "missing_fix_coordinate", sentence(gga("120001.30", "")), "Reject; no new position"),
        Event(80, "invalid_utc", sentence(gga("256100.00")), "Reject; no new position"),
        Event(80, "valid_rmc_first", sentence(rmc("120002.00", "0653.4561")), "Wait for GGA or 250 ms fallback"),
        Event(60, "paired_gga", sentence(gga("120002.00", "0653.4561")), "One valid position, preferably with GGA metadata"),
        Event(750, "coordinate_jump", sentence(gga("120003.00", "0700.0000", "10800.0000")), "A accepts valid syntax; B should reject speed jump"),
        Event(850, "no_fix_gga", sentence("GPGGA,120004.00,,,,,0,00,99.99,,,,,,"), "has_fix=0; is_timeout=0; status_changed=1"),
        Event(80, "no_fix_rmc", sentence("GPRMC,120004.00,V,,,,,,,101226,,,N"), "No duplicate state event"),
        Event(3500, "silence_timeout", b"", "has_fix=0; is_timeout=1; status_changed=1"),
        Event(0, "recovery_rmc_only", sentence(rmc("120008.00")), "After 250 ms: fix=1; timeout=0; unknown metadata"),
        Event(500, "late_gga_metadata", sentence(gga("120008.00")), "Update stored metadata; no duplicate position event"),
        Event(500, "overlong_line", b"$" + b"X" * 110 + b"\r\n", "Reject overlong sentence; recover at next dollar sign"),
        Event(100, "unsupported_sentence", sentence("GPTXT,01,01,02,TEST"), "Ignore; no position"),
        Event(100, "recovery_gga", sentence(gga("120009.00")), "Valid new sample after malformed/unsupported input"),
        Event(500, "end_wait", b"", "Allow final processing; no forced timeout"),
    ]


def write_fixtures(events: list[Event], output_dir: Path) -> None:
    output_dir.mkdir(parents=True, exist_ok=True)
    (output_dir / "synthetic_stream.nmea").write_bytes(b"".join(event.data for event in events))
    with (output_dir / "synthetic_schedule.csv").open("w", newline="", encoding="utf-8") as stream:
        writer = csv.writer(stream)
        writer.writerow(["delay_ms_before_send", "case", "payload_hex", "expected_behavior"])
        for event in events:
            writer.writerow([event.delay_ms, event.case, event.data.hex(), event.expected])
    print(f"Wrote fixtures to {output_dir}. The CSV preserves inter-event timing.")


def read_output(connection) -> None:
    available = connection.in_waiting
    if available:
        print(connection.read(available).decode("ascii", errors="replace"), end="", flush=True)


def wait_with_read(connection, seconds: float) -> None:
    deadline = time.monotonic() + seconds
    while time.monotonic() < deadline:
        read_output(connection)
        time.sleep(min(0.01, max(0.0, deadline - time.monotonic())))


def replay(events: list[Event], port: str, baud: int) -> None:
    try:
        import serial
    except ImportError as exc:
        raise SystemExit("Install pyserial first: python -m pip install pyserial") from exc
    with serial.Serial(port, baudrate=baud, timeout=0, write_timeout=2) as connection:
        wait_with_read(connection, 2.0)  # Uno resets when opening its serial port.
        for event in events:
            wait_with_read(connection, event.delay_ms / 1000.0)
            print(f"\n[PC] {event.case}: {event.expected}", flush=True)
            # Pace the bytes roughly like 9600 baud, 8N1 (10 bits/byte).
            # USB serial itself remains 115200 baud; this is a controlled approximation.
            for offset in range(0, len(event.data), 8):
                chunk = event.data[offset:offset + 8]
                connection.write(chunk)
                wait_with_read(connection, len(chunk) * 10 / 9600)
        wait_with_read(connection, 0.5)


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", type=Path, default=Path(__file__).resolve().parent / "generated")
    parser.add_argument("--port", help="Optional live replay, e.g. COM3 or /dev/ttyACM0")
    parser.add_argument("--baud", type=int, default=115200)
    args = parser.parse_args()
    events = build_events()
    write_fixtures(events, args.output)
    if args.port:
        replay(events, args.port, args.baud)


if __name__ == "__main__":
    main()
