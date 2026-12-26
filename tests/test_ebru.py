import json
import subprocess
import sys
import tempfile
import unittest
import wave
from pathlib import Path

import cv2 as cv
import numpy as np
from ebru_video import media
from ebru_video.film import Film
from ebru_video.optics import View, camera, project
from ebru_video.scene import read_scene, validate


def model():
    return {
        "name": "demo",
        "width": 256,
        "height": 144,
        "fps": 12,
        "duration": 1,
        "seed": 101,
        "grid": 192,
        "camera": [[0, 0.5, 0.5, 1, 0]],
        "events": [
            {
                "type": "drop",
                "at": 0,
                "duration": 0.4,
                "center": [0.3, 0.5],
                "radius": 0.16,
                "palette": "jade",
            },
            {
                "type": "drag",
                "at": 0.4,
                "duration": 0.43,
                "points": [[0.3, 0.5], [0.5, 0.51], [0.71, 0.43]],
                "width": 0.1,
                "pull": 1.4,
            },
        ],
    }


class Engine(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.s = model()
        cv.setNumThreads(2)

    def test_inputs(self):
        for k, v in [
            ("grid", 0),
            ("height", 145),
            ("seed", -2),
            ("fps", False),
            ("duration", 0.22),
            ("camera", [[0, 0.1, 0.5, 1, 60]]),
            ("water", {"unknown": 1}),
            ("audio", "../xx.wav"),
        ]:
            with self.subTest(k=k), self.assertRaises(ValueError):
                validate(dict(self.s, **{k: v}), self.root)
        for event in [
            dict(self.s["events"][1], points=[[0.5, 0.1]]),
            dict(self.s["events"][0], radius=float("nan")),
            dict(self.s["events"][0], palette=["malformed"]),
            dict(self.s["events"][0], at=0.9),
        ]:
            with self.assertRaises(ValueError):
                validate(dict(self.s, events=[event]), self.root)
        with self.assertRaisesRegex(ValueError, "overlap"):
            validate(
                dict(self.s, events=self.s["events"] * 1 + [self.s["events"][1]]),
                self.root,
            )

    def test_repeatable(self):
        def render(seed):
            s = dict(self.s, seed=seed)
            f = Film(s, self.root)
            v = View(s, f, 256)
            for i in range(11):
                f.step(i)
            return v.render(10)

        a = render(1)
        self.assertTrue(np.array_equal(a, render(1)))
        self.assertGreater(cv.absdiff(a, render(2)).mean(), 0.5)

    def test_causality(self):
        self.s["events"] = [dict(self.s["events"][0], at=0.5)]
        f = Film(self.s, self.root)
        for i in range(6):
            f.step(i)
        self.assertEqual(f.ink.max(), 0)
        f.step(6)
        self.assertGreater(f.ink.max(), 0.4)

    def test_needletip_and_release(self):
        f = Film(self.s, self.root)
        initial = None
        for i in range(10):
            f.step(i)
            if i == 3:
                initial = f.ink.copy()
        self.assertIsNotNone(f.needle)
        tip = f.needle[0] / f.water.wh
        np.testing.assert_allclose(tip, [0.71, 0.43], atol=0.005)
        self.assertGreater(f.ink[:, int(f.water.w * 0.49) :, 3].sum(), 1)
        self.assertGreater(abs(f.ink - initial).sum(), 25)
        before = f.ink.copy()
        f.step(10)
        self.assertIsNone(f.needle)
        self.assertGreater(np.abs(f.ink - before).sum(), 0.5)
        self.assertTrue(np.isfinite(f.ink).all())
        self.assertTrue((f.ink[:, :, :3] <= f.ink[:, :, 3:] + 1e-5).all())

    def test_vertical_wrap(self):
        s = dict(self.s, width=144, height=256, grid=320)
        f = Film(s, self.root)
        self.assertLess(f.water.uv.max(), 256)
        f.step(0)
        self.assertGreater(np.std(np.diff(f.water.normal[-35:, :, 1], axis=0)), 0.002)
        self.assertEqual(View(s, f, 144).render(0).shape, (256, 144, 3))

    def test_projection(self):
        self.s["camera"] = [[0, 0.5, 0.5, 1, 47]]
        H, shore, _ = camera(self.s, 0)
        p = project(H, [0.32, 0.12])
        q = project(H, [0.32, 0.89])
        self.assertLess(shore, p[1])
        self.assertLess(p[1], q[1])
        np.testing.assert_allclose(
            project(np.linalg.inv(H), p), [0.32, 0.12], atol=1e-6
        )

    def test_motif(self):
        fpath = self.root / "印.png"
        cv.imwrite(str(fpath), np.full((48, 80, 4), 255, np.uint8))
        s = dict(
            self.s,
            events=[
                {
                    "type": "motif",
                    "at": 0,
                    "duration": 1,
                    "image": "印.png",
                    "box": [0.12, 0.27, 0.76, 0.49],
                    "points": [[0.13, 0.5], [0.86, 0.5]],
                    "width": 0.12,
                    "pull": 0,
                }
            ],
        )
        validate(s, self.root)
        film = Film(s, self.root)
        for i in range(5):
            film.step(i)
        self.assertEqual(film.ink[:, 125:, 3].sum(), 0)
        self.assertGreater(film.ink[:, :80, 3].sum(), 10)
        cv.imwrite(str(fpath), np.zeros((8, 8, 3), np.uint8))
        with self.assertRaisesRegex(ValueError, "RGBA"):
            Film(s, self.root)

    def test_burst(self):
        self.s["events"][1] = {
            "type": "burst",
            "at": 0.5,
            "duration": 0.4,
            "center": [0.3, 0.5],
            "radius": 0.22,
        }
        quiet = dict(self.s, events=self.s["events"][:1])
        a, b = Film(self.s, self.root), Film(quiet, self.root)
        for i in range(12):
            a.step(i)
            b.step(i)
            if i == 4:
                np.testing.assert_array_equal(a.ink, b.ink)
        self.assertGreater(abs(a.ink - b.ink).sum(), 1)

    def invoke(self, *args, ok=True):
        p = subprocess.run(
            [sys.executable, "-m", "ebru_video", *map(str, args)],
            check=False,
            capture_output=True,
            text=True,
        )
        self.assertEqual(p.returncode == 0, ok, p.stderr)
        return json.loads(p.stdout) if ok else p.stderr

    def test_packaged_templates_and_board(self):
        for preset in ["bloom", "river"]:
            f = self.root / (preset + ".json")
            self.invoke("init", preset, f)
            old = f.read_bytes()
            self.invoke("init", preset, f, ok=False)
            self.assertEqual(old, f.read_bytes())
            data = read_scene(f)
            data["grid"] = 154
            validate(data, self.root)
            film = Film(data, self.root)
            view = View(data, film, 256)
            for i in range(round(data["fps"] * data["duration"])):
                film.step(i)
            self.assertTrue(np.isfinite(film.ink).all())
            self.assertGreater(float(view.render(i).std()), 10)

    def test_mp4_and_optional_audio(self):
        f = self.root / "片.json"
        with wave.open(str(self.root / "水.wav"), "wb") as wav:
            wav.setparams((1, 2, 24000, 0, "NONE", ""))
            wav.writeframes(bytes(12000))
        for audio in [False, True]:
            if audio:
                self.s["audio"] = "水.wav"
            f.write_text(json.dumps(self.s))
            path = self.root / ("mix.mp4" if audio else "dry.mp4")
            q = self.invoke("render", f, path)
            self.assertEqual(q["audio"], ["aac"] if audio else [])
            self.assertEqual(q["frames"], 12)
            self.assertEqual(q["fps"], 12)
            self.assertEqual(q["sha256"], media.sha(path))
            self.assertEqual(self.invoke("verify", path), q)
            self.invoke("render", f, path, ok=False)
            self.assertEqual(q["sha256"], media.sha(path))
        self.invoke("board", f, self.root / "shots.jpg", "--count", 4)
        self.invoke("still", f, self.root / "still.png", "--time", 0.5)
        self.assertEqual(cv.imread(str(self.root / "still.png")).shape, (144, 256, 3))

    def test_external_asset_rejected(self):
        sub = self.root / "child"
        sub.mkdir()
        (self.root / "other.wav").write_bytes(b"unrelated")
        with self.assertRaisesRegex(ValueError, "outside"):
            validate(dict(self.s, audio="../other.wav"), sub)
        with self.assertRaisesRegex(ValueError, "relative"):
            validate(dict(self.s, audio=str((self.root / "other.wav").resolve())), sub)

    def test_invalid_video(self):
        p = self.root / "broken.mp4"
        p.write_bytes(b"bad")
        self.invoke("verify", p, ok=False)


if __name__ == "__main__":
    unittest.main()
