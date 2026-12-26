"""Surface model ported from 一针山河 wind37.py, 搬运.py and 滞流.py.

Lengths are simulation pixels. A fixed-time FFT field supplies both wave
slopes and orbital transport. A second field carries contact impulses.
"""

import cv2 as cv
import numpy as np
from scipy.fft import fftfreq, ifft2


def grad(a):
    return np.dstack([cv.Sobel(a, -1, 1, 0), cv.Sobel(a, -1, 0, 1)]) * 0.125


def cap(q, r):
    return q * (r / np.sqrt(r * r + (q * q).sum(2, keepdims=True)))


def smooth(a, s):
    return cv.GaussianBlur(a, (0, 0), max(0.46, s))


class Spectrum:
    def __init__(self, seed, n=256):
        f = fftfreq(n).astype("f") * 2 * np.pi
        x, y = np.meshgrid(f, f)
        k = np.maximum(1.0e-5, np.hypot(x, y))
        rng = np.random.default_rng(seed)

        def band(theta, low, high, s):
            d = (x * np.cos(theta) + y * np.sin(theta)) / k
            w = (
                np.exp(-((low / k) ** 3) - (k / high) ** 2)
                * (0.067 + np.maximum(d, 0) ** 5 + 0.12 * d**4)
                / k**2.23
            )
            z = (
                rng.standard_normal(k.shape, dtype="f")
                + 1j * rng.standard_normal(k.shape, dtype="f")
            ) * w
            z[0, 0] = 0
            return z * (s / np.std(ifft2(z * 1j * k).real))

        a = (
            band(1.36, 0.067, 0.46, 0.059)
            + band(-1.67, 0.31, 1.9, 0.035)
            + band(0.46, 0.18, 1.16, 0.025)
        )
        self.omega = (
            np.sqrt((95 * k + 0.71 * k**3) * np.tanh(52 * k)) + 0.81 * x - 0.61 * y
        )
        orbital = 1j * a / k / (1 + (k / 0.31) ** 2)
        self.F = np.stack([a, 1j * x * a, 1j * y * a, x * orbital, y * orbital]).astype(
            "complex64"
        )

    def sample(self, t):
        phase = self.omega * np.float32(t)
        arr = ifft2(self.F * (np.cos(phase) - 1j * np.sin(phase)), workers=1).real
        return np.ascontiguousarray(arr.transpose(1, 2, 0), dtype="f")


class Water:
    def __init__(self, s):
        self.w = (
            s["grid"]
            if s["width"] >= s["height"]
            else round(s["grid"] * s["width"] / s["height"])
        )
        self.h = (
            s["grid"]
            if s["height"] >= s["width"]
            else round(s["grid"] * s["height"] / s["width"])
        )
        self.scale = min(self.w, self.h)
        self.unit = self.scale / 384
        self.wh = np.float32([self.w - 1, self.h - 1])
        self.Y, self.X = np.mgrid[: self.h, : self.w].astype("f")
        self.pos = np.dstack([self.X, self.Y])
        self.surface = Spectrum(s["seed"])
        self.settings = s.get("water", {})
        self.orbit = np.zeros_like(self.pos)
        self.velocity = self.orbit.copy()
        self.tether = self.orbit.copy()
        self.slip = self.orbit.copy()
        self.hook = self.orbit.copy()
        self.height = self.X * 0
        self.vz = self.height.copy()
        self.normal = self.orbit.copy()
        self.last = None
        # Oblique anisotropy avoids a regular tiled grid.
        self.uv = (
            np.dstack([0.46 * self.X + 0.093 * self.Y, 0.97 * self.Y - 0.061 * self.X])
            / self.unit
        )

        self.uv %= self.surface.F.shape[-1]

    def pull(self, q, v):
        return cv.remap(
            q, self.pos - v, None, cv.INTER_LINEAR, borderMode=cv.BORDER_REFLECT_101
        )

    def excite(self, box, v, z):
        self.velocity[box] += v
        self.vz[box] += z

    def step(self, t, dt, mass):
        scale = dt * 24
        a = self.surface.sample(t)

        # OpenCV remaps up to four channels for cubic interpolation.
        def field(b):
            return cv.remap(b, self.uv, None, cv.INTER_CUBIC, borderMode=cv.BORDER_WRAP)

        waves = field(a[:, :, :3])
        d = field(a[:, :, 3:])
        if self.last is None:
            self.last = d
        change = (d - self.last) * self.unit
        self.last = d
        # Integrate a damped wave equation. Subdivide to satisfy a 2D CFL limit.
        steps = max(1, int(np.ceil(4.2 * self.unit * scale)))
        delta = scale / steps
        for _ in range(steps):
            self.vz += cv.Laplacian(self.height, -1) * ((2.23 * self.unit) ** 2 * delta)
            self.vz *= np.exp(-0.135 * delta)
            self.height += self.vz * delta
        self.height[:] = np.clip(self.height, -4 * self.unit, 4 * self.unit)
        self.normal = (
            waves[:, :, 1:] * self.settings.get("waves", 1) + grad(self.height) * 0.65
        )
        self.orbit = change
        f = self.settings.get("current", 1)
        load = smooth(mass, 1.5 * self.unit)[:, :, None]
        h = smooth(waves[:, :, 0], 1.35 * self.unit)
        g = grad(h)
        curl = np.dstack([-g[:, :, 1], g[:, :, 0]])
        force = f * (0.53 * change + curl * (0.43 * self.unit * scale)) - grad(
            self.height
        ) * (0.34 * self.unit * scale)
        move = cap(self.velocity * scale, 4.5 * self.unit)
        v = self.pull(self.velocity, move)
        b = self.pull(self.tether, move * 0.57)
        relax = self.settings.get("rebound", 1)
        v += force * 0.35 - b * (0.016 * relax * scale)
        v += (smooth(v, 1.5 * self.unit) - v) * min(0.7, 0.24 * scale)
        self.velocity = cap(v * np.exp(-scale * (0.23 + 0.15 * load)), 4 * self.unit)
        self.tether = cap(b + self.velocity * scale, 8 * self.unit)
        # The core and its fringe have different relaxation rates. A returning
        # current bends a neck left behind at the previous velocity.
        lag = self.pull(self.slip, move * 0.46)
        acc = 0.134 * (self.velocity - lag) - 0.042 * self.hook * relax
        self.hook = self.hook * float(np.exp(-0.27 * scale)) + acc * min(scale, 2.0)
        self.slip = cap(lag + self.hook * scale, 2.4 * self.unit)
        carry = self.settings.get("adhesion", 1)
        drift = self.velocity * (0.81 - 0.12 * load) + 0.22 * self.slip
        shear = (self.velocity - self.slip) * (0.64 * carry) + curl * (
            0.42 * f * self.unit
        )
        return cap(drift * scale + force * 0.42, 6 * self.unit), cap(
            shear * scale, 3 * self.unit
        )
