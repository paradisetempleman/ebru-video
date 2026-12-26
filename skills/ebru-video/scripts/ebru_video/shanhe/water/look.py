import ctypes as ct

import cv2 as cv
import finale
import numpy as np
from palette import skyMatrix

lib = ct.CDLL("lib/全片设色.dylib")
lib.filmGrade.argtypes = [ct.c_void_p] * 4 + [ct.c_float] * 3 + [ct.c_int] * 4
lib.filmGrade.restype = None
tracks = np.loadtxt("keys/针位.csv", delimiter=",", dtype="f")


def paint(i, b):
    b = np.ascontiguousarray(b)
    z = np.empty_like(b)
    h, w = b.shape[:2]
    if i < 715:
        x, y, k, c = tracks[i, 2:6]
        M = np.float64(
            [
                [k * 1.5, 0, 960 - x * k * 1.5],
                [0, k * 1.5 * c, 540 - y * k * 1.5 * c],
                [0, 0, 1],
            ]
        )
    else:
        M = finale.project(i)
    uv = np.ascontiguousarray(skyMatrix() @ np.linalg.inv(M), dtype="f")
    t = (finale.elapsed(i) + 15) / 24
    tx = 1.5 * (704 - 3.32 + 0.97 * (t - 33.625))
    ty = 1.5 * (151 - 37.7 * np.clip((t - 31.45) / 7.97, 0, 1))
    L = cv.cvtColor(b, cv.COLOR_RGB2GRAY)
    low = cv.resize(
        cv.GaussianBlur(
            cv.resize(L, (w // 5, h // 5), interpolation=cv.INTER_AREA), (0, 0), 2.3
        ),
        (w, h),
        interpolation=cv.INTER_CUBIC,
    )
    lib.filmGrade(
        b.ctypes.data,
        z.ctypes.data,
        low.ctypes.data,
        uv.ctypes.data,
        tx,
        ty,
        1.0,
        3,
        w,
        h,
        i,
    )
    return z


def camera(i):
    if i >= 715:
        return finale.project(i)
    x, y, k, c = tracks[i, 2:6]
    return np.float64(
        [
            [1.5 * k, 0, 960 - 1.5 * x * k],
            [0, 1.5 * k * c, 540 - 1.5 * y * k * c],
            [0, 0, 1],
        ]
    )
