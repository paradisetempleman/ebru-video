# /// script
# requires-python = ">=3.10"
# dependencies = ["numpy>=1.26,<3", "scipy>=1.11,<2", "opencv-python-headless>=4.9,<6"]
# ///
"""Run with Python in a prepared environment or via uv run."""

from ebru_video.cli import main

if __name__ == "__main__":
    main()
