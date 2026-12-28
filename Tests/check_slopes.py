"""Reject incomplete capture sessions. Visual approval remains a human review."""
from pathlib import Path
import math
import re
import struct
import sys

log, frames = map(Path, sys.argv[1:3])
profile = sys.argv[3]
weather = len(sys.argv)>4 and sys.argv[4]=="weather"
data = log.read_text(errors="replace")
material = "ReachEconomy" if profile == "economy" else "Reach"
if not re.search(r"Bellwater terrain " + material + r"\s", data):
    sys.exit("Missing expected material " + material)
if re.search(r": Error:|Failed to compile Material|Missing.*M_Reach|Ropewalk soil misses [1-9]", data, re.I):
    sys.exit("Check renderer errors and soil traces in " + str(log))
if not re.search(r"Ridge collision instances [1-9]\d*", data):
    sys.exit("No ridge collision")
if weather:
    places = ["Ridge gauge"]*2 + ["Ropewalk"]*2 + ["Brinefold"]*2 + ["Ridge gauge"]
    hours = [8, 11, 8, 11, 8, 11, 8]
    expected = "1050" if profile == "economy" else "1800"
    if re.findall(r"Bellwater rain upload (\d+)", data) != [expected]:
        sys.exit("Expected one rain batch for this profile")
    if re.findall(r"Weather survey .*?rain (\d) passed 1", data) != list("0101010"):
        sys.exit("Weather visibility check failed")
else:
    places = ["North fork", "Brinefold approach", "Western ridge", "High Watch approach",
              "Low hill angle", "Ridge squall"]
    hours = [8.5, 14, 13.5, 9, 8, 11]
kind = "Weather" if weather else "Slope"
# Each capture must follow a completed refill at the pawn's current cell.
# Returning to a previous cell after a long teleport must restore its count.
if len(re.findall(r"Understory pool 25 tiles mesh \S+", data)) != 1:
    sys.exit("Expected one client foliage pool")
if data.count("Understory diagonal reversal restored") != 1:
    sys.exit("Foliage pool did not recover from a partial refill")
before, after = data.split("Understory diagonal reversal restored")
ready_line = r"Understory ready (-?\d+) (-?\d+) instances (\d+)"
prior = re.findall(ready_line, before)
restored = re.search(ready_line, after)
if not prior or not restored or prior[-1] != restored.groups():
    sys.exit("Foliage reversal did not restore the same cell and count")
if before.rsplit("Understory ready", 1)[-1].count("Understory refill 2 tiles") < 2:
    sys.exit("Foliage reversal did not exercise both refill directions")
refills = re.findall(r"Understory refill (\d+) tiles ([\d.]+) ms", data)
if not refills or any(int(n) not in (1, 2) for n, _ in refills):
    sys.exit("Unbounded or missing foliage refill")
times = sorted(float(t) for _, t in refills)
print(f"Foliage refill CPU {len(times)} samples, p95 {times[math.ceil(.95*len(times))-1]:.3f} ms")
ready = None
visited = {}
checked = 0
for line in data.splitlines():
    batch = re.search(ready_line, line)
    if batch:
        x, y, count = map(int, batch.groups())
        if not 0 <= count <= 25*22*22 or visited.setdefault((x,y), count) != count:
            sys.exit("Foliage budget or repeatability failure")
        ready = x, y
    view = re.search(kind + r" survey .* at X=([-\d.]+) Y=([-\d.]+)", line)
    if view:
        cell = tuple(math.floor(float(v)/1600) for v in view.groups())
        if cell != ready or ("Ropewalk" not in line and not visited[cell]):
            sys.exit(f"Foliage missing or stale at {cell}, last ready {ready}")
        checked += 1
if checked != len(places):
    sys.exit("Missing foliage view positions")
events = re.findall(kind + r' survey (\d+) (.*?) at .*?hour ([\d.]+) storm ([\d.]+) grounded (\d)|Tracing Screenshot "(ScreenShot\d+)"', data)
if len(events) != 2*len(places):
    sys.exit("Expected matching view and capture pairs")
seen = set()
for i, name in enumerate(places):
    index, place, hour, storm, grounded, _ = events[2*i]
    shot = events[2*i+1][-1]
    if (index != str(i) or place != name or grounded != "1" or
            abs(float(hour)-hours[i]) > .05 or (float(storm) > .75) != (hours[i] == 11)):
        sys.exit("Unexpected location, weather or footing for " + name)
    if not shot or shot in seen:
        sys.exit("Missing or duplicate capture for " + name)
    seen.add(shot)
    image = frames / (shot + ".png")
    with image.open("rb") as source:
        header = source.read(24)
        source.seek(-8, 2)
        end = source.read()
    if (header[:8] != b"\x89PNG\r\n\x1a\n" or header[16:24] != struct.pack(">II", 1440, 900)
            or end != b"IEND\xaeB\x60\x82"):
        sys.exit("Unexpected or incomplete screenshot " + str(image))
    print(name, image)
