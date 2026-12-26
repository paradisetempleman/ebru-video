"""A fixed, executable shooting script for One Needle, Mountains and Rivers."""

import json
import os
import shutil
import subprocess
import sys
from pathlib import Path

import cv2 as cv

from . import media
from .scene import check, colors

ROOT = Path(__file__).resolve().parent / "shanhe"
ART = {
    "bath3": (941, 1672, 3),
    "bloom3": (941, 1672, 3),
    "land4": (941, 1672, 3),
    "river": (941, 1672, 3),
    "lantern4": (1222, 1287, 4),
    "ink9": (1536, 1024, 3),
    "seal9": (1254, 1254, 3),
    "山口原始静帧": (724, 2172, 3),
    "筏与竹篷": (724, 2172, 4),
    "舟人衣料": (1024, 1536, 4),
}
KEYS = ("针位.csv", "运镜.csv")


def resources():
    files = []
    for name, shape in ART.items():
        f = ROOT / "art" / (name + ".png")
        img = cv.imread(str(f), cv.IMREAD_UNCHANGED)
        check(
            img is not None and img.shape == shape and str(img.dtype) == "uint8",
            f"bad texture {name}",
        )
        files.append(f)
    for name in KEYS:
        f = ROOT / "keys" / name
        check(f.is_file(), f"missing {name}")
        files.append(f)
    return files


def isolated_env():
    env = os.environ.copy()
    # Use exactly the installation from which the parent CLI was launched.
    env.update(
        PYTHONPATH=str(ROOT.parents[1]),
        PYTHONDONTWRITEBYTECODE="1",
        PYTHONNOUSERSITE="1",
    )
    return env


def execute(root, script, work):
    subprocess.run(
        [sys.executable, "-B", str(root / script)],
        cwd=work,
        env=isolated_env(),
        stdout=sys.stderr,
        check=True,
    )


def run(destination, check_only=False, fish_color="#AA3E21", splash=0.91):
    media.tools()
    check(
        sys.platform in ("linux", "darwin"),
        "macOS or Linux with a C++17 compiler required",
    )
    check(shutil.which("clang++") or shutil.which("g++"), "missing clang++ or g++")
    colors([fish_color])
    check(0 <= splash <= 2, "splash must be in [0,2]")
    dest = Path(destination).absolute()
    check(dest.suffix.lower() == ".mp4", "choose a new .mp4 output")
    with media.new_output(dest) as target:
        work = target.parent
        for folder in ("art", "keys", "stats", "lib"):
            (work / folder).mkdir()
        files = resources()
        for f in files:
            shutil.copyfile(f, work / f.relative_to(ROOT))
        (work / "settings.json").write_text(
            json.dumps({"fish_color": fish_color, "splash": splash})
        )
        execute(ROOT, "build.py", work)
        if check_only:
            # The smoke test renders an actual short passage. No external frames are read.
            execute(ROOT, "probe.py", work)
            expected = 12
        else:
            execute(ROOT, "ink/draw.py", work)
            execute(ROOT, "water/compose.py", work)
            expected = 948
        (work / "shanhe.mp4").rename(target)
        report = media.inspect(target)
        check(
            (
                report["width"],
                report["height"],
                report["fps"],
                report["frames"],
                report["audio"],
            )
            == (1920, 1080, 24, expected, []),
            "failed master format check",
        )
        report.update(
            template="shanhe",
            mode="smoke" if check_only else "full",
            source_assets=len(files),
        )
        return report
