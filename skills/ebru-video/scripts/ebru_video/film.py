"""Persistent premultiplied oil. Coordinates, paths and tools live in lake space."""

import itertools

import cv2 as cv
import numpy as np

from .scene import check, colors, media
from .water import Water, cap, grad, smooth


def paths(points, wh):
    pts = np.float32(points) * wh
    arclength = np.r_[0, np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))]
    arclength /= arclength[-1]
    return pts, arclength


def at(path, f):
    pts, d = path
    return np.float32([np.interp(f, d, line) for line in pts.T])


def blend_palette(table, u):
    q = (u % 1) * len(table)
    lo = q.astype("i") % len(table)
    f = (q - np.floor(q))[..., None]
    # Narrow contacts leave distinct mineral veins.
    f = np.clip((f - 0.26) * 1.9, 0, 1)
    return table[lo] * (1 - f) + table[(lo + 1) % len(table)] * f


class Film:
    def __init__(self, s, root):
        self.water = w = Water(s)
        self.events = s["events"]
        self.cine = None
        if s.get("shots"):
            from .cine.timeline import Timeline

            self.cine = Timeline(s, root)
        self.fps = s["fps"]
        self.ink = np.zeros((w.h, w.w, 4), "f")
        self.needle = None
        self.paths = {}
        self.motifs = {}
        rng = np.random.default_rng(s["seed"] + 17)

        def field(n):
            size = (max(3, int(n * w.h / w.scale)), max(3, int(n * w.w / w.scale)))
            return cv.resize(
                rng.standard_normal(size, dtype="f"),
                (w.w, w.h),
                interpolation=cv.INTER_CUBIC,
            )

        self.grain = (
            0.63 * field(8) + 0.28 * field(25) + 0.13 * field(62) + 0.038 * field(151)
        )
        self.fine = field(101)
        for j, e in enumerate(self.events):
            if "points" in e:
                self.paths[j] = paths(e["points"], w.wh)
            if e["type"] == "motif":
                x, y, b, h = e["box"]
                left, top = round(x * w.w), round(y * w.h)
                right, bottom = round((x + b) * w.w), round((y + h) * w.h)
                check(right > left and bottom > top, "motif smaller than one cell")
                a = np.zeros_like(self.ink)
                if e["image"] in ("@peaks", "@seal"):
                    from .mineral import peaks, seal

                    design = peaks if e["image"] == "@peaks" else seal
                    a[top:bottom, left:right] = design(right - left, bottom - top)
                else:
                    f = media(root, e["image"])
                    image = cv.imread(str(f), cv.IMREAD_UNCHANGED)
                    check(
                        image is not None
                        and image.ndim == 3
                        and image.shape[2] == 4
                        and image.dtype == np.uint8,
                        "motif needs an 8-bit RGBA PNG",
                    )
                    image = cv.cvtColor(image, cv.COLOR_BGRA2RGBA).astype("f") / 255
                    image[:, :, :3] *= image[:, :, 3:]
                    a[top:bottom, left:right] = cv.resize(
                        image, (right - left, bottom - top), interpolation=cv.INTER_AREA
                    )
                self.motifs[j] = (a, np.zeros((w.h, w.w), "f"))

    def region(self, p, r):
        w = self.water
        return np.s_[
            max(0, int(p[1] - r)) : min(w.h, int(p[1] + r + 2)),
            max(0, int(p[0] - r)) : min(w.w, int(p[0] + r + 2)),
        ]

    def put(self, box, rgb, alpha):
        f = alpha[:, :, None]
        q = self.ink[box]
        q[:, :, :3] = q[:, :, :3] * (1 - f) + rgb * f
        q[:, :, 3] += alpha * (1 - q[:, :, 3])

    def radial(self, j, e, f, prev):
        w = self.water
        p = w.wh * e["center"]
        r = e["radius"] * w.scale
        stretch = e.get("aspect", 1)
        box = self.region(p, r * max(stretch, 1) * 1.6 + 4)
        d = w.pos[box] - p
        dx = d[:, :, 0] / stretch
        dy = d[:, :, 1]
        theta = np.arctan2(dy, dx)
        n = self.grain[box]
        dist = np.hypot(dx, dy)
        u = dist / r
        direction = d / np.maximum(1, dist[:, :, None])
        if e["type"] == "burst":
            lobe = 1 + 0.16 * np.sin(5 * theta + 2 * n) + 0.11 * np.cos(8 * theta - n)
            front = u * (1 + 0.09 * n) - 0.73 * f
            push = (
                e.get("force", 1)
                * np.exp(-np.square(front / 0.28))
                * lobe
                * (1 - f)
                * (f - prev)
            )
            tangential = np.dstack([-direction[:, :, 1], direction[:, :, 0]])
            w.excite(
                box,
                (direction + 0.43 * tangential * n[:, :, None])
                * (push * r * 0.44)[:, :, None],
                push * 7 * w.unit,
            )
            return
        # Deposit one growing annulus at a time. Older rings keep moving.
        a = np.sqrt(max(prev, 0))
        b = np.sqrt(f)
        wobble = (
            0.055 * n
            + 0.045 * np.sin(3 * theta + 2 * n + j)
            + 0.025 * np.cos(7 * theta + 3 * u)
            + 0.035 * np.sin(2 * theta + 0.4 * j)
        )
        rho = u * (1 + wobble)
        coverage = np.clip((b - rho) * r + 0.72, 0, 1)
        if prev > 0:
            coverage *= np.clip((rho - a) * r + 1, 0, 1)
        phase = (
            (
                rho
                + 0.032 * n
                + 0.004 * self.fine[box]
                + 0.093 * np.sin(2 * theta + 5 * rho + n) * rho
            )
            * e.get("rings", 9)
            * 0.38
        )
        self.put(box, blend_palette(colors(e["palette"]) / 255, phase), coverage)
        fringe = np.exp(-np.square((rho - b) / 0.235))
        w.excite(
            box,
            direction * (fringe * r * (b - a) * 0.085)[:, :, None],
            fringe * w.unit * (b - a) * 2.7,
        )

    def stylus(self, j, e, f, prev):
        w = self.water
        pts, key = self.paths[j]
        width = e.get("width", 0.03) * w.scale
        tool = e.get("tool", "needle")
        if tool != "none":
            self.needle = (
                at((pts, key), f),
                tool,
                min(1.0, f * e["duration"] * 13, (1 - prev) * e["duration"] * 13),
            )
        knots = [prev, *key[(key > prev) & (key < f)], f]
        # Integrate a fast pull in short swept segments. The contact itself
        # follows the tip; further out, only the slow return circulation remains.
        if e["type"] == "drag":
            refined = [prev]
            for a, b in itertools.pairwise(knots):
                distance = np.linalg.norm(at((pts, key), b) - at((pts, key), a))
                refined.extend(
                    np.linspace(
                        a, b, 1 + int(np.ceil(distance / max(1.5, width * 0.22)))
                    )[1:]
                )
            knots = refined
        for a, b in itertools.pairwise(knots):
            start, end = at((pts, key), a), at((pts, key), b)
            delta = end - start
            length = max(0.0001, float(np.linalg.norm(delta)))
            axis = delta / length
            box = self.region((end + start) * 0.5, length * 0.5 + width * 3 + 3)
            d = w.pos[box] - start
            along = d[:, :, 0] * axis[0] + d[:, :, 1] * axis[1]
            side = d[:, :, 1] * axis[0] - d[:, :, 0] * axis[1]
            u = np.clip(along / length, 0, 1)
            distance = np.hypot(along - length * u, side)
            local = self.grain[box]
            # Narrow positive jet and weaker return circulation from the film's needle pass.
            reach = max(2.0, 0.79 * width)
            q = distance / reach
            k = np.exp(-q * q)
            push = k - 0.138 * np.exp(-q * q * 0.176)
            normal = -0.48 * side / reach * k
            tang = np.float32([-axis[1], axis[0]])
            speed = (
                min(4 * w.unit, length * 0.48)
                * e.get("pull", 0.7)
                * (0.36 if e["type"] == "drag" else 1)
            )
            v = (axis * push[:, :, None] + tang * normal[:, :, None]) * speed
            w.excite(
                box, v, (k - 0.46 * np.exp(-np.square((q - 1.13) / 0.4))) * speed * 0.24
            )
            if e["type"] == "drag":
                velocity = w.pos[box] - end
                sigma = (velocity * velocity).sum(2) / max(1, (width * 0.57) ** 2)
                slip = (1 - np.exp(-2.32 * e.get("pull", 0.7))) * np.exp(-sigma)
                coords = w.pos[box] - slip[:, :, None] * delta
                self.ink[box] = cv.remap(
                    self.ink,
                    coords.astype("f"),
                    None,
                    cv.INTER_LINEAR,
                    borderMode=cv.BORDER_REFLECT,
                )
            if e["type"] == "stroke":
                pos = a + (b - a) * u
                r = (
                    width
                    * (0.13 + 0.84 * np.maximum(np.sin(np.pi * pos), 0) ** 0.54)
                    * (
                        0.76
                        + 0.27 * local
                        + 0.15 * np.sin(21 * pos + 2 * local)
                        + 0.091 * np.cos(34 * pos)
                    )
                )
                frac = side / np.maximum(1, r)
                phase = (
                    0.46
                    + 0.58 * frac
                    + 0.12 * local
                    + 0.012 * self.fine[box]
                    + 0.105 * np.sin(17 * pos + local + 4 * frac)
                    + 0.039 * np.sin(51 * pos + 3 * local + 5 * frac)
                )
                col = blend_palette(colors(e["palette"]) / 255, phase)
                # The leading edge remains attached to the tip.
                # Avoid the square end of a cropped stroke. Viscous neck
                # spreads behind the tip; no paint is authored ahead of it.
                setback = 0.65 * side**2 / np.maximum(r, 1.0)
                gate = np.clip(
                    (length - along - setback + 1.0) / max(1.0, width * 0.08), 0, 1
                )
                self.put(box, col, gate * np.clip(r - distance + 0.58, 0, 1))
            if e["type"] == "motif":
                art, left = self.motifs[j]
                seen = left[box]
                reach = width * (1 + 0.08 * local)
                fade = max(1.0, 0.16 * width)
                coverage = np.clip((reach - distance) / fade + 0.53, 0, 1)
                if tool != "none":
                    coverage *= np.clip(
                        (length - along + 0.9) / max(1.0, 0.12 * width), 0, 1
                    )
                gain = np.maximum(0, coverage - seen)
                piece = art[box] * gain[:, :, None]
                target = self.ink[box]
                target[:] = target * (1 - piece[:, :, 3:]) + piece
                np.maximum(seen, coverage, out=seen)

    def transport(self, core, slip):
        w = self.water
        alpha = self.ink[:, :, 3]
        m = smooth(alpha, 1.4 * w.unit)
        n = cap(grad(m) * 6, 1.0)
        tan = slip - n * (slip * n).sum(2, keepdims=True)
        rim = np.clip(4 * m * (1 - m) + 0.58 * np.linalg.norm(n, axis=2), 0, 1)
        # Bounded predictor/corrector from the held-colour pass of 一针山河.
        v = core + (0.68 * tan + 0.24 * slip) * rim[:, :, None]
        pred = w.pull(self.ink, v)
        rev = w.pull(pred, -v)
        fixed = pred + 0.47 * (self.ink - rev)
        low = w.pull(cv.erode(self.ink, None), v)
        high = w.pull(cv.dilate(self.ink, None), v)
        fixed = np.clip(fixed, low, high)
        # Only a small mobile portion leaves the dense root. The second trajectory lags.
        tail = w.pull(self.ink, core + slip * 1.84 + tan)
        take = (0.087 * rim * w.settings.get("adhesion", 1))[:, :, None]
        self.ink = fixed * (1 - take) + tail * take
        np.minimum(self.ink[:, :, :3], self.ink[:, :, 3:], out=self.ink[:, :, :3])

    def step(self, i):
        # Causal exposure on [i/fps,(i+1)/fps]. Split low frame rates for stable time integration.
        n = max(1, int(np.ceil(24 / self.fps)))
        dt = 1 / (self.fps * n)
        for k in range(n):
            t = i / self.fps + k * dt
            self.needle = None
            for j, e in enumerate(self.events):
                d = e["duration"]
                f = (t - e["at"]) / d
                lo = max(0.0, f)
                hi = min(1.0, f + dt / d)
                if hi - lo < 1e-8:
                    continue
                if e["type"] in ("drop", "burst"):
                    self.radial(j, e, hi, lo)
                else:
                    self.stylus(j, e, hi, lo)
            if self.cine:
                self.cine.excite(self, t, dt)
            u, v = self.water.step(t + dt, dt, self.ink[:, :, 3])
            self.transport(u, v)
