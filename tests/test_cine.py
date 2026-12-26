import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import cv2 as cv
import ebru_video
import numpy as np
from ebru_video.cine import actors
from ebru_video.cine.compiler import load
from ebru_video.film import Film
from ebru_video.optics import View
from ebru_video.scene import read_scene, validate


class Cine(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.root = Path(self.tmp.name)
        self.s = read_scene(Path(ebru_video.__file__).parent / "examples/voyage.json")
        self.s.update(grid=200, events=[], width=320, height=180, seed=0)
        self.dive, self.jumper, self.raft = self.s["shots"]

    def test_constrained_inputs(self):
        for e in [
            dict(self.dive, at=0.25),
            dict(self.dive, density=float("nan")),
            dict(self.raft, strokes=0),
            dict(self.raft, deck="../bad.png"),
            dict(self.jumper, color="red"),
            dict(self.jumper, to=self.jumper["from"]),
            dict(self.raft, arbitrary=True),
            dict(self.raft, duration=11),
        ]:
            with self.subTest(e=e), self.assertRaises(ValueError):
                validate(dict(self.s, shots=[e]), self.root)
        with self.assertRaises(ValueError):
            load("../outside")

    def test_actorless_without_compiler(self):
        with patch("shutil.which", return_value=None):
            s = dict(self.s, shots=[])
            film = Film(s, self.root)
            film.step(0)
            self.assertIsNone(film.cine)

    def test_caudal_trail_and_mirror(self):
        self.assertTrue(
            np.allclose(actors.jump(1, [4, 5], [200, 123], 85)[0], [200, 123])
        )

        def sample(start, end, trail=None):
            canvas = np.full((200, 320, 3), 110, "u1")
            actors.leap(canvas, 0.57, start, end, 84, 58, trail=trail, seed=0)
            return canvas

        a, b = [85, 154], [238, 141]
        first = sample(a, b)
        self.assertGreater(first.std(), 5)
        self.assertTrue(np.array_equal(first, sample(a, b)))
        self.assertFalse(np.array_equal(first, sample(a, b, "#bc3416")))
        self.assertGreater(sample(b, a).std(), 5)

    def test_water_retains_wake(self):
        self.jumper.update(at=0)
        film = Film(dict(self.s, shots=[self.jumper]), self.root)
        w = film.water
        film.cine.excite(film, 0, 1 / 24)
        self.assertGreater(np.abs(w.vz).max(), 0)
        w.step(1 / 24, 1 / 24, film.ink[:, :, 3])
        self.assertTrue(np.any(w.height))

    def test_raft_pose_and_bound_material(self):
        field = np.zeros((40, 40, 3), "f")

        def pose(t):
            rgb = np.full((180, 320, 3), 148, "u1")
            pose = actors.vessel(rgb, (144, 99), 0.03, 125, t, 0.65, field)
            self.assertGreater(rgb.std(), 4)
            self.assertTrue(np.allclose(pose[7:9], actors.tip(t)[:2], atol=0.01))
            return pose

        self.assertEqual(actors.tip(0.4)[2], 1)
        self.assertEqual(actors.tip(1.75)[2], 0)
        a, b = pose(0.4), pose(1.75)
        self.assertFalse(np.allclose(a[:3], b[:3]))
        self.assertTrue(np.array_equal(a, pose(0.4)))
        cv.imwrite(str(self.root / "deck.png"), np.zeros((16, 30, 4), "u1"))
        self.raft.update(deck="deck.png")
        s = dict(self.s, shots=[self.raft])
        film = Film(validate(s, self.root), self.root)
        self.assertEqual(film.cine.refs[0][0].shape, (16, 30, 4))

    def test_seek_and_impact_in_scene(self):
        s = dict(self.s, shots=[self.jumper, self.raft])

        def sequence(extra):
            film = Film(s, self.root)
            view = View(s, film, 320)
            for i in range(93):
                film.step(i)
                if i in extra:
                    view.render(i)
            return view.render(i)

        np.testing.assert_array_equal(sequence([51, 67, 76]), sequence([]))

    def test_crossing_vertical(self):
        from ebru_video.cine.dive import surface_frame

        top = np.full((256, 144, 3), 180, "u1")
        a = surface_frame(top, 0.69, pigment="#d0492e", bubbles=0.4)
        self.assertEqual(a.shape, top.shape)
        self.assertGreater(np.std(a), 7)
        self.assertTrue(np.all(top == 180))
        self.assertIs(surface_frame(top, 1), top)
