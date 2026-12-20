#!/usr/bin/env python3
"""Record labelled raw IMU samples from the gesture firmware."""
import sys
from pathlib import Path
PROJECT_ROOT=Path(__file__).resolve().parents[1]

import argparse
import csv
from datetime import datetime, timezone
import json
import re
import threading
import time
import uuid


HEADER = "seq,ax_raw,ay_raw,az_raw,gx_raw,gy_raw,gz_raw"
FIELDS = ["seq", "host_elapsed_ns", "ax_raw", "ay_raw", "az_raw",
          "gx_raw", "gy_raw", "gz_raw"]
SAFE_NAME = re.compile(r"[A-Za-z0-9][A-Za-z0-9_-]{0,63}\Z")


def safe_name(value):
    value = value.strip()
    if not SAFE_NAME.fullmatch(value):
        raise ValueError("Use 1–64 letters, digits, underscores or hyphens; start with a letter or digit.")
    return value.lower()


def parse_line(line):
    """Return (kind, sample). Reject rows that cannot come from this firmware."""
    line = line.strip()
    if not line or line == HEADER:
        return "ignored", None
    if line.startswith("G3 ERROR "):
        return "firmware_error", None
    if line.startswith("G3 "):
        return "ignored", None
    parts = line.split(",")
    if len(parts) != 7 or any(not re.fullmatch(r"-?\d+", p) for p in parts):
        return "malformed", None
    values = tuple(map(int, parts))
    if not 0 <= values[0] <= 0xFFFFFFFF:
        return "malformed", None
    if any(not -32768 <= v <= 32767 for v in values[1:]):
        return "malformed", None
    return "sample", values


class Recorder:
    """The serial reader and terminal share one lock defining recording boundaries."""

    def __init__(self, root, participant, session, placement, port, baud, sample_limit=None):
        self.root = Path(root)
        self.context = dict(participant_id=participant, session_id=session,
                            sensor_placement=placement, serial_port=port, baud_rate=baud)
        self.lock = threading.Lock()
        self.ready = threading.Event()
        self.last_sample_ns = None
        self.failure = None
        self.active = None
        self.sample_limit = sample_limit
        self.completed = threading.Event()
        self.completed_result = None

    def start(self, label):
        label = safe_name(label)
        with self.lock:
            if self.failure:
                raise ValueError(self.failure)
            if self.active:
                raise ValueError("A recording is already active.")
            self.completed.clear()
            self.completed_result = None
            now = time.monotonic_ns()
            if self.last_sample_ns is None or now - self.last_sample_ns > 2_000_000_000:
                raise ValueError("No valid sample in the last 2 seconds. Check the board and serial port.")
            folder = self.root / label
            folder.mkdir(parents=True, exist_ok=True)
            started = datetime.now(timezone.utc)
            recording_id = (f"{self.context['participant_id']}_{self.context['session_id']}_"
                            f"{started:%Y%m%dT%H%M%S%fZ}_{uuid.uuid4().hex[:8]}")
            path = folder / f"{recording_id}.csv"
            handle = path.open("x", newline="", encoding="utf-8")
            writer = csv.writer(handle)
            writer.writerow(FIELDS)
            handle.flush()
            metadata = {
                "schema_version": 1, "recording_id": recording_id, "label": label,
                **self.context, "started_at_utc": started.isoformat(),
                "status": "in_progress", "sample_count": 0,
                "csv_file": path.name, "columns": FIELDS,
                "units": "signed raw sensor counts",
                "timing_source": "PC monotonic clock at complete UART line receipt; not sensor time",
                "preprocessing": "none; raw unfiltered samples",
                "target_samples": self.sample_limit,
                "sensor_configuration": {
                    "source": "gesture firmware configuration; verify against physical sensor",
                    "assumed_model": "LSM6DSO32", "model_physically_confirmed": False,
                    "expected_who_am_i": "0x6c", "configured_odr_hz": 104,
                    "accel_range_g": 4, "gyro_range_dps": 250,
                    "accel_mg_per_lsb": 0.122, "gyro_mdps_per_lsb": 8.75,
                    "note": "Configured ODR is not measured capture rate; six-axis simultaneity is not guaranteed.",
                },
                "quality": {"sequence_gaps": 0, "missing_sequence_values": 0,
                            "duplicates": 0, "sequence_resets": 0, "sequence_wraps": 0,
                            "malformed_rows": 0, "firmware_errors": 0},
                "firmware_error_messages": [],
            }
            self.active = dict(path=path, handle=handle, writer=writer, metadata=metadata,
                               start_ns=now, previous=None, first_ns=None, last_ns=None,
                               min_interval_ns=None, max_interval_ns=None)
            try:
                self._write_metadata(self.active)
            except BaseException:
                handle.close()
                self.active = None
                raise
            return path

    @staticmethod
    def _write_metadata(active):
        target = active["path"].with_suffix(".json")
        temporary = target.with_suffix(".json.tmp")
        temporary.write_text(json.dumps(active["metadata"], indent=2) + "\n", encoding="utf-8")
        temporary.replace(target)

    def ingest(self, line, received_ns=None):
        received_ns = time.monotonic_ns() if received_ns is None else received_ns
        kind, sample = parse_line(line)
        with self.lock:
            if kind == "sample":
                self.last_sample_ns = received_ns
                self.ready.set()
            active = self.active
            if not active or received_ns < active["start_ns"]:
                return kind
            meta = active["metadata"]
            quality = meta["quality"]
            if kind == "malformed":
                quality["malformed_rows"] += 1
            elif kind == "firmware_error":
                quality["firmware_errors"] += 1
                if len(meta["firmware_error_messages"]) < 20:
                    meta["firmware_error_messages"].append(line.strip())
            elif kind == "sample":
                seq = sample[0]
                previous = active["previous"]
                if previous is not None:
                    if seq == previous:
                        quality["duplicates"] += 1
                    elif previous >= 0xF0000000 and seq < 0x10000000:
                        quality["sequence_wraps"] += 1
                        delta = (seq - previous) & 0xFFFFFFFF
                        if delta > 1:
                            quality["sequence_gaps"] += 1
                            quality["missing_sequence_values"] += delta - 1
                    elif seq < previous:
                        quality["sequence_resets"] += 1
                    elif seq > previous + 1:
                        quality["sequence_gaps"] += 1
                        quality["missing_sequence_values"] += seq - previous - 1
                if active["last_ns"] is not None:
                    interval = received_ns - active["last_ns"]
                    minimum = active["min_interval_ns"]
                    maximum = active["max_interval_ns"]
                    active["min_interval_ns"] = interval if minimum is None else min(minimum, interval)
                    active["max_interval_ns"] = interval if maximum is None else max(maximum, interval)
                else:
                    active["first_ns"] = received_ns
                active["writer"].writerow((seq, received_ns - active["start_ns"], *sample[1:]))
                active["handle"].flush()
                active["previous"] = seq
                active["last_ns"] = received_ns
                meta["sample_count"] += 1
                if self.sample_limit is not None and meta["sample_count"] >= self.sample_limit:
                    self.completed_result = self._finish("sample_limit")
                    self.completed.set()
        return kind

    def stop(self, reason="enter"):
        with self.lock:
            return self._finish(reason)

    def _finish(self, reason):
        active = self.active
        if not active:
            return None
        meta = active["metadata"]
        meta["ended_at_utc"] = datetime.now(timezone.utc).isoformat()
        meta["duration_s"] = (time.monotonic_ns() - active["start_ns"]) / 1e9
        meta["stop_reason"] = reason
        count = meta["sample_count"]
        meta["status"] = "completed" if count and (reason == "enter" or
            (reason == "sample_limit" and count == self.sample_limit)) else "incomplete"
        span = ((active["last_ns"] - active["first_ns"]) / 1e9) if count > 1 else 0
        meta["observed_arrival_rate_hz"] = (count - 1) / span if span > 0 else None
        meta["arrival_interval_min_ms"] = (active["min_interval_ns"] / 1e6
                                           if active["min_interval_ns"] is not None else None)
        meta["arrival_interval_max_ms"] = (active["max_interval_ns"] / 1e6
                                           if active["max_interval_ns"] is not None else None)
        meta["quality_flagged"] = any(v for k, v in meta["quality"].items() if k != "sequence_wraps")
        active["handle"].close()
        self._write_metadata(active)
        self.active = None
        return active["path"], meta

    def fail(self, message):
        with self.lock:
            self.failure = message
            return self._finish("serial_error: " + message)


def report_saved(result):
    if result is None:
        return
    path, meta = result
    rate = meta["observed_arrival_rate_hz"]
    rate_text = f"{rate:.1f} Hz" if rate is not None else "unavailable"
    print(f"\nSaved {meta['status']}: {path}\n"
          f"  {meta['sample_count']} samples, {meta['duration_s']:.2f} s, arrival rate {rate_text}")
    q = meta["quality"]
    print(f"  Gaps: {q['sequence_gaps']} ({q['missing_sequence_values']} missing sequence values), "
          f"duplicates: {q['duplicates']}, resets: {q['sequence_resets']}, "
          f"parse errors: {q['malformed_rows']}, firmware errors: {q['firmware_errors']}")


def read_serial(port, recorder, shutdown):
    pending = bytearray()
    try:
        while not shutdown.is_set():
            chunk = port.read(min(max(port.in_waiting, 1), 4096))
            pending.extend(chunk)
            while b"\n" in pending:
                line, _, rest = pending.partition(b"\n")
                pending = bytearray(rest)
                received_ns = time.monotonic_ns()
                text = line.decode("ascii", errors="replace")
                kind = recorder.ingest(text, received_ns)
                if kind == "firmware_error":
                    print(f"\nBoard: {text.strip()}", flush=True)
            if len(pending) > 4096:
                recorder.ingest("<overlong UART line>")
                pending.clear()
    except Exception as exc:
        report_saved(recorder.fail(str(exc)))
        print(f"\nSerial reader stopped: {exc}. Press Enter to exit.", flush=True)
        shutdown.set()


def prompt_name(prompt, default=None):
    while True:
        value = input(prompt).strip() or default
        try:
            return safe_name(value or "")
        except ValueError as exc:
            print(exc)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True, help="Board UART device, e.g. /dev/ttyUSB1")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--output", type=Path, default=PROJECT_ROOT / "recordings")
    parser.add_argument("--samples", type=int, help="Stop each recording automatically after this many raw samples; use 364 for the deployed models")
    args = parser.parse_args(argv)
    if args.samples is not None and args.samples < 1:
        parser.error("--samples must be positive")
    try:
        import serial
    except ImportError:
        parser.exit(1, "pyserial is missing. Install requirements.txt or use the existing ai virtual environment.\n")
    recorder = None
    port = None
    reader = None
    shutdown = threading.Event()
    try:
        participant = prompt_name("Participant ID: ")
        default_session = datetime.now(timezone.utc).strftime("session_%Y%m%dT%H%M%SZ").lower()
        session = prompt_name(f"Session ID [{default_session}]: ", default_session)
        placement = input("Sensor placement / orientation note: ").strip()
        recorder = Recorder(args.output, participant, session, placement, args.port, args.baud, args.samples)
        port = serial.Serial(args.port, args.baud, timeout=0.1, exclusive=True)
        reader = threading.Thread(target=read_serial, args=(port, recorder, shutdown), daemon=True)
        reader.start()
        print("Capture uses PC arrival timestamps; strict G3 replay requires explicit sample timestamps and rejects these files.")
        print(f"Listening on {args.port} at {args.baud}. Waiting for valid IMU samples…", flush=True)
        deadline = time.monotonic() + 10
        while not recorder.ready.wait(0.1):
            if shutdown.is_set():
                return 1
            if time.monotonic() >= deadline:
                print("No valid samples yet. Start the board; recording requires a live sample stream.")
                break
        if recorder.ready.is_set():
            print("IMU stream ready.")
        print("Labels: circle, square, triangle, line, idle (or your own). :quit exits.\n"
              "Record ONE gesture per file, with brief stillness before and after.\n"
              + (f"Type label + Enter to START; auto-stop after {args.samples} samples. Raw data only." if args.samples
                 else "Type label + Enter to START; Enter again to STOP. Raw data only."))
        while not shutdown.is_set():
            label = input("\nLabel> ").strip()
            if shutdown.is_set():
                return 1
            if label == ":quit":
                break
            if not label:
                continue
            try:
                path = recorder.start(label)
            except ValueError as exc:
                print(exc)
                continue
            if args.samples:
                print(f"RECORDING {path.parent.name} — perform one gesture; auto-stop at {args.samples} samples.", flush=True)
                deadline = time.monotonic() + max(10, args.samples / 104 * 3)
                while not recorder.completed.wait(.1):
                    if shutdown.is_set(): break
                    if time.monotonic() >= deadline:
                        report_saved(recorder.stop("capture_timeout")); break
                if recorder.completed.is_set(): report_saved(recorder.completed_result)
            else:
                print(f"RECORDING {path.parent.name} — perform one gesture, then press Enter.", flush=True)
                input()
                report_saved(recorder.stop())
        return 1 if recorder.failure else 0
    except (KeyboardInterrupt, EOFError):
        if recorder:
            report_saved(recorder.stop("keyboard_interrupt_or_eof"))
        print("\nRecorder closed.")
        return 0
    except (OSError, serial.SerialException) as exc:
        if recorder:
            report_saved(recorder.stop("application_error: " + str(exc)))
        print(f"Error: {exc}")
        return 1
    finally:
        shutdown.set()
        if reader:
            reader.join(timeout=2)
        if port:
            port.close()


if __name__ == "__main__":
    raise SystemExit(main())
