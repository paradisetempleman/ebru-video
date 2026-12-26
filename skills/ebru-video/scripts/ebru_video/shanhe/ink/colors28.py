"""Colour keys for the in-engine animation. Interpolate small local corrections
in the film's Rec.709 display space. The original source plates stay unaltered."""

from functools import lru_cache

import numpy as np
from scipy.interpolate import RBFInterpolator


def rgb(code):
    return np.array(list(bytes.fromhex(code)), dtype="f")


def lut(rows):
    raw = [k.split() for k in rows.splitlines() if k.strip()]
    src = np.stack([rgb(a) for a, _ in raw])
    target = np.stack([rgb(b) for _, b in raw])
    t = np.linspace(0, 255, 33, dtype="f")
    grid = np.stack(np.meshgrid(t, t, t, indexing="ij"), axis=-1).reshape(-1, 3)
    correction = RBFInterpolator(
        src,
        target - src,
        kernel="multiquadric",
        epsilon=0.019,
        smoothing=0.006,
        degree=0,
    )(grid)
    return np.ascontiguousarray((grid + correction).astype("f").reshape(33, 33, 33, 3))


water = """
000000 040f17
032b41 0b2332
084056 0d3546
105269 104455
116280 135568
1d7a97 1b707b
276a7c 265f6b
2c99b3 298c91
41bdcf 55b5ae
3d8590 477b79
5ca3a7 70a29a
7fc5c2 9bbfb2
b1ddd6 cddbcc
e1f4ed f4f2df
ffffff fff9eb
103571 0e2f4a
174b93 123f60
185fa7 115377
2d76c7 286387
3e83bd 2f7085
689dbb 729995
94bccc a8bcb0
bba670 c29e58
dbc99f e2c583
ede6b0 f5deaa
f9f3c8 fbe9c8
704d37 664530
646464 645d52
c0c0c0 cbc5b8
"""
mineral = """
000000 080e11
0e191e 111b20
17282d 172427
253b40 26373a
344e51 354748
4d6867 455958
527776 466864
547276 496565
466e6c 386460
6c877d 667e69
919c8d 969878
4e887d 36867c
68a69a 57a091
6b9f94 68a18f
2e7781 1b6e6b
298a83 168178
113c7f 0c3349
23477c 133e52
254d97 103e64
2d5b9a 174e6e
416fb0 265e81
54839c 407d86
5b8ba7 4a8292
7898b5 769e9b
87aeb3 96b3a7
789fa3 8fa89c
8ab1b1 b6c6b5
9ecac8 dcdccc
93c0c0 ccd4c6
a9d6d2 e4e3d4
b3d4d0 e7e2d1
c0ded9 eee8d9
c5e3de f1ebdd
d0e9e1 f4eedf
c0eae2 efeee1
d4ede6 f7f1e4
e2f6ee f9f6eb
ffffff fffdf5
f5f0d9 f7e9ca
d5c590 d6b56f
c6b47d c39a53
b9b991 c5aa75
ebc152 efb950
fbe39e f4d797
a8833c 976627
9b7743 8c6031
725436 684325
60483a 543b2c
b6b7b2 c3b8a4
828483 8c8377
aab9a6 b5b39a
bbb3a5 c5b39e
ebe0d4 efdcc4
5b110d 4e0d18
6e0b06 631018
981a0d 891c20
b93519 aa271e
b04231 a32f22
cd4026 c43324
cb9889 d29a83
bdb6a9 caba9f
e2491a d33e1c
f2782f e97228
f09d65 eda05e
ffcf72 ffc66b
fffaae ffe3a1
ce6447 c15536
d9946e d68a61
e9c7b0 eebfa1
8b605b 815045
54474d 443b38
"""


@lru_cache(None)
def tables():
    return np.stack([lut(water), lut(mineral)])
