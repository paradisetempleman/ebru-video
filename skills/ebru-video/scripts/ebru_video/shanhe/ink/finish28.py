import ctypes as ct
from pathlib import Path

import numpy as np
from colors28 import tables

lib = ct.CDLL(str(Path("lib/finish28.dylib").resolve()))
lib.finish.argtypes = (
    [ct.c_void_p, ct.c_int, ct.c_int] + [ct.c_float] * 4 + [ct.c_void_p, ct.c_int]
)
lib.finish.restype = None


def grade(rgb, t, x, y, z, mode=1):
    h, w = rgb.shape[:2]
    buf = tables()
    assert rgb.flags.c_contiguous and rgb.dtype == np.uint8
    lib.finish(rgb.ctypes.data, w, h, t, x, y, z, buf.ctypes.data, mode)
    return rgb
