"""Shared camera and impulse clock for underwater, airborne, and floating subjects."""

import math

import cv2 as cv
import numpy as np

from ..scene import check, colors, media, number, point
from . import actors

FIELDS = {
    "underwater": {"density", "bubbles", "color"},
    "koi": {"from", "to", "length", "height", "phase", "color", "trail", "splash"},
    "raft": {"from", "to", "length", "exposure", "deck", "person", "strokes"},
}


def validate_shots(shots, duration, fps, root):
    dives = 0
    for j, s in enumerate(shots):
        label = f"shots[{j}]"
        check(
            isinstance(s, dict)
            and isinstance(s.get("type"), str)
            and s["type"] in FIELDS,
            label + ": invalid shot",
        )
        k = s["type"]
        check(
            not set(s) - FIELDS[k] - {"type", "at", "duration"},
            label + ": unexpected fields",
        )
        number(s.get("at"), 0, duration, label + ".at")
        number(
            s.get("duration"), 1 / fps, duration - s["at"] + 1e-8, label + ".duration"
        )
        for key in ("color", "trail"):
            if key in s:
                colors([s[key]])
        for key in ("density", "bubbles", "splash", "exposure"):
            if key in s:
                number(s[key], 0, 2, label + "." + key)
        if k == "underwater":
            dives += 1
            check(
                s["at"] == 0 and dives == 1,
                "use a single underwater opening at time zero",
            )
            continue
        for key in ("from", "to"):
            if k == "raft":
                pos = s.get(key)
                check(
                    isinstance(pos, list) and len(pos) == 2,
                    "raft position must be [x,y]",
                )
                number(pos[0], -0.5, 1.5, label + "." + key + ".x")
                number(pos[1], 0, 1, label + "." + key + ".y")
            else:
                point(s.get(key), label + "." + key)
        check(s["from"] != s["to"], label + ": path needs two distinct points")
        number(s.get("length"), 0.03, 0.9, label + ".length")
        if k == "koi":
            number(s.get("height"), 0.01, 0.85, label + ".height")
            number(s.get("phase", 0), -100, 100, label + ".phase")
            check(abs(s["to"][0] - s["from"][0]) > 0.001, "koi requires lateral travel")
        else:
            n = s.get("strokes", 1)
            check(type(n) == int and 1 <= n <= 10, "expected 1 to 10 strokes")
            for key in ("deck", "person"):
                if key in s:
                    media(root, s[key])


def texture(root, name):
    if name is None:
        return None
    im = cv.imread(str(media(root, name)), cv.IMREAD_UNCHANGED)
    check(
        im is not None and im.dtype == np.uint8 and im.ndim == 3 and im.shape[2] == 4,
        "use 8-bit RGBA atlases",
    )
    return cv.cvtColor(im, cv.COLOR_BGRA2RGBA)


def pose(s, f, w):
    a, b = [np.asarray(s[k]) * w.wh for k in ("from", "to")]
    t = (f * s.get("strokes", 1)) % 1 if f < 1 else 1
    return a + f * (b - a), math.atan2(*(b - a)[::-1]), 2.82 * t - 0.59


def contact(film, center, radius, amp):
    w = film.water
    if amp <= 0 or np.any(center < -radius) or np.any(center > w.wh + radius):
        return
    box = film.region(center, radius)
    d = (w.pos[box] - center) / radius
    q = np.maximum(0, 1 - (d * d).sum(2)) ** 3 * amp
    w.excite(box, d * q[..., None] * radius * 0.35, q * 4 * w.unit)


class Timeline:
    def __init__(self, s, root):
        self.seed = s["seed"]
        self.shots = s["shots"]
        self.refs = {
            i: tuple(texture(root, e.get(k)) for k in ("deck", "person"))
            for i, e in enumerate(self.shots)
            if e["type"] == "raft"
        }

    def excite(self, film, t, dt):
        w = film.water
        for e in self.shots:
            d = e["duration"]
            f = (t - e["at"]) / d
            r = w.scale * e.get("length", 0)
            if e["type"] == "koi":
                for pos, at, gain in [
                    ("from", 0, 0.88),
                    ("to", 1, 1),
                    ("to", 1.28, 0.53),
                ]:
                    if f - 1e-8 <= at < f + dt / d - 1e-8:
                        contact(
                            film, w.wh * e[pos], r * 0.28, gain * e.get("splash", 1)
                        )
            if e["type"] == "raft" and 0 <= f <= 1:
                p, a, phase = pose(e, f, w)
                axis = np.array([math.cos(a), math.sin(a)])
                x, y, wet = actors.tip(phase)
                q = p + (x * axis + y * axis[::-1] * [-1, 1]) * r / 144
                contact(film, q, r * 0.095, wet * dt * 12)
                contact(film, p + r * 0.4 * axis, r * 0.08, dt * 2.5)

    def draw(self, out, t, H, w, tilt):
        from ..optics import project

        shape = np.array(out.shape[1::-1])

        def screen(p):
            return project(H, p) * shape

        for j, e in enumerate(self.shots):
            f = (t - e["at"]) / e["duration"]
            if e["type"] == "underwater":
                continue
            if e["type"] == "koi" and -0.13 <= f < 2.39:
                a, b = screen(e["from"]), screen(e["to"])
                zoom = H[0, 0] / (H[2] @ np.r_[e["from"], 1])
                unit = min(shape) * zoom
                actors.leap(
                    out,
                    float(f),
                    a,
                    b,
                    min(2300, e["length"] * unit),
                    e["height"] * unit,
                    e.get("phase", 0),
                    e.get("color", "#BC381C"),
                    e.get("splash", 1),
                    self.seed + j,
                    e.get("trail"),
                )
            if e["type"] == "raft" and 0 <= f <= 1:
                p, angle, age = pose(e, f, w)
                length = e["length"] * w.scale
                pos = screen(p / w.wh)
                dx, dy = screen((p + [length, 0]) / w.wh) - pos
                y, x = np.mgrid[-48:48, -48:48].astype("f") * (length * 240 / 144 / 96)
                grid = np.dstack([w.height / w.unit, w.normal])
                field = cv.remap(
                    grid,
                    x + float(p[0]),
                    y + float(p[1]),
                    cv.INTER_LINEAR,
                    borderMode=cv.BORDER_REFLECT,
                )
                actors.vessel(
                    out,
                    pos,
                    angle,
                    math.hypot(dx, dy),
                    age,
                    1.27 - tilt,
                    field,
                    self.refs[j],
                    w.settings.get("sun", 0.59),
                    e.get("exposure", 0.78),
                )
        for e in self.shots:
            if e["type"] == "underwater" and t < e["duration"]:
                from .dive import surface_frame

                return surface_frame(
                    out,
                    float(t / e["duration"]),
                    pigment=e.get("color"),
                    density=e.get("density", 1),
                    bubbles=e.get("bubbles", 1),
                )
        return out
