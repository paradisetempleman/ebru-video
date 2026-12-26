"""Time-dependent pigment, applied in water coordinates at both camera scales."""

import json
from pathlib import Path

import cv2 as cv
import numpy as np
from ebru_video.cine import actors
from lake import S
from look import camera

settings = json.loads(Path("settings.json").read_text())

Y, X = np.mgrid[-224:224, -224:224].astype("f") * 0.25
radius = np.maximum(np.abs(X), np.abs(Y))


def blur(z, k):
    return cv.GaussianBlur(z, (0, 0), k)


def bell(z):
    return np.exp(-z * z)


def lookup(z, x, y):
    return cv.remap(
        z,
        x.astype("f"),
        y.astype("f"),
        cv.INTER_LINEAR,
        borderMode=cv.BORDER_REFLECT_101,
    )


def carry(z, u, v):
    return lookup(z, 224 + 4 * (X - u), 224 + 4 * (Y - v))


def mix(a, b, s):
    return a + (b - a) * s[..., None]


def channels():
    # The carved negative space is read from an unanimated authoring sheet.
    a = cv.imread("art/seal9.png", 0)[130:1129, 126:1125]
    a = cv.resize(a, (384, 384), interpolation=cv.INTER_AREA)
    _, lab, stats, _ = cv.connectedComponentsWithStats(np.uint8(a > 165))
    ids = np.nonzero((stats[:, 4] > 38) & (stats[:, 0] > 0) & (stats[:, 1] > 0))[0]
    mask = np.float32(np.isin(lab, ids[ids > 0]))
    return blur(cv.dilate(mask, np.ones((3, 3), "u1")), 0.81)


white = channels()
rng = np.random.default_rng(9364)


def noise(n):
    return cv.resize(
        rng.standard_normal((n, n), dtype="f"), X.shape, interpolation=cv.INTER_CUBIC
    )


fibre = noise(90) * 0.14 + noise(43) * 0.21 + noise(20) * 0.35 + noise(8) * 0.55
tint = noise(128) * 0.1 + noise(32) * 0.34 + noise(13) * 0.4 + noise(6) * 0.6
grain = noise(448)


def smear(i, waves):
    # Back-trace through the same field sampled by the sky reflection.
    field = lookup(waves, (X + 1134) * 0.4, (Y + 705) * 0.4)
    h, nx, ny, hf, u, v, du, dv = cv.split(field)
    j = i - 655
    wet = S(654, 670, i) ** 0.83
    settle = S(679, 707, i)
    residue = 1 - settle
    root = S(655, 665, i)
    S(666, 677, i)
    dx = X + (1 - root) * 25 + residue * 6
    dy = Y + residue * 1.2
    # The wake passes through the loose red before it reaches the pale streaks.
    d = np.hypot(X - 99, (Y - 25) * 1.26)
    wake = (
        bell((d - 5.72 * (i - 668)) / 21) * np.sin(0.34 * d - 1.68 * j) * S(702, 686, i)
    )
    phase = 0.086 * j + 0.044 * dx + 0.064 * dy
    bend = (
        1.85 * wake
        + 0.61 * h
        + du * 2.8
        + u * 1.7
        + 0.86 * np.sin(phase)
        + 0.32 * fibre
    )
    x = (
        dx
        - (4.2 * residue + 0.82)
        * np.sin(0.136 * dy + 0.055 * j + 0.32 * np.sin(0.16 * dx))
        - 0.65 * bend
    )
    y = dy + 0.135 * residue * dx - 1.27 * bend - 0.72 * v - 1.74 * dv
    # A S-shaped shear opens, tears and then relaxes across the long axis.
    for px, py, twist, span in [
        (12, 5, -1.49, 21),
        (-25, -9, 1.29, 13),
        (-8, 17, -0.84, 12),
        (27, -12, 0.61, 16),
    ]:
        rx = x - px
        ry = y - py
        angle = (
            (twist * 0.79 + 0.12 * np.sin(phase))
            * bell(np.hypot(rx, ry) / span)
            * (residue + 0.08)
        )
        c = np.cos(angle)
        s = np.sin(angle)
        x = px + c * rx - s * ry
        y = py + s * rx + c * ry
    q = 0.21 * np.sin(0.66 * x + 0.3 * y + 0.9 * tint) + 0.33 * fibre
    x += residue * (2.3 * np.cos(0.34 * y + 0.18 * x + q) + 1.3 * q)
    y += residue * (1.85 * np.sin(0.22 * x - 0.12 * y + q) + 1.8 * q)
    scale = 0.068 + 0.918 * wet
    U = x / (scale * (1.47 - 0.47 * settle))
    V = y / (scale * (0.77 + 0.23 * settle))
    # Use a rounder, asymmetric load before the edges fill out.
    k = 2.25 + 9 * settle
    edge = 32 * (np.abs(U / 32) ** k + np.abs(V / 32) ** k) ** (1 / k)
    edge += q * (1.44 - 0.83 * settle) + 0.49 * tint
    mar = (
        0.49 * V
        + 2.6 * np.sin(0.13 * U + 0.14 * V + 0.26 * np.sin(0.27 * V))
        + 0.31 * tint
        + 0.33 * q
    )
    neck = (
        bell((V - 11 - 3 * np.sin(0.31 * U)) / (2.7 + 0.34 * np.cos(0.4 * V)))
        * S(6, 29, U)
        * residue
    )
    edge -= neck * 15
    edge += residue * bell((V - 4) / 5) * S(3, 22, U) * 14
    opacity = S(34, 30, edge) * S(654, 658, i)
    halo = (
        S(45, 29, edge + 2.5 * np.sin(mar + 0.88 * fibre))
        * (0.18 + 0.13 * np.sin(mar * 1.8))
        * S(654, 661, i)
    )
    outer = bell((edge - 34.5 + 1.35 * tint) / 1.4) * 0.26
    opacity = np.clip(opacity + 0.72 * halo + outer * S(654, 660, i), 0, 1) * (
        0.84 + 0.12 * settle
    )
    vein = (
        np.sin(mar)
        + 0.63 * np.cos(mar * 1.8 + 0.31 * tint)
        + 0.23 * np.sin(mar * 3.6 + 0.56 * fibre)
    )
    sheen = bell((vein - 0.69) / 0.18)
    red = np.float32([167, 37, 27]) + (
        vein[..., None] * [24, 16, 13] + sheen[..., None] * [41, 44, 34]
    ) * (0.59 + 0.41 * residue)
    red += (
        np.float32([1, 0.77, 0.66])
        * (0.79 * grain + 6 * tint + 5 * fibre + 7 * bend + 5 * hf)[..., None]
    )
    red += np.float32([19, 43, 39]) * bell((mar - 2) % 7 - 3.5)[..., None] * residue
    red += np.float32([26, 63, 49]) * bell((edge - 31.2) / 1.35)[..., None]
    # The opening of thin negatives depends on local stretch, not stroke order.
    w = S(678, 706, i)
    stretch = 1 - w
    ax = (
        U
        + 0.54 * bend
        + 0.76 * du
        + stretch * (6.13 * np.sin(0.23 * V + 0.16 * U) + 2.8 * vein)
    )
    ay = V + 0.43 * dv + stretch * (6 * np.cos(0.31 * U) + 3.1 * np.sin(mar))

    def pigment(p, q):
        return lookup(white, 192 + p * 7, 192 + q * 7) * S(
            28, 25, np.maximum(np.abs(p), np.abs(q))
        )

    pearl = pigment(ax, ay)
    fingers = pigment(
        ax + 0.82 * du + 0.29 * bend + 1.63 * stretch, ay - 0.5 * bend + 0.42 * tint
    )
    white_load = S(681, 709, i + stretch * (6 * vein + 2 * fibre) + 2 * ny)
    lace = blur((0.71 * pearl + 0.29 * fingers) * white_load, 0.8)
    motion = np.dstack((u, v, du, dv, nx, ny))
    return np.float32(red), np.float32(opacity), np.float32(lace), motion


class LakeInk:
    def __init__(self):
        self.body = self.wisp = self.letter = None

    def layer(self, i, field):
        red, opacity, lace, flow = smear(i, field)
        u, v, du, dv, _nx, _ny = cv.split(flow)
        new = np.dstack((red, opacity))
        if self.body is None:
            self.body = new
            self.wisp = new
            self.letter = lace
        wet = S(658, 677, i)
        k = 0.88 - 0.47 * wet
        self.body = k * new + (1 - k) * carry(self.body, 0.42 * u, 0.42 * v)
        self.wisp = (
            0.16 * new
            + 0.55 * carry(self.wisp, 1.44 * u + du, 1.44 * v + dv)
            + 0.29 * carry(self.wisp, 0.74 * u - du, 0.74 * v - dv)
        )
        self.letter = (
            0.46 * lace
            + 0.36 * carry(self.letter, 0.52 * u, 0.52 * v)
            + 0.18 * carry(self.letter, 1.35 * u - du, 1.35 * v - dv)
        )
        out = mix(self.body, self.wisp, S(18, 39, radius) * (0.22 + 0.26 * wet))
        out[:, :, :3] = mix(
            out[:, :, :3],
            np.float32([246, 225, 190]),
            np.clip(self.letter + 0.18 * (self.letter - blur(self.letter, 3)), 0, 1),
        )
        out[:, :, 3] *= S(55, 47, radius)
        return out.astype("f")


def closeup(b, i, layer):
    M = camera(i)
    mat = M @ np.array([[0.25, 0, 908], [0, 0.25, 589], [0, 0, 1.0]])
    tile = cv.warpPerspective(layer, mat, (1920, 1080), flags=cv.INTER_LINEAR)
    light = cv.cvtColor(b, cv.COLOR_RGB2GRAY).astype("f")
    film = (
        tile[:, :, :3]
        + (0.16 * (light - 149) + 0.38 * (light - blur(light, 3.4)))[..., None]
    )
    return np.uint8(np.clip(mix(b.astype("f"), film, tile[:, :, 3]) + 0.5, 0, 255))


def leap(i, b):
    if not 648 <= i < 703:
        return b
    M = camera(i)
    pts = cv.perspectiveTransform(np.float32([[[936, 646], [1063, 670]]]), M)[0]
    k = M[0, 0]
    p = (i - 650.7) / 18.85
    anchor = [
        np.interp(i, [657, 660, 663, 665], [936, 940, 955, 952]),
        np.interp(i, [657, 660, 663, 665], [646, 633, 624, 641]),
    ]
    actors.leap(
        b,
        p,
        *pts,
        104 * k,
        32 * k,
        phase=0.8,
        color=settings["fish_color"],
        splash=settings["splash"],
        seed=89,
        trail="#CA3712",
        anchor=cv.perspectiveTransform(np.float32([[anchor]]), M)[0, 0],
    )
    return b
