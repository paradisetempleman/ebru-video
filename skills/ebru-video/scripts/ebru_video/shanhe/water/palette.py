import ctypes as ct

import numpy as np

lib = ct.CDLL("lib/设色.dylib")
lib.palette.argtypes = [ct.c_void_p] * 4 + [ct.c_float] * 3 + [ct.c_int] * 3
lib.palette.restype = None


def skyMatrix():
    x, y, z, a = 552, 232, 0.813, 0.858
    c = np.cos(a)
    s = np.sin(a)
    return np.array(
        [
            [z, -640 * s * z / 1780, 640 - x * z + 640 * s * z * y / 1780],
            [0, z * (c - 360 * s / 1780), 360 - y * z * (c - 360 * s / 1780)],
            [0, -s * z / 1780, 1 + y * s * z / 1780],
        ]
    ) * np.array([[1.5], [1.5], [1.0]])
