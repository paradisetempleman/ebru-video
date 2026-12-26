"""A few entrained air pockets. Their specular rim and critical angle
are evaluated from the same projected eye direction, with a finite pupil."""

import cv2 as cv
import numpy as np


def scatter(b, t, rise, opacity):
    h, w = b.shape[:2]
    for x0, y0, r0, depth, speed, drift, phase in [
        (351, 481, 12, 0.34, 93, 7, 0.78),
        (375, 520, 3.4, 0.39, 97, 5, 1.6),
        (808, 526, 8.7, 0.68, 72, -8, 0.36),
        (841, 481, 3.6, 0.59, 82, -5, 0.77),
        (1112, 411, 22, 0.042, 113, 12, 0.6),
        (160, 351, 19, 0.09, 95, 13, 2.8),
        (727, 244, 4, 0.43, 53, 9, 2.7),
    ]:
        x = x0 + drift * t + 4.8 * np.sin(phase + 2.74 * t) + (x0 - 640) * rise * 0.62
        y = y0 - speed * t - 8.1 * np.cos(phase + 1.62 * t) + rise * (480 - 192 * depth)
        r = r0 * (1 + 0.166 * t + 0.49 * rise)
        z = abs(depth - (0.54 - 0.145 * np.exp(-(((t - 0.53) / 0.38) ** 2))))
        blur = 0.39 + z * z * 29
        x *= 3
        y *= 3
        r *= 3
        blur *= 2.45
        R = int(r + blur * 3.7 + 3)
        if x < -R or x > w + R or y < -R or y > h + R:
            continue
        lo, hi = max(0, int(x) - R), min(w, int(x) + R + 1)
        a, d = max(0, int(y) - R), min(h, int(y) + R + 1)
        yy, xx = np.mgrid[a:d, lo:hi].astype("f")
        u = (xx - x) / r
        v = (yy - y) / (r * (0.946 + 0.03 * np.sin(phase + t * 3.3)))
        q = np.hypot(u, v)
        edge = np.clip((1 - q) * r + 0.54, 0, 1)
        cosI = np.sqrt(np.maximum(0, 1 - q * q))
        cosT = np.sqrt(np.maximum(0, 1 - (1.333 * q) ** 2))
        rs = (1.333 * cosI - cosT) / (1.333 * cosI + cosT + 0.0001)
        rp = (cosI - 1.333 * cosT) / (cosI + 1.333 * cosT + 0.0001)
        F = 0.5 * (rs * rs + rp * rp)
        bend = np.clip(1 - 1.37 * (cosI - cosT), -0.46, 1)
        # Sample the current background, not a prepainted bead.
        refr = cv.remap(
            b,
            (x + u * r * bend).astype("f"),
            (y + v * r * bend).astype("f"),
            cv.INTER_LINEAR,
            borderMode=cv.BORDER_REFLECT,
        )
        sky = (
            np.exp(-(((q - 0.844) / 0.117) ** 2))
            * np.clip(-v + 0.21 * u, 0.0, 1.0) ** 3
        )
        rim = np.exp(-(((q - 0.91) / 0.067) ** 2)) * np.maximum(v - 0.21 * u, 0)
        highlight = np.exp(-((u + 0.365) ** 2 + (v + 0.53) ** 2) / 0.026)
        env = (
            np.float32([7, 44, 65])
            + np.float32([152, 205, 205]) * sky[..., None]
            + np.float32([100, 143, 114]) * rim[..., None]
        )
        color = (
            refr * (1 - F[..., None])
            + env * F[..., None]
            + np.float32([247, 232, 191]) * highlight[..., None] * 0.92
        )
        patch = b[a:d, lo:hi]
        delta = (color - patch) * edge[..., None]
        weight = (
            0.71
            * (
                1
                - 0.69
                * depth
                * opacity[int(np.clip(y, 0, h - 1)), int(np.clip(x, 0, w - 1))]
            )
            / (1 + 0.16 * blur)
        )
        patch += cv.GaussianBlur(delta, (0, 0), blur) * weight
