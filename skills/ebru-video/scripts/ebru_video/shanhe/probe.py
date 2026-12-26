"""Exercise the native ink binding, a live bath, and a clean H.264 encode."""

import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent / "ink"))
from draw import close, enc, render, tone

p = enc(Path("shanhe.mp4"), "1920x1080")
for i in range(12):
    p.stdin.write(tone(render(i, 1920), i))
close(p)
