import ctypes as ct
from functools import lru_cache
from pathlib import Path

import cv2 as cv
import lake
import numpy as np
import wind37

cv.setNumThreads(3)
lib = ct.CDLL(str(Path("lib/烟水.dylib").resolve()))
lib.panorama.argtypes = (
    [ct.c_void_p, ct.c_int, ct.c_int, ct.c_void_p, ct.c_void_p, ct.c_void_p]
    + [ct.c_float] * 4
    + [ct.c_int, ct.c_float]
)
lib.panorama.restype = None
lib.profile85.argtypes = [ct.c_void_p]
lib.profile85.restype = None


def profile():
    a = np.empty((2, 1920), "f")
    lib.profile85(a.ctypes.data)
    return a


lib.set83.argtypes = [ct.c_void_p]
lib.set83.restype = None
lib.current82.argtypes = [ct.c_void_p]
lib.current82.restype = None
lib.parcels.argtypes = [ct.c_void_p]
lib.parcels.restype = None
lib.terrain(ct.c_void_p(lake.mountain.ctypes.data))
raft, man = [
    cv.cvtColor(cv.imread("art/" + s + ".png", -1), cv.COLOR_BGRA2RGBA)
    for s in ("筏与竹篷", "舟人衣料")
]
lib.materials36(ct.c_void_p(raft.ctypes.data), ct.c_void_p(man.ctypes.data))


def elapsed(i):
    u = np.clip((i - 882.0) / 65, 0.0, 1.0)
    return float(i - 18 * u * u * (2 - u))


ref = lake.camera.copy()


def previous(i):
    if i < 759:
        return oldView(i)
    f = min(170, elapsed(i) - 759)
    a = int(f)
    x, y, z, an = ref[a, 2:6] * (1 - (f - a)) + ref[min(170, a + 1), 2:6] * (f - a)
    # A small truck out of the valley. The hull and painterly lake stay in one projection.
    u = np.clip((i - 852.0) / 94, 0.0, 1.0)
    ease = u * u * (3 - 2 * u)
    x += 8.2 * np.sin(np.pi * ease)
    y -= 3.91 * np.sin(np.pi * ease)
    z *= 1 - 0.012 * ease
    return np.float32([x, y, z, an])


def view(i):
    x, y, z, ang = previous(i)
    # Angle changes only while leaving or returning to the wide establishing position.
    # The same oblique view projects both banks of the paint and the raft.
    r = float(np.clip((1.735 - z) / 0.837, 0, 1))
    w = r * r * r * (10 + r * (-15 + 6 * r))
    return np.float32([x, y - 53 * w, z, ang + 0.169 * w])


oldView = lake.view
lake.view = view


@lru_cache(2)
def coat(i):
    with np.load(f"pigment{i}.npz", allow_pickle=False) as d:
        return d["layer"].astype("f")


def project(i, old=False):
    x, y, z, a = (previous if old else view)(i)
    c = np.cos(a)
    s = np.sin(a)
    return np.array(
        [
            [z, -640 * s * z / 1780, 640 - x * z + 640 * s * z * y / 1780],
            [0, z * (c - 360 * s / 1780), 360 - y * z * (c - 360 * s / 1780)],
            [0, -s * z / 1780, 1 + y * s * z / 1780],
        ]
    ) * np.array([[1.5], [1.5], [1.0]])


def expose(b, i):
    if i <= 748 or i >= 895:
        return b
    M = project(i + 1) @ np.linalg.inv(project(i))
    corners = np.float32([[[0, 0], [1920, 0], [0, 1080], [1920, 1080]]])
    amount = np.max(abs(cv.perspectiveTransform(corners, M) - corners)) * 0.17
    if amount < 0.55:
        return b
    count = min(6, int(amount / 1.78) + 1)
    out = b.astype("f") * 1.34
    total = 1.34
    for k in range(-count, count + 1):
        if k == 0:
            continue
        e = 0.122 * k / count * np.clip((i - 748) / 11.0, 0.0, 1.0)
        m = np.eye(3) + (M - np.eye(3)) * e
        weight = 1 - 0.28 * (k / count) ** 2
        out += weight * cv.warpPerspective(
            b, m, (1920, 1080), flags=cv.INTER_LINEAR, borderMode=cv.BORDER_REPLICATE
        )
        total += weight
    return np.clip(out / total + 0.5, 0, 255).astype("uint8")


def frame(i, field, transport, ink, warm=False):
    t = (elapsed(i) + 15) / 24
    w, h = 1920, 1080
    x, y, z, angle = view(i)
    b = np.zeros((h, w, 3), "uint8")
    # The settled ink is sampled on top of evolving height and velocity fields.
    if i < 805:
        j = 774 if i < 777 else 792
        k = 792 if j == 774 else 820
        a = cv.addWeighted(
            coat(j),
            1 - max(0, i + 15 - j) / (k - j),
            coat(k),
            max(0, i + 15 - j) / (k - j),
            0,
        )
    else:
        a = coat(820).copy()
    # Red and pearl densities occupy the same physical pigment sheet as landscape and calligraphy.
    area = a[(645 - 57) * 3 : (645 + 57) * 3, (964 - 61) * 3 : (964 + 79) * 3]
    area.fill(0)
    if ink is not None:
        a[(645 - 56) * 3 : (645 + 56) * 3, (964 - 56) * 3 : (964 + 56) * 3] = ink
    assert field.flags.c_contiguous and transport.flags.c_contiguous
    assert field.shape == (352, 576, 8) and transport.shape == (352, 576, 14)
    lib.current82(field.ctypes.data)
    lib.set83(transport.ctypes.data)
    movement = wind37.current(t)
    lib.parcels(movement.ctypes.data)
    surf, cap = wind37.frame(t)
    lib.panorama(
        b.ctypes.data,
        w,
        h,
        a.ctypes.data,
        surf.ctypes.data,
        cap.ctypes.data,
        x,
        y,
        z,
        t,
        2 if warm else 1,
        angle,
    )
    if warm:
        return
    b = expose(b, i)
    q = np.zeros(12, "f")
    lib.balance36(ct.c_void_p(q.ctypes.data))
    return b, q
