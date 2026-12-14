"""Summarize iPhone Replay game ticks. Add --verify --panel WxH for a sustained run."""
import argparse
import csv
import math
from pathlib import Path
import re
import statistics
import sys


def read_rows(path, verify):
    columns = ("window_frames window_p95_ms window_over_50ms target_fps scene_percent "
               "thermal gpu_samples gpu_p95_ms").split()
    if verify:
        columns += ("viewport_width viewport_height scene_width scene_height "
                    "used_mb benchmark_seconds over_50ms").split()
    with path.open(encoding="utf-8-sig", newline="") as stream:
        reader = csv.DictReader(stream)
        if not set(columns + ["seconds", "window_seconds", "mode"]).issubset(reader.fieldnames or []):
            raise ValueError("Missing telemetry fields. Record a current iPhone benchmark.")
        for row in reader:
            try:
                for key in columns:
                    row[key] = int(row[key])
                end = float(row["seconds"])
                duration = float(row["window_seconds"])
                frames = row["window_frames"]
                if (not math.isfinite(end) or not 0 < duration <= end or not 0 < frames or
                        not 0 <= row["window_over_50ms"] <= frames or
                        not 0 <= row["gpu_samples"] <= frames or
                        not 0 <= row["gpu_p95_ms"] <= 250 or not 0 < row["window_p95_ms"] <= 250 or
                        None in row or None in row.values()):
                    raise ValueError()
            except (TypeError, ValueError) as exc:
                raise ValueError(f"Invalid telemetry at line {reader.line_num}") from exc
            row.update(end=end, start=end-duration, duration=duration, rate=frames/duration)
            yield row


def complete(r):
    return 4.9 <= r["duration"] <= 6


def contiguous(previous, row):
    # Both elapsed columns are independently rounded to the nearest ms.
    return abs(previous["end"] - row["start"]) <= .0016


def summarize(group, label):
    seconds = sum(r["duration"] for r in group)
    rate = sum(r["window_frames"] for r in group) / seconds
    slow = sum(r["window_over_50ms"] for r in group)
    print(f"{label} over {seconds:.1f} s, {len(group)} intervals")
    print(f"  Game ticks/s {rate:.2f}, first {group[0]['rate']:.2f}, last {group[-1]['rate']:.2f}")
    print(f"  Worst interval p95 {max(r['window_p95_ms'] for r in group)} ms, {slow} ticks over 50 ms")
    scales = [r["scene_percent"] for r in group]
    print(f"  Requested scene scale {min(scales)}–{max(scales)}%")
    known = sum(0 <= r["thermal"] <= 3 for r in group)
    hot = sum(r["thermal"] in (2, 3) for r in group)
    print(f"  Serious or critical heat in {hot} of {known} reported intervals" if known else "  Thermal state unavailable")
    gpu = [r["gpu_p95_ms"] for r in group if r["gpu_samples"] > 0]
    print(f"  Worst sampled GPU p95 {max(gpu)} ms in {len(gpu)} intervals" if gpu else "  GPU time unavailable")
    if isinstance(group[0].get("used_mb"), int):
        print(f"  Minimum scene {min(r['scene_width'] for r in group)}x{min(r['scene_height'] for r in group)} px")
        memory = [r["used_mb"] for r in group]
        print(f"  Physical footprint median {statistics.median(memory):.1f} MiB, sampled peak {max(memory)} MiB")


def verify_run(rows, target, panel):
    if not rows or any(r["mode"] != "replay" or r["target_fps"] != target for r in rows):
        raise ValueError(f"Expected only Replay windows at target {target} fps on iPhone")
    length = rows[0]["benchmark_seconds"]
    if length < 1200 or any(r["benchmark_seconds"] != length for r in rows):
        raise ValueError("Use a single -HarborBenchmark=1200 run or longer")
    if abs(rows[0]["start"]) > .001 or any(not contiguous(a, b) for a, b in zip(rows, rows[1:])):
        raise ValueError("Replay was reset or has missing intervals")
    if rows[-1]["end"] < length or rows[-1]["start"] >= length:
        raise ValueError("Benchmark did not finish at its requested duration")
    if any(not complete(r) for r in rows[:-1]) or rows[-1]["duration"] > 6:
        raise ValueError("Unexpected interval duration or long stall")
    rate, tick, gpu, scale, ceiling = (29, 36, 27, 100, 100) if target == 30 else (58, 19, 14, 80, 90)
    failures = {}
    slow = 0
    for r in rows:
        def require(condition, message):
            if not condition:
                failures.setdefault(message, r["end"])
        slow += r["window_over_50ms"]
        require(r["over_50ms"] == slow, "Inconsistent cumulative hitch count")
        require(r["thermal"] in (0, 1), "Serious, critical or missing thermal reading")
        w, h = r["viewport_width"], r["viewport_height"]
        sw, sh = r["scene_width"], r["scene_height"]
        require(all(0 <= actual-native <= 3 for actual, native in zip(sorted((w, h)), panel)),
                "Viewport differs from native panel")
        requested = r["scene_percent"]
        require(scale <= requested <= ceiling and requested % 5 == 0, "Requested scene scale outside fidelity budget")
        require(all(view*scale <= scene*100 <= (view+3)*100 for view, scene in ((w, sw), (h, sh))),
                "Missing or out-of-budget primary scene dimensions")
        require(r["used_mb"] > 0, "Missing physical memory reading")
        if r["start"] >= 15 and complete(r):
            require(r["rate"] >= rate and r["window_p95_ms"] <= tick, "Game tick pacing below target")
            require(2*r["gpu_samples"] >= r["window_frames"] and 0 < r["gpu_p95_ms"] <= gpu,
                    "GPU time missing, undersampled or over budget")
    # Count even hitches in the final partial interval.
    measured = [r for r in rows if r["start"] >= 15]
    if sum(r["window_over_50ms"] for r in measured)*60 >= sum(r["duration"] for r in measured):
        failures["At least one tick over 50 ms per minute"] = rows[-1]["end"]
    summarize(measured, f"Target {target} fps after warm-up")
    for lo, hi in ((120, 300), (960, 1200)):
        summarize([r for r in rows if lo <= r["start"] and r["end"] <= hi], f"{lo}–{hi} s")
    for message, end in failures.items():
        print(f"FAIL at {end:.3f} s — {message}", file=sys.stderr)
    if not failures:
        print("PASS sustained Replay telemetry. Verify displayed frames separately in Instruments.")
    return int(bool(failures))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("file", type=Path)
    parser.add_argument("--warmup", type=float, default=15, help="Seconds to skip per reset in summary mode")
    parser.add_argument("--verify", action="store_true", help="Require a continuous 20-minute device benchmark")
    parser.add_argument("--panel", help="Native display size in pixels, either orientation")
    parser.add_argument("--target", type=int, choices=(30, 60), help="Expected target in verification mode (default 30)")
    args = parser.parse_args()
    if not math.isfinite(args.warmup) or args.warmup < 0:
        parser.error("Expected a nonnegative warmup")
    if args.verify:
        if args.warmup != 15 or not re.fullmatch(r"[1-9]\d*[xX][1-9]\d*", args.panel or ""):
            parser.error("--verify requires --panel WIDTHxHEIGHT and a fixed 15 s warmup")
    elif args.panel or args.target:
        parser.error("--panel and --target require --verify")
    try:
        rows = list(read_rows(args.file, args.verify))
        if args.verify:
            return verify_run(rows, args.target or 30, sorted(map(int, args.panel.lower().split("x"))))
    except (ValueError, OSError, csv.Error) as exc:
        parser.error(str(exc))
    groups = []
    for r in rows:
        if r["mode"] != "replay" or r["target_fps"] not in (30, 60) or r["start"] < args.warmup or not complete(r):
            continue
        if not groups or groups[-1][-1]["target_fps"] != r["target_fps"] or not contiguous(groups[-1][-1], r):
            groups.append([])
        groups[-1].append(r)
    if not groups:
        parser.error("No complete iPhone Replay windows after warmup. Editor captures have target_fps=0.")
    for group in groups:
        summarize(group, f"Target {group[0]['target_fps']} fps")


if __name__ == "__main__":
    sys.exit(main())
