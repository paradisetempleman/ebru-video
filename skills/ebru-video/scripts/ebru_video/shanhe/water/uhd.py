import ctypes as ct
import subprocess as sp
from pathlib import Path

import cv2 as cv

cv.setNumThreads(4)


def enc(dst, sz="3840x2160", rate=24):
    return sp.Popen(
        [
            "ffmpeg",
            "-n",
            "-v",
            "error",
            "-f",
            "rawvideo",
            "-pix_fmt",
            "rgb24",
            "-s",
            sz,
            "-r",
            str(rate),
            "-i",
            "-",
            "-an",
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
            "-preset",
            "veryfast",
            "-threads",
            "4",
            "-crf",
            "13",
            "-x264-params",
            "aq-mode=3:aq-strength=0.84:deblock=-1,-1:keyint=72",
            "-movflags",
            "+faststart",
            dst,
        ],
        stdin=sp.PIPE,
    )


detail = ct.CDLL(str(Path("lib/detail.dylib").resolve()))
detail.polish.argtypes = [ct.c_void_p] * 5 + [ct.c_int] * 3
detail.polish.restype = None


def finish(a, b, c, i):
    h, w = b.shape[:2]
    y = cv.cvtColor(b, cv.COLOR_RGB2GRAY)
    fine = cv.GaussianBlur(y, (7, 7), 1.08)
    coarse = cv.resize(
        cv.blur(cv.resize(y, (w // 4, h // 4), interpolation=cv.INTER_AREA), (3, 3)),
        (w, h),
        interpolation=cv.INTER_LINEAR,
    )
    out = b.copy()
    detail.polish(
        a.ctypes.data,
        out.ctypes.data,
        c.ctypes.data,
        fine.ctypes.data,
        coarse.ctypes.data,
        w,
        h,
        i,
    )
    return out


def close(p):
    p.stdin.close()
    assert p.wait() == 0
