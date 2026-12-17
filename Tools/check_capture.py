"""Compare rendered GrassLab frames and validate counts after every representation change."""
from pathlib import Path
import re
import sys

from PIL import Image, ImageChops, ImageStat


def require(valid, message):
    if not valid:
        raise SystemExit(message)


def check(folder):
    log = (folder / "game.log").read_text(encoding="utf-8-sig", errors="replace")
    require(not re.search(r"Log\w+: (Error|Fatal):|Ensure condition failed|Failed to compile Material", log),
            "Inspect the private engine log")
    counts = {n: (int(a), int(b)) for n, a, b in re.findall(r"GrassLab (\w+) (\d+) tufts (\d+) cards", log)}
    frames = {}
    total = 208 * 192
    for name in ("Controls", "Adaptive", "Tint", "Blades", "Cards", "Hills"):
        require(name in counts and sum(counts[name]) == total, f"Incorrect population at {name}")
        with Image.open(folder / (name + ".png")) as im:
            require(im.size == (1920,1080), "Use full HD")
            frames[name] = im.convert("RGB")
    require(counts["Blades"] == (total, 0) and counts["Cards"] == (0, total), "Missing detail switch")
    require(counts["Adaptive"] == counts["Tint"] != counts["Hills"] and min(counts["Adaptive"]) > 1000,
            "Camera did not switch grass detail")
    base = frames["Adaptive"]
    require(min(ImageStat.Stat(base).stddev) > 10, "Empty meadow")
    require(sum(ImageStat.Stat(ImageChops.difference(frames["Controls"], base).crop((0,985,1920,1080))).mean)>30,
            "Missing HUD")
    blue = ImageChops.subtract(frames["Tint"], base).getchannel("B")
    mask = blue.point(lambda v: 255 if v>32 else 0)
    require(mask.histogram()[255] > 10000, "Distant blue card overlay missing")
    diff = ImageChops.difference(base, frames["Blades"])
    mae = sum(ImageStat.Stat(diff, mask).mean)/3
    require(mae < 17, "Distant grass differs from the blade reference")
    print(f"Checked six frames and {total} clumps. Highlighted pixel RGB MAE {mae:.2f}/255.")


if __name__ == "__main__":
    check(Path(sys.argv[1]))
