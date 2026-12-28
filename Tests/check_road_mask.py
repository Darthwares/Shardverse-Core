"""Validate the baked stone mask before importing it into Unreal."""
import math
from pathlib import Path
import sys

mask = Path(sys.argv[1]).read_bytes()
if len(mask) != 18 + 4096**2 or mask[:18] != bytes([0, 0, 3] + [0]*10 + [16, 0, 16, 8, 32]):
    sys.exit("Expected top-down 4096-square 8-bit grayscale TGA")


def stone(x, y):
    return mask[18 + int((x + 1664)*2) + 4096*int((y + 448)*2)]


for y in (270, 1160 + 180*math.sin(-1160*.006)):
    if min(stone(-1160 + x, y) for x in (-1, 0, 1)) < 250:
        sys.exit("Keeper yard lost paving")

# Average across the climb so drift and individual washouts remain possible.
def lane(offset):
    return sum(stone(-1160 + offset, y) for y in range(310, 980)) / 670


middle = (lane(-.25) + lane(.25)) / 2
if min(lane(-.75), lane(.75)) < middle + 40 or max(lane(-4.25), lane(4.25)) > 1:
    sys.exit("Missing paired tracks or paving escaped the high road")
for x in range(-1100, -500, 5):
    ridge = 270*math.sin(x*.004)
    if not stone(x, ridge) or stone(x, ridge+7):
        sys.exit(f"Broken or over-wide western road at {x}")
print("Wagon tracks, road shoulders and keeper yards passed")
