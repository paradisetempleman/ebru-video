from pathlib import Path

import cv2 as cv
import numpy as np
from scipy.interpolate import PchipInterpolator
from scipy.spatial import cKDTree

cv.setNumThreads(2)


def curve(pts):
    a = np.array(pts)
    return PchipInterpolator(a[:, 0], a[:, 1:], extrapolate=False)


approach = curve(
    [
        (0, 134, 553, 3.70),
        (1.27, 142, 561, 3.39),
        (2.6, 155, 560, 3.03),
        (3.6, 212, 541, 2.91),
        (4.48, 263, 499, 2.56),
        (5.23, 249, 437, 2.10),
        (6.32, 181, 293, 2.16),
        (6.99, 183, 335, 2.42),
        (7.37, 207, 304, 2.29),
        (7.82, 252, 225, 1.86),
        (9.4, 371, 275, 1.69),
        (10.75, 465, 381, 1.66),
        (11.91, 607, 402, 1.87),
        (12.61, 839, 370, 2.09),
        (13.42, 921, 362, 2.31),
        (14.33, 923, 371, 2.33),
        (14.99, 923, 399, 2.18),
        (15.58, 922, 383, 2.26),
        (16.79, 923, 372, 2.41),
        (17.39, 920, 382, 2.54),
        (17.85, 935, 345, 2.27),
        (18.30, 937, 193, 2.47),
        (18.73, 983, 143, 2.87),
        (19.53, 1009, 211, 2.43),
        (20.59, 1003, 317, 2.43),
        (21.8, 981, 446, 2.05),
        (22.43, 952, 441, 1.61),
        (22.96, 884, 270, 1.48),
        (23.61, 832, 232, 1.79),
        (24.44, 799, 318, 1.78),
        (25.5, 796, 388, 1.61),
        (26.24, 810, 469, 1.83),
        (26.78, 845, 550, 2.12),
        (27.23, 907, 597, 2.72),
        (27.69, 942, 623, 3.56),
        (28.416666666666668, 944, 626, 3.88),
        (41.05, 944, 626, 3.88),
    ]
)


def bend(x):
    v = np.clip(x, 0, 1)
    return v * v * (3 - 2 * v)


def cam(t):
    q = approach(t)
    a = np.asarray(t)
    u = np.clip((a - 30.25) / 2.75, 0, 1)

    def ramp(u):
        r = 0.235

        def enter(b):
            return 0.5 * (b - r / np.pi * np.sin(b * np.pi / r)) / (1 - r)

        return np.where(
            u < r,
            enter(u),
            np.where(u > 1 - r, 1 - enter(1 - u), (u - r / 2) / (1 - r)),
        )

    s = ramp(u)
    z = 3.88 * np.exp(np.log(0.823 / 3.88) * s)
    ex = 77.6 + (0.823 * 412 - 77.6) * s
    ey = 360 - 75 * z + 4.72 - (364.72 - 360 * 0.823) * bend((u - 0.15) / 0.85)
    x = 964 - ex / z
    y = 645 - ey / z - 75 * bend((u - 0.49) / 0.51)
    return np.where((a >= 30.25)[..., None], np.stack([x, y, z], axis=-1), q)


blue = [
    (0, 504, 500, 0),
    (1.92, 468, 515, 0),
    (2.32, 249, 538, 0),
    (2.625, 171, 558, 0),
    (2.75, 172, 557, 1),
    (3.04, 194, 554, 1),
    (3.47, 248, 529, 1),
    (3.99, 333, 495, 1),
    (4.31, 371, 474, 0.97),
    (4.47, 378, 471, 0.88),
    (4.62, 376, 473, 0),
    (4.76, 341, 480, 0),
    (4.92, 292, 518, 0),
    (5.04, 286, 518, 1),
    (5.27, 207, 445, 1),
    (5.56, 97, 394, 1),
    (5.78, 55, 320, 1),
    (6.19, 66, 151, 1),
    (6.31, 78, 174, 0.34),
    (6.45, 113, 276, 0.07),
    (6.65, 176, 401, 0.93),
    (6.945, 180, 296, 1),
    (7.09, 207, 272, 0.64),
    (7.47, 238, 117, 0.95),
    (7.79, 278, 15, 1),
    (7.95, 283, 33, 0.25),
    (8.36, 313, 288, 0.96),
    (8.57, 357, 332, 0.54),
    (9.01, 436, 157, 1),
    (9.18, 454, 205, 0.26),
    (9.47, 474, 392, 0.67),
    (9.65, 463, 430, 1),
    (10.02, 422, 287, 1),
    (10.15, 403, 307, 0.31),
    (10.42, 356, 422, 0.68),
    (10.68, 416, 468, 1),
    (11.04, 601, 461, 1),
    (11.28, 634, 445, 1),
    (11.48, 558, 421, 1),
    (11.84, 683, 401, 1),
    (12.06, 791, 405, 1),
    (12.25, 862, 390, 1),
    (12.37, 907, 371, 1),
    (12.44, 922, 361, 1),
]
# The point winds a little gold into the red pool and combs both shoulders.
coil = [
    (12.54, 937, 352, 1),
    (12.69, 932, 337, 1),
    (12.84, 905, 343, 1),
    (13.01, 897, 368, 1),
    (13.14, 913, 392, 1),
    (13.29, 887, 380, 1),
    (13.47, 870, 339, 1),
    (13.63, 899, 298, 0.93),
    (13.73, 922, 291, 0.84),
    (13.87, 960, 313, 1),
    (14.04, 982, 360, 1),
    (14.22, 960, 407, 1),
    (14.36, 927, 439, 1),
    (14.49, 920, 455, 1),
    (14.61, 919, 477, 1),
    (14.76, 926, 496, 1),
    (14.89, 949, 504, 0.97),
    (15.01, 965, 510, 0.48),
    (15.08, 993, 502, 0),
]
red = [
    (15.30, 1218, 293, 0),
    (15.64, 1396, 113, 0),
    (15.92, 1325, 139, 0),
    (16.34, 1032, 263, 0),
    (16.54, 969, 319, 0.0),
    (16.625, 950, 331, 0),
    (16.77, 932, 347, 0.91),
    (16.87, 930, 355, 1),
    (17.04, 907, 400, 0.96),
    (17.23, 876, 437, 0.91),
    (17.37, 889, 452, 1),
    (17.55, 964, 420, 0.95),
    (17.68, 984, 382, 0.88),
    (17.81, 966, 342, 1),
    (17.973, 921, 278, 0.985),
    (18.105, 894, 202, 0.95),
    (18.21, 901, 139, 0.96),
    (18.284, 922, 104, 0.948),
]
import pen

red += pen.control()
red.extend([(27.105, 844, 648, 0), (27.34, 1450, 211, 0), (41.05, 1950, 190, 0)])
tip = curve(blue + coil + red)
times = np.arange(3938) / 96
raw = tip(np.arange(5906) / 144)
dynamics = np.ascontiguousarray(np.c_[raw, 26 * (1 - raw[:, 2]) ** 1.6], dtype="f")
assert dynamics.shape == (5906, 4)
for last, upcoming in zip(pen.marks, pen.marks[1:]):
    tt = np.arange(5906) / 144
    u = np.clip((tt - last[-1, 0]) / (upcoming[0, 0] - last[-1, 0]), 0, 1)
    off = (u > 0) & (u < 1)
    dynamics[off, 2] = 0
    dynamics[off, 3] = np.maximum(dynamics[off, 3], np.sin(u[off] * np.pi) * 28)
tracks = np.ascontiguousarray(np.c_[tip(times), cam(times)], dtype="f")
# Dense material parcels. Each is tied to a station on ONE pass; no distance/front propagation.
# The binding stores only the time of that station, never a pre-rendered opacity timeline.
groups = [
    ("河湾", 3.48, 4.46),
    ("左峰", 5.05, 6.19),
    ("塔", 6.65, 6.94),
    ("主峰", 7.09, 7.8),
    ("主峰南麓", 7.99, 8.42),
    ("远峰", 8.58, 8.98),
    ("近峰", 9.65, 10.03),
    ("回水", 10.62, 11.86),
    ("流苏", 14.45, 14.98),
    ("灯面", 12.415, 12.98),
]


def bind():
    sections = []
    report = []
    for mat, (W, H) in enumerate([(770, 720), (294, 280)]):
        res = 4 if mat == 1 else 2
        py, px = np.mgrid[: H * res, : W * res].astype("f") / res
        if mat == 0:
            x, y = px, py
            base = cv.imread("art/land4.png")
            c = cv.resize(base, (2560, 1440), interpolation=cv.INTER_CUBIC)[
                :, :1540, ::-1
            ].astype("f")
            _r, g, _b = c.transpose(2, 0, 1)
            alpha = (
                np.clip((224 - g) / 34, 0, 1)
                * np.clip((770 - x) / 68, 0, 1)
                * np.clip(y / 16, 0, 1)
                * np.clip((x - 9 + 6 * np.sin(0.048 * y)) / 52, 0, 1)
                * np.clip((720 - y) / 18, 0, 1)
            )
            # Curved boundaries follow the cloud banks and the foot of each ridge.
            x1 = x + 7 * np.sin(y * 0.038) + 4 * np.sin(y * 0.113 + x * 0.046)
            sep = np.interp(
                x,
                [0, 85, 169, 227, 293, 316, 408, 512, 603, 770],
                [473, 446, 456, 460, 453, 449, 455, 454, 392, 367],
            ) + 6 * np.sin(0.037 * x)
            ids = np.where(
                x1 < np.interp(y, [0, 175, 226, 300, 419], [103, 117, 146, 155, 173]),
                1,
                np.where(
                    x1
                    < np.interp(y, [0, 160, 216, 297, 421], [346, 348, 363, 377, 355]),
                    3,
                    5,
                ),
            )
            ids[(x1 < 374) & (y > 210 + 0.004 * (x - 283) ** 2) & (x1 > 204)] = 4
            ids[
                (x1 > np.interp(y, [241, 303, 366, 463], [398, 387, 346, 302]))
                & (y > 267 + 0.00085 * (x - 420) ** 2)
                & (x1 < 548)
            ] = 6
            tower = ((x - 176) / 55) ** 2 + ((y - 361) / 90) ** 2
            ids[(tower < 1.08) | ((x > 138) & (x < 211) & (y > 316) & (y < 412))] = 2
            ids[y >= sep] = 0
            ids[
                (x1 > 396)
                & (y >= sep)
                & (y < np.interp(x, [390, 583, 683], [502, 512, 596]))
            ] = 7
            ids[(x1 > 536) & (y < 524)] = 7
            ids[(y > 529) & (x > 575)] = 0
            alpha *= 1 - np.clip((x - 477) / 100, 0, 1) * np.clip((y - 540) / 53, 0, 1)
            alpha *= 1 - 0.8 * np.clip((y - 667) / 53, 0, 1) * np.clip(
                (x - 371) / 140, 0, 1
            )
        else:
            if mat == 1:
                x, y = px + 778, py + 256
                u, v = (x - 922) * 4.47 + 642, (y - 360) * 4.47 + 452
                ids = np.where(y > 454, 8, 9)
            else:
                x, y = px + 733, py + 190
                u, v = (x - 922) / 0.382 + 485, (y - 367) / 0.366 + 482
                ids = (
                    np.digitize(
                        np.arctan2(u - 448, 710 - v), [-0.895, -0.226, 0.39, 0.973]
                    )
                    + 10
                )
                ids[v > 725] = 15
                ids[(v > 760) & (v < 1082) & (u > 581)] = 16
                ids[(v >= 1082)] = 17
                ids[(v > 715) & (v <= 760) & (u > 484)] = 14
                ids[(v > 715) & (v <= 760) & (u < 370)] = 10
            im = cv.imread("art/" + "lantern4" + ".png", -1)
            cc = cv.remap(im, u, v, cv.INTER_LINEAR)
            c = cc[:, :, :3][:, :, ::-1].astype("f")
            alpha = cc[:, :, 3].astype("f") / 252
        for gid in sorted(np.unique(ids)):
            if mat == 0:
                sel0 = (ids == gid).astype("f")
                size = 18 if gid != 2 else 10
                prob = cv.resize(
                    cv.GaussianBlur(
                        cv.resize(sel0, (385, 360), interpolation=cv.INTER_AREA),
                        (0, 0),
                        size / 2,
                    ),
                    (1540, 1440),
                )
                if gid == 2:
                    prob = np.maximum(
                        prob,
                        ((ids == 2) & (np.abs(x - 180) < 33) & (y < 411)).astype("f"),
                    )
                if gid != 2:
                    prob *= np.where(
                        (np.abs(x - 180) < 32) & (y > 300) & (y < 412), 0.0, 1.0
                    )
                mass = prob * alpha
            elif mat == 2:
                mass = alpha * cv.GaussianBlur((ids == gid).astype("f"), (0, 0), 5)
            else:
                mass = alpha * (ids == gid)
            sel = mass > 0.024
            if not np.any(sel):
                continue
            label, t0, t1 = groups[gid]
            xx, yy = x[sel], y[sel]
            loc = np.column_stack((xx, yy))
            lo = int(np.ceil(t0 * 96))
            hi = int(t1 * 96)
            # Assign by the visible stroke's longitudinal coordinate, so a neighbouring
            # peak or petal cannot start merely because the needle passed near it.
            if gid in (1, 2, 3, 4, 5, 6, 15, 17):
                index = cKDTree(tracks[lo : hi + 1, 1, None]).query(yy[:, None])[1] + lo
            elif gid == 9:
                X = (xx - 922) / 118
                Y = (yy - 360) / 91
                rho = np.minimum(1, np.hypot(X, Y))
                # The central pigment wets first. Feed through reached stations only.
                index = np.clip(
                    96 * (12.448 + 0.247 * rho**1.87 + 0.007 * np.sin(4 * X - 3 * Y)),
                    lo,
                    hi,
                )
            elif gid == 8:
                # Order by actual path length along the downward strand.
                dist = np.clip(((yy - 453) + 0.46 * np.maximum(0, xx - 922)) / 80, 0, 1)
                index = np.clip(
                    96 * (14.46 + 0.463 * dist + 0.009 * np.sin(0.25 * xx)), lo, hi
                )
            else:
                index = cKDTree(tracks[lo : hi + 1, :2]).query(loc)[1] + lo
            if gid not in (8, 9):
                # Continuous projection onto the two candidate path segments around the nearest sample.
                ia = np.maximum(lo, index - 1)
                ib = np.minimum(hi, index + 1)

                def project(ia, ib, gid=gid, yy=yy, loc=loc):
                    aa = tracks[ia, :2]
                    dd = tracks[ib, :2] - aa
                    if gid in (1, 2, 3, 4, 5, 6, 15, 17):
                        d = dd[:, 1]
                        r = np.clip((yy - aa[:, 1]) * d / np.maximum(d * d, 1e-7), 0, 1)
                        err = (yy - aa[:, 1] - r * d) ** 2
                    else:
                        r = np.clip(
                            ((loc - aa) * dd).sum(1)
                            / np.maximum((dd * dd).sum(1), 1e-7),
                            0,
                            1,
                        )
                        err = ((loc - aa - r[:, None] * dd) ** 2).sum(1)
                    return err, ia + (ib - ia) * r

                ea, ta = project(ia, index)
                eb, tb = project(index, ib)
                index = np.where(ea < eb, ta, tb)
            assert np.all(tracks[index.astype(int), 2] > 0)

            if gid == 0:
                # The underside flows from the existing blue pool as the second stroke takes hold.
                index = np.maximum(
                    index, 96 * (3.51 + 0.91 * np.clip((yy - 497) / 205, 0, 1))
                )
            feeder = np.zeros((len(index), 3), dtype="f")
            if gid == 0:
                # Within the deposited blue, let the gold seams unfurl along the river course.
                bends = np.array(
                    [
                        [389, 475],
                        [346, 491],
                        [180, 515],
                        [127, 544],
                        [154, 572],
                        [317, 600],
                        [397, 631],
                        [301, 667],
                        [97, 683],
                        [15, 714],
                    ]
                )
                length = np.cumsum(
                    np.r_[0, np.linalg.norm(np.diff(bends, axis=0), axis=1)]
                )
                pix = np.arange(0, length[-1], 0.52)
                guide = PchipInterpolator(length, bends)(pix)
                q = cKDTree(guide).query(loc)[1]
                feeder[:, :2] = guide[q]
                feeder[:, 2] = (
                    4.87
                    + 1.31 * (pix[q] / length[-1])
                    + 0.055 * np.cos(xx * 0.019 + yy * 0.025)
                )
            if gid in (8, 9):
                X = (xx - 922) / 118
                Y = (yy - 360) / 91
                rho = np.hypot(X, Y)
                feeder[:, 0] = rho
                feeder[:, 1] = np.arctan2(Y, X)
                feeder[:, 2] = (
                    np.sin(X * 9 + np.sin(Y * 4) * 2.13) * 0.52
                    + np.sin(7 * Y + 4 * X) * 0.3
                    + 0.18 * np.cos(17 * X - 13 * Y)
                )
            report.append(
                [
                    label,
                    round(index.min() / 96, 4),
                    round(index.max() / 96, 4),
                    len(index),
                ]
            )
            sections.append(
                np.c_[
                    loc,
                    index,
                    c[sel],
                    mass[sel] * (2 / res) ** 2,
                    np.full(len(index), mat),
                    np.full(len(index), gid),
                    feeder,
                ]
            )
    parcels = np.concatenate(sections).astype("f")
    parcels = parcels[np.argsort(parcels[:, 2], kind="stable")]
    Path("stats/分笔绑定.csv").write_text(
        "笔画,首个针位秒,最后针位秒,采样数\n"
        + "\n".join(",".join(map(str, row)) for row in report)
    )
    np.savetxt(
        "stats/路径.csv",
        np.c_[times, tracks][::4],
        fmt="%.4f",
        delimiter=",",
        header="second,x,y,pressure,cameraX,cameraY,zoom",
    )
    return np.ascontiguousarray(parcels)


if __name__ == "__main__":
    print(bind().shape)
