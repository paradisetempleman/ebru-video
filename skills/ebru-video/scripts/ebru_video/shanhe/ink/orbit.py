"""Long waves transport pigment. Short waves occupy travelling, sheltered packets."""

import cv2 as cv
import numpy as np
from scipy.fft import fftfreq, ifft2

H, W = 420, 720
rng = np.random.default_rng(16348032)
x, y = np.meshgrid(
    fftfreq(W, 2.0).astype("f") * (2 * np.pi), fftfreq(H, 2.0).astype("f") * (2 * np.pi)
)
k = np.maximum(0.0001, np.hypot(x, y))
j, i = np.indices((H, W), dtype="f")
data = np.zeros((H, W, 4), "f")


def band(lo, hi, angle, power, amp):
    a = (np.cos(angle) * x + np.sin(angle) * y) / k
    z = (rng.normal(size=k.shape) + 1j * rng.normal(size=k.shape)).astype("complex64")
    z *= (
        (0.16 + 0.42 * a**4 + 0.68 * np.maximum(a, 0) ** 5)
        * np.exp(-((lo / k) ** 3) - (k / hi) ** 2)
        / k**power
    )
    z[0, 0] = 0
    return z * (amp / ifft2(z).real.std())


A = band(0.017, 0.088, 1.71, 2.26, 1.15)
B = band(0.036, 0.153, -0.30, 2.10, 0.52)
C = band(0.080, 0.29, -1.36, 1.94, 0.255)
D = band(0.119, 0.425, 2.79, 2.0, 0.162)
wind = band(0.009, 0.037, 0.65, 2.0, 1.0)
Z = np.stack([A + B, C, D, wind])
omega = np.sqrt((162 * k + 188 * k**3) * np.tanh(41 * k))
freq = np.stack(
    [
        omega + 0.81 * x - 0.52 * y,
        omega - 1.31 * x + 0.31 * y,
        omega + 1.95 * y,
        omega * 0.43,
    ]
)
R = np.stack([np.ones_like(x), -1j * x / k, -1j * y / k]).astype("complex64")


def update(t):
    if t < 1.9:
        return
    spec = Z * (np.cos(freq * t) - 1j * np.sin(freq * t))
    h, u, v = ifft2(R * spec[0], workers=2).real
    c, d, e = ifft2(spec[1:], workers=2).real
    # Variable travel time across the bath. Keep both advection and height in the same coordinates.
    U = i + 3.8 * e + u * 0.64 + np.sin(j * 0.012 + t * 0.55) * 2.8
    V = j + 2.2 * e + v * 0.58 + np.sin(i * 0.021 - t * 0.36) * 3.1

    def remap(m, a=U, b=V):
        return cv.remap(m, a, b, cv.INTER_LINEAR, borderMode=cv.BORDER_WRAP)

    h, u, v = remap(h), remap(u), remap(v)
    exposure = np.clip(0.42 + 0.38 * e + 0.13 * u, 0, 1.16)
    detail = (0.22 + exposure) * remap(c, U + 1.6 * v, V - 1.5 * u) + (
        0.17 + 0.64 * np.clip(-e + 0.04 * v, 0, 1.5)
    ) * remap(d, U + u, V + 1.25 * h)
    data[:, :, 0] = h
    data[:, :, 1] = u + 0.39 * (e + 0.45 * h)
    data[:, :, 2] = v - 0.22 * e + 0.12 * u
    data[:, :, 3] = detail
