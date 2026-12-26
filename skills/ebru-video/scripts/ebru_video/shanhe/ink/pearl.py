"""White pigment is a mobile phase, with its own mass and tangent drift."""

import cv2 as cv
import numpy as np
from scipy.ndimage import distance_transform_edt as edt


def threads(sheet):
    rng = np.random.default_rng(68721)
    q = cv.GaussianBlur((255 - sheet).astype("f") / 255, (0, 0), 1.32)
    # Local normals distinguish core and outside strands of each wet stroke.
    distance = edt(q > 0.5) - edt(q <= 0.5)
    sy, sx = np.gradient(cv.GaussianBlur(distance, (0, 0), 2.2))
    y, x = np.nonzero(q > 0.018)
    n = 4
    w = np.repeat(q[y, x], n) * 9.9225 / (n * 5.96 * 5.93)
    ax = np.repeat(sx[y, x], n)
    ay = np.repeat(sy[y, x], n)
    dist = np.repeat(distance[y, x], n)
    x = np.repeat(x, n) + rng.random(len(x) * n) - 0.5
    y = np.repeat(y, n) + rng.random(len(y) * n) - 0.5
    X = (x - 160) / 5.96
    Y = (y - 160) / 5.93
    stroke = 0.53 * np.tanh(0.54 * dist - 2.4) + 0.29 * np.sin(X * 0.21 + Y * 0.096)
    # A small fraction stays attached to the neighbouring sheet for longer.
    lane = np.where(rng.uniform(size=len(x)) < 0.129, 1.0, 0.0)
    seam = 0.35 * np.sin(0.141 * X + 0.068 * Y) + 0.37 * np.cos(0.11 * Y - 0.055 * X)
    lag = (
        0.48
        + 0.157 * (Y / 25)
        - 0.096 * (X / 25)
        + 0.054 * seam
        + 0.045 * stroke
        + 0.146 * lane
    )
    launch = 27.12 + 0.08 * (Y / 25) - 0.027 * (X / 25) + 0.047 * seam + 0.053 * lane
    result = np.ascontiguousarray(
        np.c_[X, Y, ax, ay, launch, lag, w, stroke, lane], dtype="f"
    )
    assert np.isfinite(result).all() and len(result) > 80000
    return result
