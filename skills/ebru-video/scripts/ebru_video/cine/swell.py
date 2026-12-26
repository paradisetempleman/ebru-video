"""The surface seen from below and above shares one time-dependent elevation."""

import cv2 as cv
import numpy as np
from scipy.fft import fftfreq, ifft2

N = 1024
rng = np.random.default_rng(771979)
kx, ky = np.meshgrid(
    fftfreq(N, d=2).astype("f") * np.pi * 2, fftfreq(N, d=2).astype("f") * np.pi * 2
)
k = np.maximum(np.hypot(kx, ky), 0.001)
y, x = np.indices((N, N), dtype="f")


def packet(theta, lo, hi, rough):
    a = (np.cos(theta) * kx + np.sin(theta) * ky) / k
    s = (
        (0.23 + 0.68 * a**4 + 0.4 * np.maximum(a, 0) ** 4)
        * np.exp(-((lo / k) ** 2.8) - (k / hi) ** 1.6)
        / k**2.22
    )
    A = (
        rng.standard_normal((N, N), dtype="f")
        + 1j * rng.standard_normal((N, N), dtype="f")
    ) * s
    A[0, 0] = 0
    return (A * (rough / np.std(np.gradient(ifft2(A).real, 2, axis=0)))).astype(
        "complex64"
    )


A = packet(1.27, 0.020, 0.153, 0.093) + packet(-0.42, 0.039, 0.157, 0.055)
B = packet(2.23, 0.090, 0.344, 0.043) + packet(0.18, 0.128, 0.51, 0.032)
w = np.sqrt(287 * k + 163 * k**3)
wa = w + kx * 2.1 + ky * 1.6
wb = w - kx * 2.3 + ky * 0.3
wave = np.empty((N, N, 3), "f")


def update(t):
    z = ifft2(A * (np.cos(wa * t) - 1j * np.sin(wa * t)), workers=2).real
    p = ifft2(B * (np.cos(wb * t) - 1j * np.sin(wb * t)), workers=2).real
    dy, dx = np.gradient(z, 2.0)
    ripple = cv.remap(
        p,
        (x + z * 0.66 + dy * 15).astype("f"),
        (y - dx * 19).astype("f"),
        cv.INTER_LINEAR,
        borderMode=cv.BORDER_WRAP,
    )
    z += ripple * np.clip(0.63 + z * 0.072 + dx * 2, 0.12, 1.18)
    wave[:, :, 0] = 0.25 * (np.roll(z, -1, 1) - np.roll(z, 1, 1))
    wave[:, :, 1] = 0.25 * (np.roll(z, -1, 0) - np.roll(z, 1, 0))
    wave[:, :, 2] = z
