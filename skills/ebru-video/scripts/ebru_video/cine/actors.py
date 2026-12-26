"""Camera-independent actor passes. All functions operate on RGB frames."""

import ctypes as ct
import math
from functools import lru_cache

import cv2 as cv
import numpy as np

from ..scene import check, colors
from .compiler import load


def smooth(a, b, x):
    v = np.clip((x - a) / (b - a), 0, 1)
    return v * v * (3 - 2 * v)


@lru_cache(maxsize=1)
def fishlib():
    l = load("koi")
    l.koi.argtypes = [ct.c_void_p, ct.c_int, ct.c_int, ct.c_void_p]
    l.koi.restype = ct.c_int
    l.caudal.argtypes = [ct.c_void_p] * 2
    l.caudal.restype = None
    return l


@lru_cache(maxsize=1)
def raftlib():
    l = load("boat")
    l.tip.argtypes = [ct.c_float, ct.c_void_p]
    l.tip.restype = None
    l.boat.argtypes = [
        ct.c_void_p,
        ct.c_int,
        ct.c_int,
        ct.c_void_p,
        ct.c_void_p,
        ct.c_int,
        ct.c_void_p,
        ct.c_void_p,
        ct.c_void_p,
    ]
    l.boat.restype = ct.c_int
    return l


def tip(phase):
    row = np.zeros(3, "f")
    raftlib().tip(phase, row.ctypes.data)
    return row


def vessel(
    rgb,
    centre,
    heading,
    length,
    phase,
    angle,
    surface,
    textures=(None, None),
    sun=0.63,
    exposure=0.75,
):
    """Rasterize the vessel and return the 12 pose measurements for verification."""
    h, w = rgb.shape[:2]
    check(
        0 < length and 0 <= exposure <= 2 and np.max(np.abs(centre)) < 1e6,
        "invalid placement",
    )
    check(
        rgb.shape == (h, w, 3)
        and rgb.dtype == np.uint8
        and rgb.flags.c_contiguous
        and rgb.flags.writeable,
        "expected writable, packed RGB",
    )
    side = surface.shape[0]
    check(
        2 <= side <= 4096 and surface.shape == (side, side, 3),
        "expected square height/slope field",
    )
    field = np.ascontiguousarray(surface, dtype="f")
    cfg = np.float32(
        [
            *centre,
            min(1120, length),
            heading,
            phase,
            angle,
            (sun - 0.5) * 1450,
            exposure,
        ]
    )
    check(
        cfg.shape == (8,)
        and np.isfinite(cfg).all()
        and -2 <= phase <= 7
        and np.isfinite(field).all(),
        "invalid boat pose",
    )
    refs = []
    for item, wh in zip(textures, [(2172, 724), (1536, 1024)]):
        refs.append(
            None if item is None else cv.resize(item, wh, interpolation=cv.INTER_AREA)
        )
    check(
        len(refs) == 2
        and all(
            t is None or (t.ndim == 3 and t.shape[2] == 4 and t.dtype == np.uint8)
            for t in refs
        ),
        "expected two RGBA texture slots",
    )
    r = np.zeros(12, "f")
    err = raftlib().boat(
        rgb.ctypes.data,
        w,
        h,
        cfg.ctypes.data,
        field.ctypes.data,
        side,
        *(a.ctypes.data if a is not None else None for a in refs),
        r.ctypes.data,
    )
    check(err == 0 and np.isfinite(r).all(), "boat render failed")
    return r


def jump(p, a, b, height):
    """The nose crosses the surface at p=0 and p=1, followed by the tail."""
    a = np.asarray(a, dtype=float)
    b = np.asarray(b, dtype=float)
    diff = b - a
    lateral = np.array([0.0, -4 * height])
    nose = a + diff * (1.65 * p - 0.65 * p * p) + lateral * (p * (1 - p))
    vel = diff * (1.65 - 1.3 * p) + lateral * (1 - 2 * p)
    direction = math.atan2(vel[1], vel[0])
    if diff[0] < 0:
        direction = math.pi - direction
    direction += 0.12 * math.exp(-(((p - 0.65) / 0.175) ** 2)) - 0.2 * math.exp(
        -(((p - 1.06) / 0.14) ** 2)
    )
    return nose, direction


def fish_rgba(length, p, angle, phase=0, color="#D43D19"):
    check(
        np.isfinite([length, p, angle, phase]).all() and 0 < length <= 4096,
        "invalid fish pose",
    )
    # Work in a nose-centred square, using oversampling for small animals.
    size = int(min(1900, max(192, round(length * 3.15))))
    rgba = np.zeros((size, size, 4), "u1")
    scale = size / 2.28
    v = np.float32(
        [p, scale, angle, phase, 1.0, *colors([color])[0], size / 2, size / 2]
    )
    code = fishlib().koi(rgba.ctypes.data, size, size, v.ctypes.data)
    check(code == 0, "koi render failed")
    side = round(length * 2.28)
    check(side > 0, "fish below one pixel")
    side = min(side, 2500)
    # Convert to premultiplied colour before reducing fin coverage.
    rgba[:, :, :3] = cv.multiply(
        rgba[:, :, :3], np.repeat(rgba[:, :, 3:], 3, axis=2), scale=1 / 255
    )
    return cv.resize(rgba, (side, side), interpolation=cv.INTER_AREA)


def composite(img, rgba, center, dim=1.0, mirror=False):
    h, w = img.shape[:2]
    a, b = rgba.shape[:2]
    x, y = np.rint(np.asarray(center) - np.array([b, a]) * 0.5).astype(int)
    l, r = max(0, x), min(w, x + b)
    u, d = max(0, y), min(h, y + a)
    if r <= l or d <= u:
        return
    q = rgba[u - y : d - y, l - x : r - x].astype("f")
    target = img[u:d, l:r]
    opacity = q[:, :, 3:] * np.float32(dim / 255)
    if mirror:
        target[:] = np.uint8(target * (1 - opacity) + np.float32([4, 33, 40]) * opacity)
    else:
        target[:] = np.uint8(
            np.clip(target * (1 - opacity) + q[:, :, :3] * dim + 0.5, 0, 255)
        )


def koi(img, p, a, b, length, height, phase=0, color="#D43D19"):
    if p < -0.13 or p > 1.51:
        return
    nose, angle = jump(p, a, b, height)
    tex = fish_rgba(length, p, angle, phase, color)
    left = b[0] < a[0]
    if left:
        tex = tex[:, ::-1]
    # Contact shadow follows the projection of the fish on the lake.
    z = float(smooth(-0.05, 0.32, p) * smooth(1.42, 1.03, p))
    sh = cv.resize(tex[:, :, 3], None, fx=0.26, fy=0.26, interpolation=cv.INTER_AREA)
    sh = cv.GaussianBlur(sh, (0, 0), max(0.62, length * 0.009))
    shadow = np.zeros_like(tex)
    shadow[:, :, 3] = cv.resize(sh, tex.shape[:2][::-1])
    composite(
        img,
        shadow,
        nose + [-length * 0.052, height * z * 0.79 + length * 0.06],
        0.22,
        True,
    )
    # Lens diffusion, and light returned through the near layer of water.
    tex = cv.GaussianBlur(tex, (0, 0), max(0.46, length * 0.0018))
    composite(img, tex, nose, 0.955)


def impact(rgb, center, age, scale, seed=37, energy=1.0):
    """Refract the existing pigment and the lake together on contact."""
    if not 0 < age < 1.1 or energy == 0:
        return
    h, w = rgb.shape[:2]
    rad = scale * (0.32 + 0.97 * age)
    x, y = center
    a, b = max(0, int(x - rad) - 2), min(w, int(x + rad) + 2)
    c, d = max(0, int(y - rad) - 2), min(h, int(y + rad) + 2)
    if b <= a or d <= c:
        return
    Y, X = np.mgrid[c:d, a:b].astype("f")
    u = (X - float(x)) / scale
    v = (Y - float(y)) / scale * 1.38
    theta = np.arctan2(v, u)
    r = np.hypot(u, v) + 0.001
    rough = 0.027 * np.sin(theta * 5 + phase_angle(seed) + 6 * r) + 0.009 * np.sin(
        theta * 17 + 5 * age
    )
    dist = r * (1 + rough) + 0.007 * np.sin(38 * u + 7 * v)
    gain = energy * smooth(0, 0.065, age) * smooth(1.08, 0.15, age)
    q = dist - 0.82 * age
    bend = np.exp(-np.square(q / 0.047)) * np.sin(q * 57) + 0.41 * np.exp(
        -np.square((q + 0.108) / 0.056)
    ) * np.sin(49 * q)
    charge = (
        gain
        * bend
        * (
            0.47
            + 0.23 * np.sin(9 * theta - 4.2 * age + 6 * r)
            + 0.23 * np.sin(31 * u - 23 * v)
        )
    )
    mx = (X - a + scale * 0.021 * u / r * charge).astype("f")
    my = (Y - c + scale * 0.014 * v / r * charge).astype("f")
    tile = rgb[c:d, a:b]
    res = cv.remap(tile, mx, my, cv.INTER_LINEAR, borderMode=cv.BORDER_REFLECT)
    energy = charge * (
        0.52 + 0.31 * np.sin(theta * 3 + age * 8) - 0.16 * np.cos(theta * 9)
    )
    tile[:] = np.uint8(
        np.clip(res + np.float32([75, 92, 93]) * energy[..., None], 0, 255)
    )


def phase_angle(seed):
    return (int(seed) % 97) * 0.064774


def spray(rgb, center, age, scale, seed=37, energy=1.0):
    if not 0 < age < 0.66 or energy <= 0:
        return
    h, w = rgb.shape[:2]
    x0, y0 = center
    r = scale * 0.69
    l, u = max(0, int(x0 - r)), max(0, int(y0 - r))
    b, d = min(w, int(x0 + r)), min(h, int(y0 + r))
    if l >= b or u >= d:
        return
    layer = np.zeros((d - u, b - l), "f")
    rng = np.random.default_rng(int(seed) % 2**32)
    for a, p, v, duration, birth, radius in rng.random((390, 6)):
        t = age - birth * 0.089
        life = 0.14 + 0.33 * duration
        if not 0 <= t < life:
            continue
        theta = a * math.tau
        reach = 0.047 + t * (0.163 + 0.81 * v)
        x = x0 + scale * (reach * math.cos(theta) + 0.065 * t) - l
        y = (
            y0
            + scale
            * (0.64 * reach * math.sin(theta) - (2.77 + 1.75 * p) * t * (life - t))
            - u
        )
        vx = math.cos(theta) * v
        vy = math.sin(theta) * v * 0.64 - (life - 2 * t) * 3.4
        length = 0.006 * scale * (0.63 + radius)
        i, j = round(x), round(y)
        strength = float(smooth(life, 0.54 * life, t)) * (0.25 + 0.75 * p)
        cv.line(
            layer,
            (i, j),
            (round(x + vx * length), round(y + vy * length)),
            strength,
            max(1, round(scale * 0.01 * radius**2)),
            cv.LINE_AA,
        )
    softness = max(0.48, scale * 0.0018)
    spark = cv.GaussianBlur(layer, (0, 0), softness)
    glow = cv.GaussianBlur(layer, (0, 0), softness * 3.7)
    shade = np.roll(glow, 2, 0)
    tile = rgb[u:d, l:b]
    tile[:] = np.uint8(
        np.clip(
            tile * (1 - 0.59 * shade[..., None])
            + energy
            * (spark * 0.72 + glow * 0.26)[..., None]
            * np.float32([239, 247, 244]),
            0,
            255,
        )
    )


def leap(
    rgb,
    p,
    a,
    b,
    length,
    height,
    phase=0.0,
    color="#D43D19",
    splash=1.0,
    seed=39,
    trail=None,
    anchor=None,
):
    """A nose flight lasts one phase unit. Tail and entry wake finish later."""
    for pos, delay, energy in ((a, -0.01, 0.84), (b, 0.954, 1.0), (b, 1.28, 0.55)):
        impact(rgb, pos, p - delay, length, seed + round(61 * delay), energy * splash)
    if trail and 0.26 < p < 0.865:
        nose, ang = jump(p, a, b, height)
        start = np.array(a if anchor is None else anchor, dtype=float)
        args = np.float32([p, length, ang, phase, 1, 0, 0, 0, 0, 0])
        end = np.zeros(2, "f")
        fishlib().caudal(args.ctypes.data, end.ctypes.data)
        if b[0] < a[0]:
            end[0] *= -1
        delta = nose + end - start
        life = smooth(0.26, 0.46, p) * smooth(0.865, 0.704, p)
        delta *= 1 - smooth(0.704, 0.86, p) * 0.93
        flex = np.array([-delta[1], delta[0]]) * 0.165 * math.sin(11 * p)
        col = colors([trail])[0]
        layer = np.zeros_like(rgb)
        alpha = np.zeros(rgb.shape[:2], "u1")
        for f in np.linspace(
            0, 1, min(2048, max(56, int(np.linalg.norm(delta) * 0.91)))
        ):
            x, y = np.rint(start + delta * f + 4 * f * (1 - f) * flex).astype(int)
            w = max(
                1, round(length * life * (0.005 * (1 - f) ** 2 + 0.005 + 0.001 * f**4))
            )
            cv.circle(
                layer, (x, y), w, tuple((col * (0.81 + 0.3 * f)).astype(float)), -1
            )
            cv.circle(alpha, (x, y), w, round(210 * life * (1 - 0.45 * f**3)), -1)
            cv.circle(
                layer,
                (x - w // 3, y),
                max(1, w // 6),
                tuple((col + [43, 58, 26]).astype(float)),
                -1,
            )
        k = max(0.55, length * 0.002)
        q = cv.GaussianBlur(alpha, (0, 0), k).astype("f")[:, :, None] / 255
        rgb[:] = np.uint8(rgb * (1 - q) + cv.GaussianBlur(layer, (0, 0), k) * q)
    koi(rgb, p, a, b, length, height, phase, color)
    for pos, delay, energy in (
        (a, -0.02, 1.0),
        (a, 0.26, 0.63),
        (b, 0.938, 0.95),
        (b, 1.25, 1.0),
    ):
        spray(rgb, pos, p - delay, length, seed + round(120 * delay), energy * splash)
