import shutil
import subprocess as sp
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

from ebru_video.cine.compiler import NATIVE

root = Path(__file__).parent.resolve()


def build():
    cc = shutil.which("clang++") or shutil.which("g++")
    if not cc:
        raise RuntimeError("C++17 compiler required")
    flags = ["-dynamiclib"] if sys.platform == "darwin" else ["-shared", "-fPIC"]
    sources = [
        "ink/skyplate",
        "ink/detail",
        "ink/finish28",
        "ink/color",
        "water/grade",
        "water/ocean41",
        "water/设色",
        "water/全片设色",
        "water/烟水",
        "water/渡光",
        "water/一水",
        "water/近水",
    ]

    def compile(name):
        target = Path("lib") / (Path(name).name + ".dylib")
        sp.run(
            [
                cc,
                "-I" + str(NATIVE),
                "-O3",
                "-ffast-math",
                "-pthread",
                "-std=c++17",
                *flags,
                str(root / (name + ".cpp")),
                "-o",
                str(target),
            ],
            check=True,
        )

    with ThreadPoolExecutor(2) as pool:
        list(pool.map(compile, sources))


if __name__ == "__main__":
    build()
