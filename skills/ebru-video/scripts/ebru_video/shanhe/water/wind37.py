import numpy as np
from scipy.fft import fftfreq, ifft2

N = 1024
rng = np.random.default_rng(439710)
x, y = np.meshgrid(
    fftfreq(N, d=1.0).astype("f") * np.pi * 2, fftfreq(N, d=1.0).astype("f") * np.pi * 2
)
k = np.maximum(0.0001, np.hypot(x, y))


def band(theta, low, high, s):
    d = (x * np.cos(theta) + y * np.sin(theta)) / k
    spectrum = (
        np.exp(-((low / k) ** 3) - (k / high) ** 2)
        * (0.067 + np.maximum(d, 0) ** 5 + 0.12 * d**4)
        / k**2.23
    )
    a = (
        rng.standard_normal(k.shape, dtype="f")
        + 1j * rng.standard_normal(k.shape, dtype="f")
    ) * spectrum
    a[0, 0] = 0
    return a * (s / np.std(fft(a * 1j * k)))


def fft(a):
    return ifft2(a, workers=2).real


A = (
    band(1.36, 0.047, 0.51, 0.059)
    + band(-1.67, 0.26, 1.98, 0.038)
    + band(0.55, 0.16, 1.13, 0.031)
)
omega = np.sqrt((112 * k + 0.68 * k**3) * np.tanh(52 * k)) + 0.81 * x - 0.61 * y
F = np.stack([A, 1j * x * A, 1j * y * A])

from functools import lru_cache

A2 = (
    band(1.26, 0.54, 2.11, 0.0135)
    + band(-1.42, 0.47, 1.82, 0.0103)
    + band(0.48, 0.76, 2.24, 0.0067)
)
cap_speed = np.sqrt(67 * k + 3.15 * k**3) + 0.51 * x - 0.22 * y
F2 = np.stack([A2, 1j * x * A2, 1j * y * A2])


@lru_cache(maxsize=1)
def frame(t):
    def field(A, u):
        return np.ascontiguousarray(
            ifft2(A * (np.cos(u) - 1j * np.sin(u)), workers=3).real.transpose(1, 2, 0),
            dtype="f",
        )

    return field(F, omega * np.float32(t)), field(F2, cap_speed * np.float32(t))


# Quadrature of the displacement spectrum in the anisotropic water grid.
norm = np.maximum(1.0e-5, np.hypot(x * 0.66, y * 0.83))
mesh = np.stack([1j * x * 0.66 / norm, 1j * y * 0.83 / norm])
orbital = mesh * A / (1 + (k / 0.26) ** 2)


def current(t):
    a = omega * np.float32(t)
    return np.ascontiguousarray(
        ifft2(orbital * (np.cos(a) - 1j * np.sin(a)), workers=2).real.transpose(
            1, 2, 0
        ),
        dtype="f",
    )
