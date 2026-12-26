"""Scene validation, keyframes and editable shot definitions."""

import itertools
import json
import math
import re
from pathlib import Path

import numpy as np

PRESETS = {
    "danxia": [
        "#123965",
        "#1E6990",
        "#126A63",
        "#50AD99",
        "#F3DB9D",
        "#FDF3DA",
        "#ECA64D",
    ],
    "claret": ["#671929", "#BB2529", "#E85032", "#F48A42", "#FFF0C5", "#D4933C"],
    "ink": ["#091E29", "#152F3B", "#214354", "#6B847E", "#AD9D72"],
    "jade": ["#154956", "#227461", "#47A179", "#FBEDC2", "#E9AA45"],
    "sun": ["#A02116", "#E64A25", "#FF992F", "#F8DC7A", "#902C24"],
}
TYPES = {
    "drop": {"at", "duration", "center", "radius", "palette", "rings", "aspect"},
    "stroke": {"at", "duration", "points", "width", "palette", "pull", "tool"},
    "drag": {"at", "duration", "points", "width", "pull", "tool"},
    "burst": {"at", "duration", "center", "radius", "force"},
    "motif": {"at", "duration", "image", "box", "points", "pull", "tool", "width"},
}
COMMON = {
    "name",
    "width",
    "height",
    "fps",
    "duration",
    "seed",
    "grid",
    "water",
    "camera",
    "shots",
    "events",
    "audio",
}


def check(ok, msg):
    if not ok:
        raise ValueError(msg)


def number(x, low, high, label):
    check(
        type(x) in (int, float) and math.isfinite(x) and low <= x <= high,
        f"{label} must be in [{low}, {high}]",
    )


def point(p, label):
    check(isinstance(p, list) and len(p) == 2, f"{label} requires [x,y]")
    for x in p:
        number(x, 0, 1, label)


def colors(p):
    if isinstance(p, str):
        p = PRESETS.get(p)
    check(
        isinstance(p, list)
        and 1 <= len(p) <= 32
        and all(isinstance(x, str) and re.fullmatch("#[a-fA-F0-9]{6}", x) for x in p),
        "unknown palette or invalid #RRGGBB list",
    )
    return np.array([list(bytes.fromhex(h[1:])) for h in p], np.float32)


def media(root, name):
    check(
        isinstance(name, str) and name and not Path(name).is_absolute(),
        "use a relative local media path",
    )
    root = Path(root).resolve()
    path = (root / name).resolve()
    check(
        path.is_relative_to(root) and path.is_file(),
        f"file missing or outside scene directory: {name}",
    )
    return path


def read_scene(path):
    path = Path(path).resolve()
    data = json.loads(path.read_text(encoding="utf8"))
    validate(data, path.parent)
    return data


def validate(s, root):
    check(isinstance(s, dict), "scene must be an object")
    check(not set(s) - COMMON, f"unexpected scene fields: {set(s) - COMMON}")
    check(isinstance(s.get("name"), str) and s["name"].strip(), "name required")
    for key, low, high in [
        ("width", 128, 4096),
        ("height", 128, 4096),
        ("fps", 1, 60),
        ("grid", 144, 2048),
        ("seed", 0, 2**32 - 1),
    ]:
        check(type(s.get(key)) == int, f"{key} must be an integer")
        number(s[key], low, high, key)
    check(not (s["width"] % 2 or s["height"] % 2), "width and height must be even")
    check(0.35 <= s["width"] / s["height"] <= 3, "unsupported aspect ratio")
    number(s.get("duration"), 0.25, 600, "duration")
    check(
        abs(s["duration"] * s["fps"] - round(s["duration"] * s["fps"])) < 1e-6
        and s["duration"] * s["fps"] >= 2,
        "duration * fps must be an integer >= 2",
    )
    w = s.get("water", {})
    check(
        isinstance(w, dict)
        and not set(w) - {"light", "waves", "current", "sun", "rebound", "adhesion"},
        "invalid water keys",
    )
    check(
        w.get("light", "dawn") in ("dawn", "porcelain", "dusk"), "invalid water.light"
    )
    for key in ("waves", "current", "rebound", "adhesion"):
        number(w.get(key, 1), 0, 2, "water." + key)
    number(w.get("sun", 0.59), 0.12, 0.88, "water.sun")
    if "audio" in s:
        audio = media(root, s["audio"])
        check(
            audio.suffix.lower() in (".wav", ".flac", ".m4a", ".mp3", ".aac", ".ogg"),
            "use a local audio file",
        )
    timeline = s.get("camera")
    check(isinstance(timeline, list) and timeline, "provide camera keys")
    last = -1
    for key in timeline:
        check(
            isinstance(key, list) and len(key) == 5,
            "camera key: [seconds, x, y, zoom, tilt]",
        )
        t, x, y, z, a = key
        number(t, 0, s["duration"], "key time")
        point([x, y], "camera")
        number(z, 1, 6, "zoom")
        number(a, 0, 58, "tilt")
        check(t > last, "camera times must increase")
        last = t
    check(timeline[0][0] == 0, "first camera key must be at 0")
    shots = s.get("shots", [])
    check(
        isinstance(shots, list) and len(shots) <= 16, "shots: expected up to 16 items"
    )
    if shots:
        from .cine.timeline import validate_shots

        validate_shots(shots, s["duration"], s["fps"], root)
    events = s.get("events")
    check(
        isinstance(events, list) and len(events) <= 300 and (events or shots),
        "supply events or shots (max 300 events)",
    )
    last = -1
    busy = -1
    for i, e in enumerate(events):
        label = f"events[{i}]"
        check(
            isinstance(e, dict)
            and isinstance(e.get("type"), str)
            and e["type"] in TYPES,
            label + ": unknown event",
        )
        k = e["type"]
        check(not set(e) - TYPES[k] - {"type"}, label + ": unknown keys")
        number(e.get("at"), 0, s["duration"], label + ".at")
        number(e.get("duration"), 1 / s["fps"], s["duration"], label + ".duration")
        check(
            e["at"] >= last and e["at"] + e["duration"] <= s["duration"] + 1e-7,
            label + ": events must be sorted and end inside scene",
        )
        last = e["at"]
        if k in ("drop", "burst"):
            point(e.get("center"), label)
            number(e.get("radius"), 0.001, 1, label + ".radius")
            number(e.get("force", 1), 0, 2, label + ".force")
            number(e.get("aspect", 1), 0.2, 5, label + ".aspect")
            number(e.get("rings", 9), 1, 45, label + ".rings")
        else:
            ps = e.get("points")
            check(
                isinstance(ps, list) and 2 <= len(ps) <= 2048,
                label + ": provide a polyline",
            )
            for p in ps:
                point(p, label)
            check(
                all(a != b for a, b in itertools.pairwise(ps)),
                label + ": duplicate neighbour points",
            )
            number(e.get("width", 0.03), 0.001, 0.35, label + ".width")
            number(e.get("pull", 0.7), 0, 2, label + ".pull")
            check(
                e.get("tool", "needle") in ("needle", "pole", "none"),
                label + ": unknown tool",
            )
            if e.get("tool", "needle") != "none":
                check(e["at"] >= busy - 1e-7, label + ": two visible tools overlap")
                busy = e["at"] + e["duration"]
        if k in ("drop", "stroke"):
            colors(e.get("palette"))
        if k == "motif":
            if e.get("image") in ("@peaks", "@seal"):
                f = Path("builtin.png")
            else:
                f = media(root, e.get("image"))
            check(f.suffix.lower() == ".png", "motif expects a PNG")
            box = e.get("box")
            check(isinstance(box, list) and len(box) == 4, "box requires [x,y,w,h]")
            point(box[:2], label)
            point(box[2:], label)
            check(
                min(box[2:]) > 0 and max(box[0] + box[2], box[1] + box[3]) <= 1.000001,
                "motif must fit the lake",
            )
    return s


def ease(a):
    a = np.clip(a, 0, 1)
    return a * a * (3 - 2 * a)


def pose(s, t):
    keys = s["camera"]
    for a, b in itertools.pairwise(keys):
        if t <= b[0]:
            f = ease((t - a[0]) / (b[0] - a[0]))
            return np.array(a[1:]) * (1 - f) + np.array(b[1:]) * f
    return np.array(keys[-1][1:], float)
