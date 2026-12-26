"""Integrate the stylus at 144 Hz. Compute fresh depth, surface light and settled layers."""

import ctypes as ct
import time
from pathlib import Path

import cv2 as cv
import numpy as np
import sea39
from continuity import tone
from render import lib, orbit, render
from uhd import close, enc, finish

cv.setNumThreads(3)
window = np.empty((420, 720, 4), "f")
trace = np.loadtxt("keys/针位.csv", delimiter=",", dtype="f").copy(order="C")
lib.bath38.argtypes = [ct.c_void_p, ct.c_void_p, ct.c_int]
lib.bath38.restype = None
lens = ct.CDLL(str(Path("lib/ocean41.dylib").resolve()))
lens.lens39.argtypes = [ct.c_void_p] * 5 + [ct.c_int]
lens.lens39.restype = None


def light(i, a, surface):
    b = np.empty_like(a)
    ocean = sea39.frame(i / 24)
    lens.lens39(
        a.ctypes.data,
        b.ctypes.data,
        surface.ctypes.data,
        trace.ctypes.data,
        ocean.ctypes.data,
        i,
    )
    return b


def main():
    begin = time.monotonic()
    p = enc(Path("bath.mp4"), "1920x1080")
    prev = prev2 = field = None
    for i in range(821):
        if i <= 748:
            z = tone(render(i, 1920), i)
            lib.bath38(window.ctypes.data, trace[i].ctypes.data, i)
            if i:
                frame = finish(prev2 if prev2 is not None else prev, prev, z, i - 1)
                img = light(i - 1, frame, field)
                p.stdin.write(img)
                if i - 1 in (
                    0,
                    9,
                    32,
                    45,
                    58,
                    69,
                    103,
                    121,
                    143,
                    192,
                    207,
                    264,
                    313,
                    356,
                    391,
                    419,
                    433,
                    450,
                    512,
                    584,
                    646,
                    651,
                    664,
                    674,
                    680,
                    700,
                    718,
                    725,
                ):
                    cv.imwrite(
                        f"stats/s{i - 1:03d}.jpg",
                        cv.resize(img, (576, 324), interpolation=3)[:, :, ::-1],
                        [1, 97],
                    )
            prev2, prev, field = prev, z, window.copy()
            if i == 748:
                close(p)
        else:
            orbit.update(i / 24)
            lib.render(None, 0, 0, i)
        if i in (774, 792, 820):
            a = np.empty((2160, 3840, 4), "f")
            lib.paintUHD(ct.c_void_p(a.ctypes.data), ct.c_int(i))
            assert np.isfinite(a).all()
            np.savez_compressed(f"pigment{i}.npz", layer=a.astype("f2"))
        if i % 12 == 0 or i == 820:
            print("paint", i, round(time.monotonic() - begin, 2), flush=True)


if __name__ == "__main__":
    main()
