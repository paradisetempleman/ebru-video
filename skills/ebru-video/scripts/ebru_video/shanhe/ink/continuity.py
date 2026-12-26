import ctypes as ct
from pathlib import Path

mod = ct.CDLL(str(Path("lib/color.dylib").resolve()))
mod.tint.argtypes = [ct.c_void_p, ct.c_int, ct.c_int, ct.c_int]
mod.tint.restype = None


def tone(b, i):
    mod.tint(b.ctypes.data, b.shape[1], b.shape[0], i)
    return b
