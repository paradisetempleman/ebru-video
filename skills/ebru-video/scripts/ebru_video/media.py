"""FFmpeg I/O. No downloads and no arbitrary filter or shell arguments."""

import hashlib
import json
import shutil
import subprocess
import tempfile
from contextlib import contextmanager
from pathlib import Path

import cv2 as cv
import numpy as np

from .scene import check


def tools():
    for exe in ("ffmpeg", "ffprobe"):
        check(shutil.which(exe), f"{exe} must be on PATH")
    text = subprocess.check_output(
        ["ffmpeg", "-hide_banner", "-encoders"], stderr=subprocess.STDOUT
    )
    check(b"libx264 " in text, "FFmpeg must include the libx264 encoder")


@contextmanager
def new_output(path):
    """Exclusive publication, including concurrent builds writing the same path."""
    path = Path(path).absolute()
    if path.exists():
        raise FileExistsError(f"{path.name} exists; choose a new filename")
    path.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=path.parent, prefix=".ebru-") as workspace:
        tmp = Path(workspace) / ("out" + path.suffix)
        yield tmp
        with tmp.open("rb") as source, path.open("xb") as target:
            shutil.copyfileobj(source, target)


def sha(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for b in iter(lambda: f.read(1024 * 1024), b""):
            h.update(b)
    return h.hexdigest()


def encode(path, frames, width, height, fps, count, audio=None):
    args = [
        "ffmpeg",
        "-hide_banner",
        "-nostdin",
        "-v",
        "error",
        "-xerror",
        "-n",
        "-f",
        "rawvideo",
        "-pix_fmt",
        "rgb24",
        "-s",
        f"{width}x{height}",
        "-r",
        str(fps),
        "-i",
        "pipe:0",
    ]
    if audio:
        args += [
            "-protocol_whitelist",
            "file",
            "-i",
            str(audio),
            "-map",
            "0:v:0",
            "-map",
            "1:a:0",
            "-af",
            f"apad,atrim=duration={count / fps:.9f}",
            "-ar",
            "48000",
            "-ac",
            "2",
            "-c:a",
            "aac",
            "-b:a",
            "192k",
        ]
    else:
        args += ["-an"]
    args += [
        "-vf",
        "scale=out_color_matrix=bt709:out_range=tv,format=yuv420p",
        "-colorspace",
        "bt709",
        "-color_trc",
        "bt709",
        "-color_primaries",
        "bt709",
        "-c:v",
        "libx264",
        "-threads",
        "4",
        "-crf",
        "15",
        "-preset",
        "veryfast",
        "-movflags",
        "+faststart",
        str(path),
    ]
    proc = subprocess.Popen(args, stdin=subprocess.PIPE)
    try:
        n = 0
        for rgb in frames:
            check(
                rgb.dtype == np.uint8 and rgb.shape == (height, width, 3),
                "invalid output frame",
            )
            proc.stdin.write(np.ascontiguousarray(rgb).tobytes())
            n += 1
        proc.stdin.close()
        check(proc.wait() == 0 and n == count, "incomplete video")
    finally:
        if proc.poll() is None:
            proc.kill()
        proc.wait()
        if not proc.stdin.closed:
            proc.stdin.close()


def inspect(filename):
    path = Path(filename).resolve(strict=True)
    check(path.suffix.lower() == ".mp4", "expected MP4")
    probe = ["ffprobe", "-v", "error", "-protocol_whitelist", "file", "-of", "json"]
    streams = json.loads(subprocess.check_output(probe + ["-show_streams", str(path)]))[
        "streams"
    ]
    vs = [v for v in streams if v["codec_type"] == "video"]
    check(len(vs) == 1, "expected one video stream")
    v = vs[0]
    fps = np.array(v["avg_frame_rate"].split("/"), dtype=float)
    check(fps.min() > 0, "invalid frame rate")
    rate = float(fps[0] / fps[1])
    frames = json.loads(
        subprocess.check_output(
            probe
            + ["-select_streams", "v:0", "-show_entries", "packet=pts_time", str(path)]
        )
    )["packets"]
    times = sorted(float(f["pts_time"]) for f in frames)
    check(
        len(times) > 0
        and np.allclose(times, np.arange(len(times)) / rate, atol=0.0001, rtol=0),
        "missing or discontinuous timestamps",
    )
    subprocess.run(
        [
            "ffmpeg",
            "-v",
            "error",
            "-nostdin",
            "-xerror",
            "-protocol_whitelist",
            "file",
            "-i",
            str(path),
            "-map",
            "0:v",
            "-map",
            "0:a?",
            "-f",
            "null",
            "-",
        ],
        check=True,
    )
    return {
        "width": v["width"],
        "height": v["height"],
        "fps": rate,
        "frames": len(times),
        "seconds": round(len(times) / rate, 6),
        "codec": v["codec_name"],
        "pixel_format": v["pix_fmt"],
        "audio": [a["codec_name"] for a in streams if a["codec_type"] == "audio"],
        "sha256": sha(path),
        "decode": "pass",
        "timestamps": "pass",
    }


def save(path, rgb):
    ok, buf = cv.imencode(path.suffix, cv.cvtColor(rgb, cv.COLOR_RGB2BGR))
    check(ok, "cannot encode still")
    path.write_bytes(buf.tobytes())
