"""An original analytic pigment stencil. No image or font files required."""

import numpy as np

from .scene import colors, ease


def peaks(width, height):
    y, x = np.mgrid[:height, :width].astype("f")
    x /= width
    y /= height
    out = np.zeros((height, width, 4), "f")
    palette = colors("danxia") / 255
    for x0, top, span, base, slope in [
        (0.17, 0.32, 0.18, 0.79, -0.08),
        (0.81, 0.37, 0.20, 0.85, 0.05),
        (0.47, 0.025, 0.28, 0.82, -0.115),
        (0.62, 0.33, 0.25, 0.95, 0.09),
        (0.285, 0.52, 0.22, 0.96, -0.06),
    ]:
        t = (y - top) / (base - top)
        a = (x - x0 - slope * t - 0.016 * np.sin(8 * t)) / span
        fine = 0.014 * np.sin(53 * x + 9 * np.sin(14 * y)) + 0.008 * np.sin(
            51 * y + 12 * np.cos(45 * x + 7 * y)
        )
        q = t - abs(a) ** 1.23 * (0.84 - 0.1 * np.sin(10 * y)) + fine
        vein = (
            q
            + 0.12 * np.sin(7 * t + 3 * a) * t
            + 0.03 * np.sin(27 * t - 9 * q)
            + 0.012 * np.sin(47 * a + 19 * q)
        )
        coverage = ease(q * 32) * ease((1 - t + fine * 2) * 2.2) * ease((1 - y) * 14)
        blue = 0.5 + 0.48 * np.sin(23 * vein + 3 * a)
        dark = palette[0] + (palette[1] - palette[0]) * blue[:, :, None]
        green = palette[2] + (palette[3] - palette[2]) * blue[:, :, None]
        paint = dark + (green - dark) * ease((vein - 0.32) * 3)[:, :, None]
        fold = np.sin(47 * vein + 3 * np.sin(11 * t))
        gold = np.maximum(
            ease((0.115 - vein) * 48),
            ease((fold - 0.823) * 8) * (0.6 + 0.36 * np.cos(12 * t)),
        )
        mineral = paint + (palette[4] - paint) * gold[:, :, None]
        mineral += (0.095 * np.cos(74 * vein) + 0.038 * np.sin(129 * vein))[:, :, None]
        out *= 1 - coverage[:, :, None]
        out[:, :, :3] += np.clip(mineral, 0, 1) * coverage[:, :, None]
        out[:, :, 3] += coverage
    return out


def seal(width, height):
    """An original double mountain and meander mark in a broken vermilion rim."""
    import cv2 as cv

    y, x = np.mgrid[:height, :width].astype("f")
    x /= width
    y /= height
    grit = 0.017 * np.sin(47 * x + 5 * np.sin(21 * y)) + 0.008 * np.sin(81 * y - 6 * x)
    u = np.maximum(abs(x - 0.5), abs(y - 0.5)) + grit
    alpha = ease((0.47 - u) * 25)
    marks = np.zeros_like(x)
    for line in [
        [(0.19, 0.56), (0.36, 0.29), (0.51, 0.48), (0.663, 0.23), (0.825, 0.56)],
        [
            (0.18, 0.64),
            (0.6, 0.64),
            (0.73, 0.69),
            (0.36, 0.78),
            (0.49, 0.82),
            (0.78, 0.82),
        ],
    ]:
        cv.polylines(
            marks,
            [np.int32(np.float32(line) * [width, height])],
            False,
            1,
            max(1, round(width * 0.065)),
        )
    cream = np.maximum(ease((0.022 - abs(u - 0.383)) * 48), marks)
    base = (
        np.float32([0.79, 0.128, 0.07])
        + (0.052 * np.sin(22 * x + 38 * y + grit * 154))[:, :, None]
    )
    shade = base + (np.float32([1, 0.9, 0.66]) - base) * cream[:, :, None]
    return np.dstack([shade * alpha[:, :, None], alpha])
