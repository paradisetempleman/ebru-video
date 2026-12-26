import ctypes as ct

import cv2 as cv
import numpy as np

lib = ct.CDLL("lib/grade.dylib")
lib.grade.argtypes = [ct.c_void_p] * 4 + [ct.c_int] * 3
lib.grade.restype = None


def grade(x, i):
    x = np.ascontiguousarray(x)
    h, w = x.shape[:2]
    grey = cv.cvtColor(x, cv.COLOR_RGB2GRAY)
    low = cv.GaussianBlur(grey, (9, 9), 1.26)
    wide = cv.resize(
        cv.GaussianBlur(
            cv.resize(grey, (w // 6, h // 6), interpolation=cv.INTER_AREA),
            (15, 15),
            2.82,
        ),
        (w, h),
    )
    y = np.empty_like(x)
    lib.grade(x.ctypes.data, y.ctypes.data, low.ctypes.data, wide.ctypes.data, w, h, i)
    return y
