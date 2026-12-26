import ctypes as ct

import numpy as np
from look import finale, tracks

lib = ct.CDLL("lib/近水.dylib")
lib.sheet.argtypes = [ct.c_void_p] * 5 + [ct.c_int]
lib.sheet.restype = None


def near(i, b, uv, m):
    v = tracks[i].copy()
    if i >= 715:
        x, y, k, p = finale.view(i)
        v[2:6] = np.float32([x, y, k, np.cos(p)])
    if m.shape == (352, 576, 10):
        m = np.dstack((m, np.zeros((352, 576, 4), "f")))
    assert m.shape == (352, 576, 14) and m.flags.c_contiguous and m.dtype == np.float32
    assert (
        uv.shape == (352, 576, 8) and uv.flags.c_contiguous and uv.dtype == np.float32
    )
    z = b.copy()
    lib.sheet(
        b.ctypes.data, z.ctypes.data, uv.ctypes.data, v.ctypes.data, m.ctypes.data, i
    )
    return z
