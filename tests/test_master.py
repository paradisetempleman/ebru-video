"""Release checks for the complete film. A full render is a separate acceptance gate."""

import ast
import inspect
import json
import os
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import numpy as np
from ebru_video import master


class Master(unittest.TestCase):
    def test_only_textures_and_controls_as_data(self):
        files = master.resources()
        self.assertEqual(len(files), 12)
        for f in master.ROOT.rglob("*"):
            if f.is_dir() or "__pycache__" in f.parts:
                continue
            self.assertFalse(f.is_symlink())
            if f in files:
                continue
            self.assertIn(f.suffix, {".cpp", ".py", ".h", ".inc"})
            text = f.read_text()
            if f.suffix == ".py":
                ast.parse(text)
            self.assertNotIn("../V", text)
            self.assertNotIn("/" + "Users/", text)
            self.assertNotIn("/private" + "/tmp/", text)
        self.assertTrue((master.ROOT / "water" / "compose.py").is_file())
        self.assertTrue((master.ROOT / "ink" / "draw.py").is_file())

    def test_tracks_and_lenses(self):
        data = master.ROOT / "keys"
        tip = np.loadtxt(data / "针位.csv", delimiter=",")
        lens = np.loadtxt(data / "运镜.csv", delimiter=",")
        self.assertGreaterEqual(len(tip), 749)
        self.assertEqual(tip.shape[1], 10)
        self.assertTrue(np.isfinite(tip).all() and np.isfinite(lens).all())
        self.assertGreaterEqual(len(lens), 171)
        self.assertTrue((lens[:, 4] > 0).all())

    def test_only_staged_sources_in_fresh_dir(self):
        phases = []

        def observe(root, script, work):
            phases.append(script)
            if script == "build.py":
                self.assertEqual(
                    {p.name for p in work.iterdir()},
                    {"art", "keys", "lib", "stats", "settings.json"},
                )
                self.assertFalse(list(work.glob("**/*.mp4")))
                self.assertEqual(
                    json.loads((work / "settings.json").read_text())["fish_color"],
                    "#BE3021",
                )
                self.assertEqual(len(list(work.rglob("*.png"))), 10)
                self.assertFalse(list(work.glob("**/*.npz")))
            if script == "water/compose.py":
                raise ValueError("stop before encoding")

        with (
            tempfile.TemporaryDirectory() as d,
            patch.object(master, "execute", side_effect=observe),
        ):
            output = Path(d) / "test.mp4"
            with self.assertRaisesRegex(ValueError, "stop before encoding"):
                master.run(output, fish_color="#BE3021")
            self.assertFalse(output.exists())
            self.assertEqual(phases, ["build.py", "ink/draw.py", "water/compose.py"])

    def test_no_overwrite_and_bad_controls(self):
        with (
            tempfile.TemporaryDirectory() as d,
            patch.object(master, "execute") as proc,
        ):
            out = Path(d) / "film.mp4"
            for kwargs in [
                {"splash": -1},
                {"splash": float("nan")},
                {"fish_color": "red;"},
            ]:
                with self.assertRaises(ValueError):
                    master.run(out, **kwargs)
            out.write_bytes(b"keep this")
            with self.assertRaises(FileExistsError):
                master.run(out)
            self.assertEqual(out.read_bytes(), b"keep this")
            proc.assert_not_called()

    def test_master_import_from_clean_directory(self):
        with (
            tempfile.TemporaryDirectory() as d,
            patch.dict(os.environ, {"PYTHONPATH": d}),
        ):
            target = Path(master.isolated_env()["PYTHONPATH"])
            self.assertEqual(
                target / "ebru_video" / "master.py",
                Path(inspect.getfile(master)).resolve(),
            )

    def test_pcm_or_picture_not_bundled(self):
        for folder in (master.ROOT / "art", master.ROOT / "keys"):
            self.assertEqual(
                set(folder.iterdir()),
                {x for x in master.resources() if x.parent == folder},
            )
        self.assertTrue(all(f.stat().st_size < 5_000_000 for f in master.resources()))
