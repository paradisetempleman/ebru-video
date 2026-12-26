"""Directional wave spectrum. Surface tilt and elevation share phase."""

import numpy as np
from scipy.fft import fftfreq, ifft2

N = 640
rng = np.random.default_rng(39715)
x, y = np.meshgrid(
    fftfreq(N, 2).astype("f") * (2 * np.pi), fftfreq(N, 2).astype("f") * (2 * np.pi)
)
k = np.maximum(0.0001, np.hypot(x, y))


def band(angle, lo, hi, width, amp):
    direction = (x * np.cos(angle) + y * np.sin(angle)) / k
    envelope = (
        np.exp(-((lo / k) ** 3) - (k / hi) ** 2)
        * (0.027 + np.maximum(direction, 0) ** width + 0.034 * direction**4)
        / k**1.98
    )
    z = (
        rng.standard_normal(k.shape, dtype="f")
        + 1j * rng.standard_normal(k.shape, dtype="f")
    ) * envelope
    z[0, 0] = 0
    return z * (amp / ifft2(z * 1j * k).real.std())


A = (
    band(1.31, 0.011, 0.035, 6, 0.040)
    + band(-1.86, 0.018, 0.086, 8, 0.035)
    + band(0.25, 0.041, 0.15, 4, 0.018)
    + band(1.88, 0.14, 0.46, 5, 0.016)
)
B = band(-1.32, 0.46, 1.23, 6, 0.009)
omega = np.sqrt((119 * k + 23 * k**3) * np.tanh(90 * k)) + 0.71 * x - 0.82 * y
fields = np.stack([A, 1j * x * A, 1j * y * A, 1j * k * B]).astype("complex64")


def frame(t):
    u = omega * np.float32(t)
    return np.ascontiguousarray(
        ifft2(fields * (np.cos(u) - 1j * np.sin(u)), workers=3).real.transpose(1, 2, 0),
        dtype="f",
    )
