import ctypes as ct
from functools import lru_cache

import cv2 as cv
import lake
import numpy as np
import palette
import wind37
from finish import grade
from look import camera, finale, skyMatrix, tracks
from uhd import finish

opt = ct.CDLL("lib/一水.dylib")
opt.terrain(ct.c_void_p(lake.mountain.ctypes.data))
opt.clear89.argtypes = [ct.c_void_p] * 4 + [ct.c_float]
opt.clear89.restype = None


@lru_cache(3)
def base(i):
    t = (finale.elapsed(i) + 15) / 24
    if i >= 715:
        cfg = finale.view(i)
    else:
        x, y, k, _c = tracks[i, 2:6]
        cfg = np.array([x, y, k, 0.0], "f")
    a, b = wind37.frame(t)
    p = np.empty((1080, 1920, 3), "u1")
    opt.clear89(p.ctypes.data, a.ctypes.data, b.ctypes.data, cfg.ctypes.data, t)
    return p


def colour(i, z):
    z = grade(z, i)
    w, h = 1920, 1080
    a = np.empty_like(z)
    uv = np.ascontiguousarray(skyMatrix() @ np.linalg.inv(camera(i)), dtype="f")
    t = (finale.elapsed(i) + 15) / 24
    tx = 1.5 * (704 - 3.32 + 0.97 * (t - 33.625))
    ty = 1.5 * (151 - 37.7 * np.clip((t - 31.45) / 7.97, 0, 1))
    g = cv.cvtColor(z, cv.COLOR_RGB2GRAY)
    b = cv.resize(
        cv.GaussianBlur(cv.resize(g, (w // 5, h // 5), interpolation=3), (0, 0), 2.3),
        (w, h),
        interpolation=cv.INTER_CUBIC,
    )
    palette.lib.palette(
        z.ctypes.data,
        a.ctypes.data,
        b.ctypes.data,
        uv.ctypes.data,
        tx,
        ty,
        1.0,
        3,
        w,
        h,
    )
    return a


lib = ct.CDLL("lib/渡光.dylib")
lib.transition.argtypes = [ct.c_void_p] * 6 + [ct.c_int]
lib.transition.restype = None


def resolve(i, z):
    if i <= 678 or i >= 757:
        return z
    q = colour(i, finish(base(i - 1), base(i), base(i + 1), i))
    f = cv.GaussianBlur(q, (9, 9), 1.41)
    d = cv.resize(
        cv.GaussianBlur(cv.resize(q, (320, 180), interpolation=3), (0, 0), 3.6),
        (1920, 1080),
        interpolation=cv.INTER_CUBIC,
    )
    m = np.ascontiguousarray(np.linalg.inv(camera(i)), "f")
    out = np.empty_like(z)
    lib.transition(*(v.ctypes.data for v in (z, q, f, d, out, m)), i)
    return out


from lake import S


def bridge(x, y, i):
    # Match residual camera motion at handover, before reaching the mountain.
    f = float(S(711, 732, i))
    if f <= 0:
        return x
    if f >= 1:
        return y

    def small(a):
        return cv.cvtColor(
            cv.resize(a, (960, 540), interpolation=cv.INTER_AREA), cv.COLOR_RGB2GRAY
        )

    dx, dy = cv.split(
        cv.calcOpticalFlowFarneback(small(x), small(y), None, 0.5, 4, 27, 5, 7, 1.5, 0)
    )

    def restore(d):
        return (
            cv.resize(
                cv.GaussianBlur(d, (0, 0), 4.5),
                (1920, 1080),
                interpolation=cv.INTER_CUBIC,
            )
            * 2
        )

    dx, dy = restore(dx), restore(dy)
    v, u = np.mgrid[:1080, :1920].astype("f")
    a = cv.remap(
        x, u - dx * f, v - dy * f, cv.INTER_CUBIC, borderMode=cv.BORDER_REFLECT
    )
    b = cv.remap(
        y,
        u + dx * (1 - f),
        v + dy * (1 - f),
        cv.INTER_CUBIC,
        borderMode=cv.BORDER_REFLECT,
    )
    return cv.addWeighted(a, 1 - f, b, f, 0)
