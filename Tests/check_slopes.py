"""Reject incomplete capture sessions. Visual approval remains a human review."""
from pathlib import Path
from datetime import datetime, timezone
import math
import re
import struct
import subprocess
import sys

log, frames = map(Path, sys.argv[1:3])
profile = sys.argv[3]
walk = len(sys.argv)>4 and sys.argv[4]=="walk"
coast = len(sys.argv)>4 and sys.argv[4]=="coast"
book = len(sys.argv)>4 and sys.argv[4]=="register"
mend = len(sys.argv)>4 and sys.argv[4]=="mend"
ferry = len(sys.argv)>4 and sys.argv[4]=="ferry"
doors = len(sys.argv)>4 and sys.argv[4]=="doors"
yard = len(sys.argv)>4 and sys.argv[4]=="yard"
watch_walk = len(sys.argv)>4 and sys.argv[4]=="watch"
orchard = len(sys.argv)>4 and sys.argv[4]=="orchard"
weather = len(sys.argv)>4 and sys.argv[4]=="weather"
data = log.read_text(errors="replace")
material = "ReachEconomy" if profile == "economy" else "Reach"
if not re.search(r"Bellwater terrain " + material + r"\s", data):
    sys.exit("Missing expected material " + material)
if re.search(r": Error:|Nanite .*buffer overflow detected|OutOfMemory|Failed to compile Material|Missing.*M_Reach|M_(?:Marram|Skep|Goldwing|Vow|Linen|Keel|Folio|Skerries|Sound).*missing usage flag|Missing.*M_Vow|Ropewalk soil misses [1-9]", data, re.I):
    sys.exit("Check renderer errors and soil traces in " + str(log))
if profile in ("balanced", "economy"):
    startup = data.partition("Bellwater terrain ")[0]
    textures, nanite, pages = (640, 128, 768) if profile == "economy" else (896, 160, 1024)
    # StreamingManagerTexture emits the CSV metadata only when it resizes the pool.
    changes = re.findall(r'Texture pool size now (\d+) MB|streamingpoolsizemb="(\d+)"', data)
    if f"Texture pool is {textures} MB (of " not in startup or any(
            int(size or metadata) != textures for size, metadata in changes):
        sys.exit("Metal texture budget changed between startup and play")
    for setting in (f"r.Nanite.Streaming.StreamingPoolSize:{nanite}", f"r.Shadow.Virtual.MaxPhysicalPages:{pages}",
                    "r.Nanite.MaxNodes:524288", "r.Nanite.MaxCandidateClusters:4194304",
                    "r.Nanite.MaxVisibleClusters:1048576", "r.DynamicGlobalIlluminationMethod:0", "r.ReflectionMethod:2"):
        if f"Set CVar [[{setting}]]" not in startup:
            sys.exit("Missing startup setting " + setting)
heath = re.search(r"Reach heath (\d+) groves (\d+) shrubs (\d+) orchard bushes (\d+) stones (\S+)", data)
if not heath or heath[5] not in ("SM_Fol_Bush_2", "Bush_Common_Flowers") or not (
        0 < int(heath[1]) <= 3500 and 0 < int(heath[2]) <= 30000 and
        0 < int(heath[3]) <= 188 and 0 < int(heath[4]) <= 188):
    sys.exit("Missing or excessive hillside vegetation")
if "Kin Orchard three hives and 36 goldwings" not in data:
    sys.exit("Missing hive swarm")
watch = re.search(r"Watch slope (\d+) pines (\d+) shrubs", data)
if not re.search(r"Watch ledges 36\b", data) or not watch or not (
        20 <= int(watch[1]) <= 56 and 50 <= int(watch[2]) <= 150):
    sys.exit("High Watch ledges or tree line changed")
if not re.search(r"Ridge collision instances [1-9]\d*", data):
    sys.exit("No ridge collision")
if not re.search(r"Bellwater windbreaks [1-9]\d* beds [1-9]\d* shrubs", data):
    sys.exit("Missing hillside planting")
def capture_pairs(pattern, count):
    # Editor traces name each capture. The standalone Mac binary omits
    # screenshot tracing. Use only a fresh per-run directory in that case.
    if frames.name == "Mac" and frames == log.parent / "user/Saved/Screenshots/Mac":
        images = sorted(frames.glob("ScreenShot*.png"))
        stops = [line for line in data.splitlines() if re.search(pattern, line)]
        if len(stops) != count or len(images) != count:
            sys.exit("Incomplete packaged capture set")
        pairs = []
        for i, (line, image) in enumerate(zip(stops, images)):
            stamp = datetime.strptime(line.split("]")[0], "[%Y.%m.%d-%H.%M.%S:%f").replace(tzinfo=timezone.utc)
            delay = image.stat().st_mtime - stamp.timestamp()
            if image.stem != f"ScreenShot{i:05}" or not -.01 <= delay < 3:
                sys.exit("Capture out of order or stale " + str(image))
            pairs.append((re.search(pattern, line).groups(), image.stem))
        return pairs
    events = re.findall(pattern + r'|Tracing Screenshot "(ScreenShot\d+)"', data)
    if len(events) != count * 2 or any(e[-1] for e in events[::2]) or any(not e[-1] for e in events[1::2]):
        sys.exit("Expected matching view and capture pairs")
    return [(event[:-1], shot[-1]) for event, shot in zip(events[::2], events[1::2])]


if walk:
    steps = re.findall(r"Stair walk (\d) phase (\d) at .*?stone (\d)", data)
    if steps != [(str(i), str(j), str(j%2)) for i in range(5) for j in range(1,5)] or "Brinefold walks complete" not in data:
        sys.exit("Incomplete Brinefold stair traversal")
    views = capture_pairs(r"Stair walk 4 phase (\d)", 4)
    for i, (step, shot) in enumerate(views):
        if step[0]!=str(i+1):
            sys.exit("Passage captures missing")
        image = frames/(shot+".png")
        if not image.is_file() or image.stat().st_size<1024:
            sys.exit("Missing stair walk image")
        print("Passage", image)
    sys.exit(0)
if watch_walk:
    places = ["Pass", "Houses", "Sen", "Answer", "Curtain", "Return", "Ansel", "Walkway", "Corner", "North", "Mill", "Bearing"]
    hours = [9, 9, 19.5, 19.5, 9, 9, 8+34.55/120, 9, 9, 11, 9, 9+1/120]
    phases = re.findall(r"Mill phase (\d+) ([-\d.]+)", data)
    if [int(index) for index, _ in phases] != list(range(len(places))):
        sys.exit("Missing signal mill observations")
    # Stops repeat the same hours across different locations. A returning
    # player should see the same angle regardless of frames spent in range.
    for (_, roll), hour in zip(phases, hours):
        seconds = (hour - 8) * 120
        omega = math.tau / 720
        expected = 37 + 18 * seconds - 8 / omega * math.cos(omega * seconds - 1.5)
        if abs(math.remainder(float(roll) - expected, 360)) > 6:
            sys.exit(f"Signal mill out of phase at {hour} h")
    route = re.findall(r"Watch survey .*? at X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)", data)
    if len(route) != len(places) or route[2]!=route[3] or route[4]!=route[5] or route[10]!=route[11]:
        sys.exit("Watch route incomplete or paired views drifted")
    if re.findall(r"Watch greeting (\d \d) Ansel", data) != ["1 2", "2 3", "1 3"]:
        sys.exit("Watch encounter missing")
    for i, ((x,y,z),target) in enumerate(zip(route, [334,291,270.3,270.3,264,264,261.3,262,262,298,298,298])):
        if abs(float(y)-100*target)>115 or abs(float(x)+(116645 if i in (6,7) else 116550 if i>=10 else 116000))>120:
            sys.exit("Watch route missed " + str(target))
elif orchard:
    places = ["Fork", "First pair", "Mid-climb", "Dark glass", "Memorial"]
    stops = re.findall(r"Orchard stop (\d) at X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+) names (\d) grounded 1", data)
    if [s[0] for s in stops] != list("12345") or [s[-1] for s in stops] != list("11112"):
        sys.exit("Orchard climb or lamp sequence failed")
    for stop, x in zip(stops, [-5100, -7560, -10000, -12530, -12530]):
        if abs(float(stop[1])-x)>150 or abs(float(stop[2])-109800)>130:
            sys.exit("Orchard route drift")
    if float(stops[-1][3])-float(stops[0][3])<1800 or stops[-1][1:3]!=stops[-2][1:3]:
        sys.exit("Orchard ascent or paired camera failure")
elif coast:
    if "Outer sound and skerries visible to client" not in data or "recovered player below shore" in data:
        sys.exit("Missing offshore scenery or player fell off the coast")
    places = ["Fold west","Fold north","Salt cliffs","High pass","Thread","Storm front","North reach","East channel","First Quay","Unanswered"]
    hours = [14,14,8,14,19.5,11,14,8,14,19.5]
elif book:
    if "Fold folio ready" not in data or "Fold windbreak trees 15" not in data:
        sys.exit("Register asset or input check failed")
    places = ["Salt graves","Clerk","Lost","Unlit","Correction","High road","Loft","Votive","Binding","Cold lens","Before the bell"]
    hours = [14,14,14,14,14,14,11,19.5,14,14,14]
elif mend:
    places = ["Bound","Released","Empty net","Crank","Seven fish","Winding gear","Catch at dusk"]
    hours = [14,14,14,14,14,14.1,19.5]
elif ferry:
    places = ["North lane","Painted eyes","Keel","Ribs","Homeward","Leaving town","Watch lights"]
    hours = [8,14,11,11,8,14,19.5]
    if "Brinefold ferry fitted" not in data or "North bank trees 12" not in data:
        sys.exit("Missing Brinefold ferry or shelter grove")
elif doors:
    places = ["South steps", "East steps", "Mill", "North house", "West steps", "Dyers court", "Blue vat", "Wax name", "Return"]
    hours = [9, 8, 14, 14, 14, 8, 14, 14, 8]
elif yard:
    if "Bellwater daylight cubemap active" not in data:
        sys.exit("Daylight cubemap unavailable")
    places = ["Bend", "First cord", "Net yard", "Vey", "Dark lamps", "Lit lamps"]
    hours = [8, 14, 11, 14, 19.5, 19.5]
    if "Brinefold wedding cloths 7 indigo 7 madder" not in data:
        sys.exit("Missing wedding cloth batches")
elif weather:
    places = ["Ridge gauge"]*2 + ["Ropewalk"]*2 + ["Brinefold"]*2 + ["Ridge gauge"]
    hours = [8, 11, 8, 11, 8, 11, 8]
    expected = "1050" if profile == "economy" else "1800"
    if re.findall(r"Bellwater rain upload (\d+)", data) != [expected]:
        sys.exit("Expected one rain batch for this profile")
    if re.findall(r"Weather survey .*?rain (\d) passed 1", data) != list("0101010"):
        sys.exit("Weather visibility check failed")
else:
    places = ["North fork", "Brinefold approach", "Western ridge", "High Watch approach",
              "Low hill angle", "Ridge squall", "Quiet hives", "Goldwings", "Down to the nets"]
    hours = [8.5, 14, 13.5, 9, 8, 11, 8, 8, 14]
kind = "Watch" if watch_walk else "Coast" if coast else "Register" if book else "Mending" if mend else "Ferry" if ferry else "Door" if doors else "Yard" if yard else "Orchard" if orchard else "Weather" if weather else "Slope"
# Each capture must follow a completed refill at the pawn's current cell.
# Returning to a previous cell after a long teleport must restore its count.
pools = re.findall(r"Understory pool 25 tiles mesh (\S+)", data)
if len(pools) != 1 or pools[0] not in ("Marram", "SM_Fol_Grass_Clump_1"):
    sys.exit("Expected one client foliage pool with a reviewed mesh")
content = frames.resolve().parents[2] / "Content"
if not (content / "BellwaterLocal/Verge/MI_SaltGrass.uasset").is_file() and pools != ["Marram"]:
    sys.exit("Shared grass was not selected on a clean install")
if data.count("Bee forage 418 plants") != 1:
    sys.exit("Missing or changed hive beds")
if data.count("Reach road beds 12928 grass tufts 239 lowland trees") != 1:
    sys.exit("Roadside layout changed. Compare optional and shared installs.")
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
    view = re.search(kind + r" (?:survey|stop) .* at X=([-\d.]+) Y=([-\d.]+)", line)
    if view:
        cell = tuple(math.floor(float(v)/1600) for v in view.groups())
        if cell != ready or ("Ropewalk" not in line and "First Quay" not in line and not visited[cell]):
            sys.exit(f"Foliage missing or stale at {cell}, last ready {ready}")
        checked += 1
if checked != len(places):
    sys.exit("Missing foliage view positions")
pattern = r'Orchard stop (\d+)' if orchard else kind + r' survey (\d+) (.*?) at X=.*?hour ([\d.]+) storm ([\d.]+) grounded (\d)'
pairs = capture_pairs(pattern, len(places))
seen = set()
captures = []
for i, name in enumerate(places):
    view, shot = pairs[i]
    if orchard:
        if view[0] != str(i+1):
            sys.exit("Orchard screenshot order")
    else:
        index, place, hour, storm, grounded = view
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
    captures.append(image)
    print(name, image)
if watch_walk:
    subprocess.run(["swift", Path(__file__).with_name("VowLamps.swift"), *captures[2:4], "watch"], check=True)
if kind == "Slope":
    subprocess.run(["swift", Path(__file__).with_name("VowLamps.swift"), *captures[6:8], "hives"], check=True)
if coast:
    subprocess.run(["swift", Path(__file__).with_name("VowLamps.swift"), captures[9], captures[4], captures[0], captures[1], "needle"], check=True)
if book:
    subprocess.run(["swift", Path(__file__).with_name("VowLamps.swift"), captures[2], captures[4], "register"], check=True)
    subprocess.run(["swift", Path(__file__).with_name("VowLamps.swift"), captures[9], captures[8], "desk"], check=True)
if mend:
    subprocess.run(["swift", Path(__file__).with_name("VowLamps.swift"), captures[2], captures[4], "fish"], check=True)
if doors:
    subprocess.run(["swift", Path(__file__).with_name("VowLamps.swift"), *captures[6:8], "wax"], check=True)
if yard:
    subprocess.run(["swift", Path(__file__).with_name("VowLamps.swift"), *captures[-2:]], check=True)
