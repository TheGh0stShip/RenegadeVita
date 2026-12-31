"""Synthetic strips and gaps for the offline Vita HUD reader."""
from pathlib import Path
import tempfile
import unittest

try:
    import numpy as np
except ImportError:
    np = None
else:
    if __package__:
        from .analyze_gameplay_fps import Counter, DIGITS, summarize
    else:
        from analyze_gameplay_fps import Counter, DIGITS, summarize


@unittest.skipIf(np is None, "optional offline NumPy reader")
class PresentedFPSTest(unittest.TestCase):
    def test_rolling_median_keeps_discontinuous_windows_out(self):
        readings = np.array([100] * 49 + [-1] + [150] * 25 + [180] * 25)
        report = summarize(readings, 500)
        self.assertEqual(report["samples"], 99)
        self.assertEqual(report["start_seconds"], 110)
        self.assertEqual(report["low_10s_fps"], 16.5)
        self.assertEqual(report["seconds_below_20"], 19.8)
        self.assertNotIn("low_10s_fps", summarize(readings[:99]))
        self.assertIsNone(summarize(np.array([-1] * 80)))

    def test_translation_noise_blanks_and_bad_input(self):
        rng = np.random.default_rng(523)
        icons = rng.integers(75, 230, size=(10, 16, 12), dtype="u1")
        suffix = rng.integers(25, 224, size=(16, 40), dtype="u1")

        def render(rate):
            f = np.full((32, 116), 5, dtype="u1")
            f[10:26, 70:110] = suffix
            for col, number in zip(DIGITS, str(rate).rjust(3)):
                if number != " ":
                    f[10:26, col:col+12] = icons[int(number)]
            return f

        labels = [123, 456, 789, 100]
        with tempfile.TemporaryDirectory() as directory:
            ref = Path(directory) / "test.gray"
            np.stack([render(rate) for rate in labels]).tofile(ref)
            reader = Counter(ref, list(enumerate(labels)))
            images = np.stack([render(rate) for rate in (305, 94, 129, 157)])
            images[0, :, 70:] = 0
            images[2, :, 34:46] = 0
            images = np.roll(images, 2, axis=1)
            images += rng.integers(0, 5, images.shape, dtype="u1")
            self.assertEqual(reader.read(images).tolist(), [-1, 94, -1, 157])
            with self.assertRaises(ValueError):
                Counter(ref, [(0, 123)])
            ref.write_bytes(b"x")
            with self.assertRaises(ValueError):
                reader.scan(ref)


if __name__ == "__main__":
    unittest.main()
