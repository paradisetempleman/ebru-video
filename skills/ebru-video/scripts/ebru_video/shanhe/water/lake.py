import ctypes as ct
from pathlib import Path

import cv2 as cv
import numpy as np

cv.setNumThreads(3)


def S(a, b, x):
    u = np.clip((x - a) / (b - a), 0, 1)
    return u * u * (3 - 2 * u)


mountain = np.ascontiguousarray(
    cv.imread("art/山口原始静帧.png")[:, :, ::-1], dtype="f"
)
grade = ct.CDLL(str(Path("lib/ocean41.dylib").resolve()))
grade.grade39.argtypes = [ct.c_void_p, ct.c_int]
grade.grade39.restype = None
camera = np.loadtxt("keys/运镜.csv", delimiter=",")


def view(i):
    if i >= 759:
        return np.ascontiguousarray(camera[i - 759, 2:6], dtype="f")
    t = (i + 15) / 24
    r = 0.235
    a = np.clip((t - 30.25) / 2.75, 0, 1)

    def begin(x):
        return 0.5 * (x - r / np.pi * np.sin(np.pi * x / r)) / (1 - r)

    s = begin(a) if a < r else 1 - begin(1 - a) if a > 1 - r else (a - r / 2) / (1 - r)
    z = 3.88 * np.exp(np.log(0.823 / 3.88) * s)
    ex = 77.6 + (0.823 * 412 - 77.6) * s
    ey = 364.72 - 75 * z - (364.72 - 360 * 0.823) * S(0.15, 1, a)
    return np.float32(
        [
            964 - ex / z,
            645 - ey / z - 75 * S(0.49, 1, a),
            z,
            np.arccos(0.772) * S(31.09, 32.98, t),
        ]
    )
