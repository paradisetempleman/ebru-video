import ctypes as ct
from pathlib import Path

from finish28 import grade
from path import *

lib = ct.CDLL(str(Path("lib/skyplate.dylib").resolve()))
lib.init.argtypes = [ct.c_void_p] * 8
lib.render.argtypes = [ct.c_void_p, ct.c_int, ct.c_int, ct.c_int]
lib.init.restype = lib.render.restype = None


def load(p):
    return cv.resize(
        cv.cvtColor(cv.imread(p), cv.COLOR_BGR2RGB),
        (1920, 1080),
        interpolation=cv.INTER_CUBIC,
    )


tex = [load("art/bath3.png"), load("art/bloom3.png"), load("art/river.png")]
for f in ["lantern4"]:
    b = cv.cvtColor(cv.imread("art/" + f + ".png", -1), cv.COLOR_BGRA2RGBA)
    tex.append(b)
tex.append(tex[-1])
rng = np.random.default_rng(3403)
n = np.zeros((1024, 1024), "f")
for k, amp in [
    (8, 0.47),
    (26, 0.34),
    (74, 0.19),
    (156, 0.11),
    (512, 0.054),
    (1024, 0.043),
]:
    n += (
        cv.resize(
            rng.standard_normal((k, k), dtype="f"),
            n.shape,
            interpolation=cv.INTER_CUBIC,
        )
        * amp
    )
r = np.minimum(np.arange(1024), 1024 - np.arange(1024))
n *= np.clip(r / 56, 0, 1)[:, None] * np.clip(r / 56, 0, 1)
parcels = bind()
assert parcels.shape[1] == 12
lib.init(*[b.ctypes.data for b in tex + [n, tracks, dynamics]])
lib.bindpaint(ct.c_void_p(parcels.ctypes.data), ct.c_int(len(parcels)))
lib.lastStation.restype = ct.c_int


def S(a, b, x):
    x = np.clip((x - a) / (b - a), 0, 1)
    return x * x * (3 - 2 * x)


import chop
import orbit
import pen
from ebru_video.cine import dive

lib.bindWaves(ct.c_void_p(orbit.data.ctypes.data))
lib.linkwater(ct.c_void_p(dive.glass.ctypes.data))
writing = pen.material()
seal = chop.seal()
import pearl

white = pearl.threads(seal)
lib.bindPearl(ct.c_void_p(white.ctypes.data), ct.c_int(len(white)))
lib.loadText(
    ct.c_void_p(writing.ctypes.data),
    ct.c_int(len(writing)),
    ct.c_void_p(seal.ctypes.data),
)


def render(i, W=1920, raw=None):
    t = i / 24
    H = W * 9 // 16
    im = np.empty((H, W, 3), "uint8")

    orbit.update(t)
    dive.optics(t, tracks[4 * i])
    if 32 <= i < 752:
        lib.render(im.ctypes.data, W, H, i)
    else:
        lib.render(None, 0, 0, i)
    assert lib.lastStation() <= 4 * i
    if i >= 750:
        if i < 752:
            return grade(np.ascontiguousarray(im), t, *tracks[4 * i, 3:6])
        return None
    if 2.15 < t < 26.85:
        q = W / 1280
        yy = np.arange(H, dtype="f")[:, None] / q
        focus = 386 - 40 * S(4, 7, t) + 60 * S(22, 24, t)
        a = (
            np.clip((abs(yy - focus) - 232) / 213, 0, 1) ** 1.55
            * 0.28
            * S(2.15, 2.83, t)
            * S(26.85, 24.5, t)
        )
        aa = np.broadcast_to(a, (H, W)).astype("f")
        im = cv.blendLinear(cv.GaussianBlur(im, (0, 0), 1.18 * q), im, aa, 1 - aa)
    if t < 2.36:
        im = dive.compose(im, t, density=1.04, bubbles=0.94)
    im = grade(np.ascontiguousarray(im), t, *tracks[4 * i, 3:6])
    return im
