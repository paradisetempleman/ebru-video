"""Command-line entry point. Input scenes are immutable."""

import argparse
import json
import subprocess
import sys
from pathlib import Path

import cv2 as cv
import numpy as np
import scipy

from . import __version__, media
from .film import Film
from .optics import View
from .scene import check, read_scene
from .scene import media as local


def build(path, width=None, grid=None):
    s = read_scene(path)
    if grid is not None:
        check(144 <= grid <= 2048, "grid must be in 144..2048")
        s["grid"] = grid
    width = width or s["width"]
    check(128 <= width <= 4096 and width % 2 == 0, "width must be even, 128..4096")
    check(
        128 <= round(width * s["height"] / s["width"] / 2) * 2 <= 4096,
        "output height must be in 128..4096",
    )
    sim = Film(s, path.resolve().parent)
    return s, sim, View(s, sim, width)


def frames(film, view, indices):
    for i in range(max(indices) + 1):
        film.step(i)
        if i in indices:
            yield view.render(i)


def operate(args):
    cmd = args.command
    cv.setNumThreads(3)
    if cmd == "shanhe":
        from .master import run

        return run(args.out, args.smoke, args.fish_color, args.splash)
    if cmd == "doctor":
        media.tools()
        if args.cine:
            from .cine.compiler import load

            for name in ("undersea", "boat", "koi"):
                load(name)
        return {
            "cine": "compiled" if args.cine else "not requested",
            "ebru": __version__,
            "python": sys.version.split()[0],
            "numpy": np.__version__,
            "scipy": scipy.__version__,
            "opencv": cv.__version__,
            "ffmpeg": "libx264",
            "ffprobe": "ok",
        }
    if cmd == "verify":
        return media.inspect(args.video)
    if cmd == "init":
        scene = Path(__file__).parent / "examples" / (args.preset + ".json")
        check(args.out.suffix.lower() == ".json", "expected .json output")
        with media.new_output(args.out) as p:
            p.write_bytes(scene.read_bytes())
        return {"scene": str(args.out), "template": args.preset}
    if cmd == "validate":
        s = read_scene(args.scene)
        Film(s, args.scene.resolve().parent)
        return {
            "name": s["name"],
            "frames": round(s["duration"] * s["fps"]),
            "events": len(s["events"]),
            "shots": len(s.get("shots", [])),
        }
    dest = args.out
    check(args.width is None or args.width > 0, "width must be positive")
    s, film, view = build(args.scene, args.width, args.grid)
    fps = s["fps"]
    count = round(s["duration"] * fps)
    with media.new_output(dest) as tmp:
        if cmd == "render":
            check(dest.suffix.lower() == ".mp4", "use an .mp4 output")
            media.tools()

            def render():
                for i, a in enumerate(frames(film, view, range(count))):
                    if i % fps == 0:
                        print(f"{i}/{count}", file=sys.stderr, flush=True)
                    yield a

            audio = (
                local(args.scene.resolve().parent, s["audio"]) if "audio" in s else None
            )
            media.encode(tmp, render(), view.width, view.height, fps, count, audio)
            info = media.inspect(tmp)
            check(
                (info["width"], info["height"], info["frames"], info["fps"])
                == (view.width, view.height, count, fps)
                and bool(audio) == bool(info["audio"]),
                "stream mismatch",
            )
            return info
        check(dest.suffix.lower() in (".jpg", ".png"), "use .jpg or .png")
        if cmd == "still":
            check(0 <= args.time <= s["duration"], "time outside clip")
            indices = [min(count - 1, int(args.time * fps))]
        else:
            check(2 <= args.count <= 24, "count must be 2..24")
            indices = np.unique(
                np.linspace(0, count - 1, min(count, args.count)).round().astype(int)
            ).tolist()
        shots = list(frames(film, view, indices))
        if cmd == "board":
            for z, i in zip(shots, indices):
                cv.rectangle(z, (0, 0), (83, 23), (14, 34, 43), -1)
                cv.putText(
                    z,
                    f"{i / fps:.2f}s",
                    (5, 16),
                    0,
                    0.46,
                    (253, 241, 220),
                    1,
                    cv.LINE_AA,
                )
            cols = min(4, len(shots))
            while len(shots) % cols:
                shots.append(np.zeros_like(shots[0]))
            image = np.vstack(
                [np.hstack(shots[j : j + cols]) for j in range(0, len(shots), cols)]
            )
        else:
            image = shots[0]
        media.save(tmp, image)
        return {
            "frames": indices,
            "grid": s["grid"],
            "resolution": list(image.shape[:2][::-1]),
        }


def main():
    parser = argparse.ArgumentParser(
        prog="ebru", description="Local water marbling renderer"
    )
    parser.add_argument("--version", action="version", version=__version__)
    sub = parser.add_subparsers(dest="command", required=True)
    sub.add_parser("doctor", help="check the environment").add_argument(
        "--cine", action="store_true", help="compile all bundled C++17 passes"
    )
    epic = sub.add_parser(
        "shanhe", help="render the complete 948-frame original scene, offline"
    )
    epic.add_argument("out", type=Path)
    epic.add_argument(
        "--smoke",
        action="store_true",
        help="render only the first 12 underwater exposures for installation checks",
    )
    epic.add_argument(
        "--fish-color", default="#AA3E21", help="hex RGB colour of the koi patches"
    )
    epic.add_argument(
        "--splash", type=float, default=0.91, help="water impact strength, 0..2"
    )
    init = sub.add_parser("init", help="copy a scene to edit")
    init.add_argument("preset", choices=["river", "bloom", "voyage"])
    init.add_argument("out", type=Path)
    sub.add_parser("verify", help="decode MP4 and check all timestamps").add_argument(
        "video", type=Path
    )
    sub.add_parser("validate", help="validate scene and source images").add_argument(
        "scene", type=Path
    )
    for cmd in ("still", "board", "render"):
        p = sub.add_parser(cmd)
        p.add_argument("scene", type=Path)
        p.add_argument("out", type=Path)
        p.add_argument("--width", type=int, default=320 if cmd == "board" else None)
        p.add_argument("--grid", type=int, help="long side of the simulation in cells")
        if cmd == "still":
            p.add_argument("--time", type=float, required=True)
        if cmd == "board":
            p.add_argument("--count", type=int, default=8)
    args = parser.parse_args()
    try:
        print(json.dumps(operate(args), ensure_ascii=False, indent=2, allow_nan=False))
    except (
        OSError,
        ValueError,
        KeyError,
        cv.error,
        subprocess.CalledProcessError,
    ) as exc:
        parser.exit(1, f"ebru: {exc}\n")
