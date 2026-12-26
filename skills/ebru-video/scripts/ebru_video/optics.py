"""Projection, atmospheric perspective and a shared water/oil lighting model."""

import cv2 as cv
import numpy as np

from .scene import pose
from .water import grad, smooth


def mix(a, b, t):
    return a + (b - a) * np.clip(t, 0, 1)[..., None]


def bell(t):
    return np.exp(-t * t)


def rgb(*v):
    return np.float32(v)


def camera(s, t):
    # Project all the paint and the tool contact into one plane, with the
    # distant bank beyond the far edge of the pigment domain.
    cx, cy, zoom, angle = pose(s, t)
    tilt = np.sin(np.deg2rad(angle))
    k = 0.5 * tilt
    shore = 0.42 * tilt

    def depth(y):
        return (1 - 0.5 * k) * y / (1 + 0.5 * k - k * y)

    centre = (depth(cy) - depth(0.5)) * (1 - shore)
    top = 0.5 + zoom * (shore - 0.5 - centre)
    A = zoom * (1 - shore) * (1 - 0.5 * k)
    H = np.float64(
        [
            [zoom, -0.5 * k, 0.5 * (1 + 0.5 * k) - zoom * cx],
            [0, A - top * k, top * (1 + 0.5 * k)],
            [0, -k, 1 + 0.5 * k],
        ]
    )
    return H, float(top), float(tilt)


def project(H, point):
    x, y, z = H @ np.r_[point, 1.0]
    return np.array([x / z, y / z])


class View:
    def __init__(self, s, film, width):
        self.s = s
        self.film = film
        self.width = width
        self.height = round(s["height"] / s["width"] * width / 2) * 2
        w = film.water
        # Extra output samples retain subpixel ink boundaries at high resolution.
        self.w = min(width, max(w.w, round(1.35 * w.w)))
        self.h = round(self.w * self.height / self.width)
        h, a = self.h, self.w
        Y, X = np.mgrid[:h, :a].astype("f")
        self.x = X / a
        self.y = Y / h
        rng = np.random.default_rng(s["seed"] + 51)

        def texture(rows, cols):
            return cv.resize(
                rng.standard_normal((rows, cols), dtype="f"),
                (a, h),
                interpolation=cv.INTER_CUBIC,
            )

        self.cloud = (
            0.43 * texture(16, 4)
            + 0.22 * texture(46, 15)
            + 0.114 * texture(94, 33)
            + 0.047 * texture(178, 71)
        )
        self.dust = texture(h, a)
        self.wisps = (
            texture(92, 7) * 0.51 + texture(231, 32) * 0.28 + texture(373, 42) * 0.13
        )
        self.light = s.get("water", {}).get("light", "dawn")
        self.sun = s.get("water", {}).get("sun", 0.59)
        self.ridges = []
        for j in range(4):
            v = np.zeros(a, "f")
            for f in range(7):
                L = 6 + j + 2**f * 3
                v += cv.resize(
                    rng.standard_normal((1, L), dtype="f"),
                    (a, 1),
                    interpolation=cv.INTER_CUBIC,
                )[0] * 2 ** (-0.78 * f)
            self.ridges.append(v)

    def horizon(self, t, shore, tilt, sx):
        y, x = self.y, self.x
        dx = x - sx
        v = y - shore
        dusk = self.light == "dusk"
        # Clouds slide with the wind. Terrain and reflected sky share the same skyline.
        cloud = cv.remap(
            self.cloud,
            (self.x - 0.006 * t) * self.w,
            y * self.h,
            cv.INTER_LINEAR,
            borderMode=cv.BORDER_REFLECT,
        )
        sky = mix(
            rgb(95, 156, 180) if not dusk else rgb(46, 64, 111),
            rgb(251, 218, 174),
            1 + v * 3.6 + cloud * 0.14,
        )
        light = bell(dx / 0.26) * bell((v + 0.072) / 0.17)
        sky = mix(
            sky,
            rgb(255, 143, 100) if dusk else rgb(255, 169, 125),
            light * (0.64 - 0.12 * cloud),
        )
        R = 0.061 * min(1, self.w / self.h)
        rad = np.hypot(
            dx * self.w / self.h,
            v + R * (1.19 + 0.62 * t / self.s["duration"]) + 0.006 * cloud,
        )
        sky += rgb(53, 33, 4) * bell(rad / (R * 1.9))[..., None]
        disk = mix(
            rgb(251, 65, 29),
            rgb(255, 163, 78),
            0.33 + 0.37 * cloud - 0.18 * (v + 0.086) / R,
        )
        # A mobile cloud layer partly occludes the disc, and affects
        # the sky nearby. The atmospheric veil is not a radial cutout.
        wisps = cv.remap(
            self.wisps,
            (x - 0.011 * t) * self.w,
            (y + 0.006 * cloud + 0.018 * dx) * self.h,
            cv.INTER_LINEAR,
            borderMode=cv.BORDER_REFLECT,
        )
        veil = np.clip(0.22 + 0.48 * wisps + 0.14 * cloud, 0, 0.9) * bell(
            (v + 0.081) / 0.055
        )
        sky = mix(
            sky,
            disk,
            (0.94 - 0.49 * veil) * np.clip((R - rad) * self.h * 0.58 + 0.53, 0, 1),
        )
        sky = mix(sky, rgb(255, 211, 153), veil * 0.28 * light)
        sky += rgb(5, 5, 3) * wisps[..., None]
        for j, profile in enumerate(self.ridges):
            height = (0.119 - 0.024 * j) * (
                0.86 + 0.18 * profile + 0.107 * self.ridges[(j + 1) % 4]
            )
            height *= 1 - 0.77 * bell(dx[0] / (0.17 + 0.013 * j))
            ridge = height[None, :] + v + 0.0028 * wisps + 0.005 * cloud
            cover = np.clip(ridge * self.h * 0.69 + 0.54, 0, 1)
            col = rgb(43, 94, 117) if not dusk else rgb(53, 57, 91)
            bank = mix(
                col, rgb(232, 230, 201), 0.63 - 0.18 * j + cloud * 0.103 + 0.14 * light
            )
            bank = (
                bank
                + rgb(61, 27, 6) * light[..., None]
                + rgb(2, 3, 3) * self.dust[..., None]
            )
            sky = mix(sky, bank, cover)
            fog = bell((v + 0.013 * j + 0.017 * cloud) / 0.028) * (0.49 + 0.095 * cloud)
            sky = mix(sky, rgb(221, 236, 222), fog)
        return sky

    def render(self, i):
        t = (i + 1) / self.s["fps"]
        w = self.film.water
        H, shore, tilt = camera(self.s, t)
        inv = np.linalg.inv(H).astype("f")
        u, v = self.x, self.y
        den = inv[2, 1] * v + inv[2, 2]
        den = np.maximum(0.06, den)
        a = (inv[0, 0] * u + inv[0, 1] * v + inv[0, 2]) / den
        b = (inv[1, 1] * v + inv[1, 2]) / den
        xy = np.dstack((a, b)) * w.wh

        def rem(z):
            return cv.remap(
                z, xy, None, cv.INTER_LINEAR, borderMode=cv.BORDER_REFLECT_101
            )

        # Intersect the viewing ray with the wave surface, including the local wake.
        height = rem(w.height)
        xy[:, :, 1] += height * tilt * 1.3
        normal = rem(w.normal)
        nx, ny = cv.split(normal)
        pigment = cv.remap(
            self.film.ink, xy, None, cv.INTER_LINEAR, borderMode=cv.BORDER_CONSTANT
        )
        pigment *= np.clip((v - shore - 0.025 * tilt) * self.h, 0, 1)[..., None]
        alpha = np.clip(pigment[:, :, 3], 0, 1)
        colour = pigment[:, :, :3] / np.maximum(0.004, alpha[:, :, None])
        sx = self.sun
        depth = np.clip((v - shore) / max(0.1, 1 - shore), 0, 1)
        dx = u - sx
        day = self.light == "dawn"
        dusk = self.light == "dusk"
        mist = rem(self.film.grain)
        # The same slopes drive the sky, the copper reflection and oil glints.
        long = ny + 0.29 * nx
        gleam = bell((long - 0.044 - 0.016 * mist) / 0.019) * bell((nx + 0.013) / 0.057)
        skim = bell((long + 0.043 + 0.016 * mist) / 0.029)
        dim = bell((long + 0.084) / 0.037)
        track = bell((dx + 0.23 * nx + 0.014 * mist) / (0.078 + 0.082 * depth))
        flashes = bell((ny - 0.046 + 0.04 * depth) / 0.026) * bell(
            (nx + 0.48 * dx) / 0.035
        )
        glow = bell(dx / 0.263) * bell((depth - 0.07) / 0.43)
        if day:
            high, low = rgb(202, 231, 217), rgb(17, 104, 128)
        elif dusk:
            high, low = rgb(187, 178, 169), rgb(16, 50, 81)
        else:
            high, low = rgb(249, 240, 214), rgb(137, 189, 171)
        pool = mix(
            high, low, 0.09 + 0.88 * depth + 0.064 * mist - 0.028 * height - 0.37 * ny
        )
        pool = mix(
            pool,
            rgb(255, 190, 120) if day else rgb(235, 144, 114),
            glow * (0.58 if self.light != "porcelain" else 0.12) * (0.37 + 0.81 * tilt),
        )
        waterlight = 59 * ny + 31 * gleam + 10 * skim - 11 * dim + 4.2 * mist
        pool += waterlight[..., None] * rgb(0.91, 1, 1.03)
        reflected = (
            (0.23 + 0.56 * tilt)
            * track
            * (0.48 + 1.68 * flashes + 0.65 * gleam)
            * (1 - 0.73 * depth)
        )
        if self.light == "porcelain":
            reflected *= 0.28
        pool = mix(pool, rgb(255, 232, 139), reflected)
        pool += rgb(49, 32, 12) * (track * flashes * tilt)[..., None]
        if shore > -0.05 and self.light != "porcelain":
            sky = self.horizon(t, shore, tilt, sx)
            bank = -v + 2 * shore + 0.094 * ny + 0.012 * mist
            reflection = cv.remap(
                sky,
                (u + 0.038 * nx) * self.w,
                bank * self.h,
                cv.INTER_LINEAR,
                borderMode=cv.BORDER_REFLECT,
            )
            pool = mix(
                pool,
                reflection,
                0.62
                * bell((v - shore) / 0.079)
                * float(np.clip((shore + 0.05) / 0.085, 0, 1)),
            )
            pool = mix(sky, pool, (v - shore + 0.003 + 0.012 * ny) * self.h * 0.38)
        # Keep pigment opaque at the root. Only a curved meniscus collects the brightest light.
        surface = smooth(alpha, 0.83)
        gx, gy = cv.split(grad(surface))
        lip = 0.75 * gy - 0.42 * gx
        edge = np.clip(3.5 * np.hypot(gx, gy), 0, 1)
        gold = np.clip(
            (colour[:, :, 0] - colour[:, :, 2] - 0.04) * 2.8, 0, 1
        ) * np.clip((colour[:, :, 1] - 0.24) * 3.2, 0, 1)
        light = bell((long - 0.038 + lip * 0.17) / 0.023)
        coverage = 1 - np.power(1 - alpha, 1.25)
        gloss = (
            0.065 * gleam
            + 0.037 * skim
            + 0.16 * edge * light
            + 0.12 * gold * light
            + 0.079 * reflected
        )
        oil = mix(colour * 255, rgb(255, 247, 211), gloss)
        oil += (lip * 72 + nx * 48 + ny * 55 + gold * (9 + 20 * light) + mist * 4)[
            ..., None
        ] * rgb(1, 0.92, 0.74)
        # Angle-dependent reflective layer at the pigment edge.
        fringe = np.clip(1.15 - alpha, 0, 1) * coverage
        veins = np.sin(17 * surface + 3 * mist + 12 * ny)
        oil += rgb(20, 19, 14) * (fringe * veins + 0.075 * self.dust)[..., None]
        picture = mix(pool, oil, coverage)
        picture += (
            rgb(67, 44, 8)
            * (
                track
                * tilt
                * flashes
                * (1 - 0.74 * coverage)
                * np.clip(depth * 18, 0, 1)
            )[..., None]
        )
        picture += rgb(11, 7, 1) * (coverage * gold)[..., None]
        texture = picture - smooth(picture, max(0.8, self.w / 560))
        picture += np.clip(texture, -31, 31) * 0.48
        # Scattered mineral flecks sit at the coloured lip, never in empty water.
        mica = np.clip(self.dust - 1.35, 0, 2) * coverage * (0.26 * edge + 0.65 * gold)
        picture += rgb(67, 48, 16) * mica[..., None]
        grain = self.dust * 1.14
        picture += grain[:, :, None]
        out = np.uint8(np.clip(picture + 0.5, 0, 255))
        if (self.w, self.h) != (self.width, self.height):
            out = cv.resize(
                out, (self.width, self.height), interpolation=cv.INTER_CUBIC
            )
        if self.film.needle is not None:
            pt, kind, contact = self.film.needle
            point = project(H, pt / w.wh) * np.array([self.width, self.height])
            if contact >= 0.999:
                self.tool(out, point, kind)
            else:
                tool = out.copy()
                self.tool(tool, point, kind)
                out = cv.addWeighted(out, 1 - contact, tool, contact, 0)
        if self.film.cine:
            out = self.film.cine.draw(out, t, H, w, tilt)
        return out

    def tool(self, img, point, kind):
        h, w = img.shape[:2]
        k = min(w, h) / 540
        length = np.hypot(w, h)
        axis = np.array([0.924, -0.382])
        normal = np.array([0.382, 0.924])
        rad = (5 if kind == "needle" else 8) * k

        def line(canvas, offset, width, col, shadow=False):
            def pair(d):
                f = rad * (0.13 + 0.87 * min(d / (310 * k), 1))
                p = point + axis * d + normal * f * offset
                if shadow:
                    p[1] = point[1] + 0.41 * (point[1] - p[1]) + 3 * k
                return p + normal * f * width, p - normal * f * width

            pts = [pair(d) for d in [0.0, 310 * k, length]]
            poly = [p[0] for p in pts] + [p[1] for p in pts[::-1]]
            cv.fillPoly(
                canvas,
                [np.int32(np.rint(np.array(poly) * 16))],
                col,
                cv.LINE_AA,
                shift=4,
            )

        scratch = img.copy()
        line(scratch, 0, 1.34, (17, 56, 59), True)
        shadow = scratch.astype("f") - img.astype("f")
        img[:] = np.clip(img + 0.22 * cv.GaussianBlur(shadow, (0, 0), 1.42 * k), 0, 255)
        line(img, 0, 1.0, (58, 33, 28))
        line(img, -0.18, 0.67, (188, 122, 65) if kind == "pole" else (168, 160, 143))
        line(img, -0.39, 0.19, (255, 239, 190))
        line(img, 0.30, 0.24, (105, 60, 29) if kind == "pole" else (74, 53, 48))
        cv.circle(
            img,
            tuple(np.int32(np.rint(point))),
            max(1, round(k)),
            (248, 218, 138),
            -1,
            cv.LINE_AA,
        )
