import itertools
from pathlib import Path

import cv2 as cv
import numpy as np
from scipy.interpolate import PchipInterpolator
from scipy.spatial import cKDTree

sheet = cv.imread("art/ink9.png", 0)
assert sheet.shape == (1536, 1024)
# Each stroke is traced on the new 1024 x 1536 Image sheet; coordinates follow the brush core.
samples = [
    (
        "一",
        18.33,
        18.88,
        (536, 7, 916, 169),
        [[(560, 121), (605, 119), (642, 112), (723, 75), (828, 47), (868, 62)]],
    ),
    (
        "水",
        18.96,
        19.99,
        (470, 177, 1017, 574),
        [
            [
                (537, 397),
                (539, 411),
                (594, 381),
                (644, 341),
                (613, 424),
                (565, 487),
                (486, 562),
            ],
            [
                (667, 191),
                (698, 223),
                (702, 264),
                (682, 343),
                (700, 508),
                (686, 535),
                (632, 494),
                (615, 449),
            ],
            [(784, 258), (798, 283), (776, 308), (716, 353), (680, 365)],
            [(701, 367), (777, 407), (866, 441), (950, 459), (991, 491), (981, 531)],
        ],
    ),
    (
        "引",
        20.06,
        20.68,
        (587, 562, 838, 837),
        [
            [
                (610, 620),
                (631, 625),
                (680, 598),
                (663, 626),
                (624, 671),
                (662, 648),
                (625, 705),
                (657, 689),
                (671, 705),
                (653, 765),
                (627, 794),
                (608, 786),
            ],
            [(722, 592), (761, 578), (756, 610), (744, 687), (748, 783), (730, 826)],
        ],
    ),
    (
        "群",
        20.75,
        21.78,
        (557, 817, 817, 1169),
        [
            [
                (632, 855),
                (681, 840),
                (674, 890),
                (593, 953),
                (626, 919),
                (683, 877),
                (634, 921),
                (582, 976),
            ],
            [(653, 858), (632, 970), (568, 1058)],
            [(626, 960), (641, 985), (652, 963), (678, 951), (666, 980), (682, 981)],
            [
                (704, 861),
                (714, 884),
                (755, 840),
                (775, 834),
                (744, 890),
                (714, 911),
                (741, 890),
                (712, 928),
                (698, 956),
                (764, 920),
                (773, 949),
                (717, 955),
                (696, 994),
                (754, 952),
            ],
            [(739, 918), (737, 991), (729, 1046), (709, 1149)],
        ],
    ),
    (
        "山",
        21.85,
        22.58,
        (422, 1135, 912, 1521),
        [
            [(635, 1143), (680, 1185), (668, 1276), (659, 1328), (611, 1289)],
            [
                (568, 1264),
                (512, 1340),
                (490, 1412),
                (548, 1388),
                (741, 1299),
                (766, 1264),
            ],
            [
                (771, 1225),
                (826, 1226),
                (844, 1260),
                (815, 1353),
                (750, 1412),
                (628, 1483),
            ],
        ],
    ),
    (
        "萬",
        22.96,
        23.97,
        (51, 0, 483, 448),
        [
            [(144, 203), (167, 213), (324, 155), (365, 133)],
            [(218, 73), (234, 154), (341, 48), (380, 48), (325, 119), (255, 164)],
            [
                (231, 204),
                (237, 291),
                (265, 217),
                (352, 198),
                (319, 269),
                (225, 304),
                (292, 249),
                (288, 354),
                (335, 331),
            ],
            [
                (227, 323),
                (224, 392),
                (218, 404),
                (227, 315),
                (77, 437),
                (192, 337),
                (405, 269),
                (443, 288),
                (419, 369),
                (361, 417),
                (310, 384),
            ],
        ],
    ),
    (
        "里",
        24.02,
        24.59,
        (204, 443, 371, 635),
        [
            [
                (235, 474),
                (235, 538),
                (259, 492),
                (330, 455),
                (339, 465),
                (286, 548),
                (267, 516),
                (309, 489),
                (282, 578),
            ],
            [(262, 582), (303, 558), (271, 608), (342, 589)],
        ],
    ),
    (
        "在",
        24.65,
        25.19,
        (154, 633, 383, 813),
        [
            [(228, 683), (252, 697), (317, 665)],
            [(281, 651), (302, 649), (246, 724), (182, 805)],
            [(245, 723), (256, 740), (249, 791)],
            [(274, 745), (329, 715), (328, 711), (301, 761), (361, 751)],
        ],
    ),
    (
        "懷",
        25.24,
        26.32,
        (57, 804, 526, 1195),
        [
            [(144, 932), (103, 1033), (110, 1011), (167, 908)],
            [(198, 853), (225, 843), (185, 966), (167, 1124), (197, 1080)],
            [(189, 934), (213, 948)],
            [(308, 820), (340, 845), (298, 947), (324, 886), (359, 851), (278, 877)],
            [(249, 922), (255, 990), (320, 945), (390, 897), (342, 957), (263, 1000)],
            [(243, 1049), (335, 1002), (309, 1030), (163, 1177)],
            [
                (356, 1047),
                (392, 1005),
                (377, 1022),
                (307, 1074),
                (293, 1140),
                (338, 1111),
            ],
            [(275, 1072), (365, 1063), (462, 1101), (503, 1120), (469, 1151)],
        ],
    ),
    (
        "中",
        26.38,
        27.015,
        (109, 1160, 411, 1536),
        [
            [
                (162, 1248),
                (152, 1305),
                (182, 1342),
                (170, 1308),
                (302, 1234),
                (341, 1230),
                (290, 1293),
                (224, 1345),
                (305, 1298),
            ],
            [(252, 1171), (274, 1201), (258, 1318), (249, 1445), (236, 1532)],
        ],
    ),
]


def transform(x, y, i):
    X = 924 + (x - 512) * 0.393
    Y = 351 + (y - 768) * 0.398
    # Independent brush extensions and changes of character size. Apply to both guide and ink.
    if i <= 4:
        Y = Y - 0.119 * np.maximum(0, Y - 105)
        if i == 1:
            X = X + 0.26 * np.maximum(0, x - 795) * 0.393
            Y = Y + 0.12 * np.maximum(0, x - 805) * 0.398
        if i == 4:
            X = X - 0.18 * np.maximum(0, 690 - x) * 0.393
            Y = Y + 0.105 * np.maximum(0, y - 1320) * 0.398
    else:
        Y = Y - 0.15 * np.maximum(0, Y - 145)
        if i == 5:
            X = X - 0.24 * np.maximum(0, 204 - x) * 0.393
        if i == 8:
            X = X + 0.28 * np.maximum(0, x - 353) * 0.393
        if i == 9:
            k = np.clip((y - 1341.0) / 195, 0, 1)
            Y = Y + 108 * k
            X = X - 16 * k * k + 3 * np.sin(k * 3.14159)
    return X, Y


rows = []
marks = []
sequence = []
for i, (ch, lo, hi, box, lines) in enumerate(samples):
    pp = []
    for line in lines:
        pts = np.array([transform(x, y, i) for x, y in line])
        arc = np.r_[0, np.cumsum(np.linalg.norm(np.diff(pts, axis=0), axis=1))]
        pp.append(
            PchipInterpolator(arc, pts)(
                np.linspace(0, arc[-1], max(30, int(arc[-1] * 3)))
            )
        )
    spans = [len(a) ** 0.80 for a in pp]
    gaps = [
        min(0.10, 0.011 + 0.00073 * np.linalg.norm(pp[j][-1] - pp[j + 1][0]))
        for j in range(len(pp) - 1)
    ]
    step = (hi - lo - sum(gaps)) / sum(spans)
    parts = []
    begin = lo
    for j, a in enumerate(pp):
        r = np.linspace(0, 1, len(a))
        d = step * spans[j]
        ts = begin + d * (0.69 * r + 0.31 * (0.5 - np.cos(r * np.pi) * 0.5))
        b = np.c_[ts, a, np.ones(len(a)) * 0.90]
        parts.append(b)
        sequence.extend(b.tolist())
        begin += d
        if j < len(gaps):
            k = (a[-1] + pp[j + 1][0]) * 0.5
            sequence.append([begin + gaps[j] / 2, k[0] + 0.6, k[1] - 2, 0.14])
            begin += gaps[j]
    marks.append(np.vstack(parts))
    rows.append((ch, 0, 0, 0, 0, lo, hi, lines))


def control():
    pts = sequence.copy()
    for j in range(9):
        mid = (marks[j][-1] + marks[j + 1][0]) * 0.5
        mid[2] -= 13
        mid[-1] = 0
        pts.append(mid.tolist())
    return sorted(pts, key=lambda u: u[0])


def material():
    # Connected-component ownership disambiguates the long overlapping leads and tails.
    mask = np.clip((247 - sheet.astype("f")) / 236, 0, 1)
    count, labs, stats, _centres = cv.connectedComponentsWithStats(
        (mask > 0.065).astype("uint8")
    )
    np.vstack(marks)
    ownership = np.concatenate([np.full(len(m), i) for i, m in enumerate(marks)])
    raw = []
    owner = []
    for g, item in enumerate(samples):
        for l in item[-1]:
            for v, w in itertools.pairwise(l):
                raw.extend(np.linspace(v, w, 30))
                owner.extend([g] * 30)
    tree = cKDTree(raw)
    ownership = np.array(owner)
    out = []
    for j in range(1, count):
        a, b, w, h, n = stats[j]
        if n < 3:
            continue
        y, x = np.where(labs[b : b + h, a : a + w] == j)
        y += b
        x += a
        # Classify components in sheet coordinates before reshaping the two columns.
        X, Y = x, y
        xy = np.c_[X, Y]
        _ds, Q = tree.query(xy[:: max(1, len(y) // 800)])
        group = np.bincount(ownership[Q]).argmax()
        val = mask[y, x]
        if group == 9:
            # Densely sample the extended stroke along its own tangent.
            k = np.where(y >= 1340)[0]
            vals = [val]
            xx = [x]
            yy = [y]
            for delta in [0.33, 0.66]:
                xx.append(x[k])
                yy.append(y[k] + delta)
                vals.append(
                    (1 - delta) * val[k]
                    + delta * mask[np.minimum(1535, y[k] + 1), x[k]]
                )
            x = np.concatenate(xx)
            y = np.concatenate(yy)
            val = np.concatenate(vals)
        X, Y = transform(x, y, group)
        xy = np.c_[X, Y]
        near, k = cKDTree(marks[group][:, 1:3]).query(xy)
        T = marks[group][k, 0]
        seeds = marks[group][k, 1:3]
        # The nib feeds the wet stroke locally; widening follows the motion of the tool.
        out.append(np.c_[X, Y, T, seeds, val, np.full(len(y), group), near])
    rows2 = np.concatenate(out)
    stamps = np.ascontiguousarray(rows2[np.argsort(rows2[:, 2])], dtype="f")
    assert set(stamps[:, 6].astype(int)) == set(range(10))
    audit = []
    for k, (ch, *_) in enumerate(rows):
        arr = stamps[stamps[:, 6] == k]
        audit.append(
            [
                ch,
                len(arr),
                arr[0, 2],
                arr[-1, 2],
                np.round(np.percentile(arr[:, 7], 95), 2),
            ]
        )
    Path("stats/新字取色.csv").write_text(
        "字,采样数,起笔秒,收笔秒,笔画偏距P95\n"
        + "\n".join(",".join(map(str, r)) for r in audit)
    )
    return stamps


if __name__ == "__main__":
    print(material().shape)
