"""Integrate the oil, shadows and water in the same camera. The input bath is generated in this run."""

import subprocess as sp
import time
from pathlib import Path

import cv2 as cv
import filmflow
import finale
import handoff
import look
import near
import numpy as np
import stamp
import tides
from finish import grade
from uhd import close, enc, finish


def plates():
    # The slight ease after writing ends on the same beat as the close-up.
    p = sp.Popen(
        [
            "ffmpeg",
            "-nostdin",
            "-xerror",
            "-v",
            "error",
            "-threads",
            "3",
            "-i",
            "bath.mp4",
            "-vf",
            "scale=in_color_matrix=bt709:out_range=pc,format=rgb24",
            "-f",
            "rawvideo",
            "-",
        ],
        stdout=sp.PIPE,
    )
    n = 0
    prev = None
    for i in range(748):
        raw = np.empty((1080, 1920, 3), "u1")
        if p.stdout.readinto(raw) != raw.nbytes:
            raise RuntimeError("incomplete painting pass")
        k = np.clip((n - 681) / 30, 0, 1)
        at = n + 15 * k * k * (3 - 2 * k)
        if i >= at - 1e-7:
            img = (
                raw
                if abs(i - at) < 1e-7
                else cv.addWeighted(prev, i - at, raw, 1 + at - i, 0)
            )
            yield img
            n += 1
        prev = raw
    p.stdout.close()
    if p.wait() or n != 733:
        raise RuntimeError("painting pass failed")


class Film:
    def __init__(self):
        layer = finale.coat(820)
        self.waves = tides.waves()
        self.mass = filmflow.material(layer)
        self.flow = filmflow.currents()
        self.veins = filmflow.veins(layer)
        self.stamp = stamp.LakeInk()
        for g in (self.mass, self.flow, self.veins):
            next(g)

    def step(self, i, b):
        field = next(self.waves)
        material = self.mass.send((field, b))
        current = self.flow.send(material)
        if i >= 700:
            current = self.veins.send((current, field))
        return field, current


def draw():
    start = time.monotonic()
    film = Film()
    front = plates()
    camera = []
    margins = []
    p = enc(Path("shanhe.mp4"), "1920x1080")
    count = 0

    def emit(i, z):
        nonlocal count
        if i != count:
            raise RuntimeError("frame discontinuity")
        z = look.paint(i, z)
        if i < 744:
            z = handoff.resolve(i, z)
        p.stdin.write(z)
        if i in (
            0,
            21,
            32,
            45,
            58,
            69,
            103,
            121,
            143,
            192,
            207,
            264,
            313,
            356,
            391,
            402,
            406,
            419,
            433,
            450,
            512,
            584,
            646,
            651,
            655,
            660,
            663,
            665,
            669,
            674,
            680,
            689,
            697,
            701,
            705,
            709,
            710,
            711,
            712,
            715,
            721,
            725,
            734,
            742,
            744,
            751,
            762,
            776,
            790,
            807,
            816,
            825,
            832,
            835,
            842,
            860,
            875,
            904,
            947,
        ):
            cv.imwrite(
                f"stats/f{i:03d}.jpg",
                cv.resize(z, (640, 360), interpolation=cv.INTER_AREA)[:, :, ::-1],
                [1, 97],
            )
        if i % 24 == 0 or i == 947:
            print("water", i, round(time.monotonic() - start, 1), flush=True)
        count += 1

    overlap = {}
    for i in range(948):
        b = next(front) if i <= 732 else None
        if i == 733 and next(front, None) is not None:
            raise ValueError("retiming overflow")
        w, c = film.step(i, b)
        ink = None
        if i >= 654:
            # The same thin film supplies both the writing close-up and the panorama.
            layer = film.stamp.layer(i, w)
            if i >= 710:
                ink = cv.resize(layer, (336, 336), interpolation=cv.INTER_AREA)
                ink[:, :, :3] *= ink[:, :, 3:]
        if i <= 732:
            b = near.near(i, grade(b, i), w, c)
            if i >= 654:
                b = stamp.closeup(b, i, layer)
            b = stamp.leap(i, b)
            if i <= 710:
                emit(i, b)
            else:
                overlap[i] = b
        if i >= 710:
            raw, pose = finale.frame(i, w, c, ink)
            if not np.isfinite(pose).all():
                raise ValueError("invalid pose")
            camera.append([i, *pose])
            land, pigment = finale.profile()
            visible = (land >= 0) & (land < 1080) & (pigment < 1080)
            if visible.any():
                margins.append([i, float(np.min((pigment - land)[visible]))])
            if i == 710:
                a = raw

            elif i == 711:
                mid = raw
            else:
                z = grade(finish(a, mid, raw, i - 1), i - 1)
                if i - 1 in overlap:
                    z = handoff.bridge(overlap.pop(i - 1), z, i - 1)
                emit(i - 1, z)
                a, mid = mid, raw
    emit(947, grade(finish(a, mid, mid, 947), 947))
    close(p)
    if count != 948:
        raise ValueError("bad duration")
    np.savetxt("stats/raft.csv", camera, fmt="%.6f", delimiter=",")
    np.savetxt("stats/shore.csv", margins, fmt="%.3f", delimiter=",")


if __name__ == "__main__":
    draw()
