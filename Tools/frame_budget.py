"""Evaluate warmed UE CSV Profiler frames. No third-party dependencies."""
import argparse
import csv
import math
import statistics
from pathlib import Path

parser = argparse.ArgumentParser()
parser.add_argument("capture", type=Path)
parser.add_argument("--warmup", type=int, default=550)
parser.add_argument("--frames", type=int, default=1700)
parser.add_argument("--p95", type=float, default=1000 / 30)
args = parser.parse_args()
if args.frames < 1 or args.warmup < 0 or args.p95 <= 0:
    parser.error("Invalid measurement interval or budget")

csv.field_size_limit(32 * 1024 * 1024)
with args.capture.open(encoding="utf-8-sig") as src:
    rows = csv.reader(src)
    header = next(rows)
    indices = {key: header.index(key) for key in ("FrameTime", "GPUTime", "GameThreadTime", "RenderThreadTime")}
    values = {key: [] for key in indices}
    for frame, row in enumerate(rows):
        if frame < args.warmup:
            continue
        if frame >= args.warmup + args.frames:
            break
        if len(row) <= max(indices.values()) or row == header:
            raise SystemExit("Capture ended early")
        for key, col in indices.items():
            value = float(row[col])
            if not math.isfinite(value) or value < 0:
                raise SystemExit("Invalid timing")
            values[key].append(value)

passed = True
for key, series in values.items():
    if len(series) != args.frames or not any(series):
        raise SystemExit(f"Missing {key} samples")
    p95 = sorted(series)[math.ceil(.95 * len(series)) - 1]
    print(f"{key:17} mean {statistics.mean(series):6.2f} ms   p95 {p95:6.2f} ms")
    if key in ("FrameTime", "GPUTime") and p95 > args.p95:
        passed = False
print(f"Throughput {1000/statistics.mean(values['FrameTime']):.1f} fps")
if not passed:
    # Preserve the full failing sample. Show changes over time without
    # assuming that a gap between frame and GPU time is caused by rendering.
    print("Failure breakdown in ms, medians per window")
    print("Frames      Frame     GPU    Game  Render")
    for start in range(0, args.frames, 200):
        end = min(start + 200, args.frames)
        span = f"{args.warmup + start}-{args.warmup + end - 1}"
        print(f"{span:10}" + "".join(
            f"{statistics.median(series[start:end]):8.2f}" for series in values.values()))
raise SystemExit(0 if passed else 1)
