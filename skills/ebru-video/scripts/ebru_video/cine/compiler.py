"""Build the bundled translation units only, without touching the input tree."""

import ctypes as ct
import shutil
import subprocess
import sys
import tempfile
from functools import lru_cache
from pathlib import Path

NATIVE = Path(__file__).resolve().parents[1] / "native"


@lru_cache(maxsize=3)
def load(name):
    if name not in ("undersea", "boat", "koi"):
        raise ValueError("Unknown renderer")
    cc = shutil.which("clang++") or shutil.which("g++")
    if not cc or sys.platform not in ("darwin", "linux"):
        raise ValueError(
            "Cinematic shots require macOS or Linux and clang++ or g++ with C++17"
        )
    with tempfile.TemporaryDirectory(prefix="ebru-cine-") as tmp:
        file = Path(tmp) / (name + ".so")
        flags = ["-dynamiclib"] if sys.platform == "darwin" else ["-shared", "-fPIC"]
        subprocess.run(
            [
                cc,
                "-std=c++17",
                "-O3",
                "-ffast-math",
                "-pthread",
                *flags,
                str(NATIVE / (name + ".cpp")),
                "-o",
                str(file),
            ],
            check=True,
        )
        return ct.CDLL(str(file))
