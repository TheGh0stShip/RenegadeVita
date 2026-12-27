"""Music starts without the caller reading or scanning the whole file."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class MusicBackgroundLoadTest(unittest.TestCase):
    def test_large_mpeg_stream(self):
        with tempfile.TemporaryDirectory(prefix="renegade-music-") as folder:
            work = Path(folder)
            sdk = Path(os.environ.get("VITASDK", "/usr/local/vitasdk")) / "arm-vita-eabi/include"
            for header in ("mpg123.h", "fmt123.h"):
                shutil.copy2(sdk / header, work / header)
            subprocess.run(["g++", "-std=c++17", "-O1", "-g", "-Wall", "-Wextra", "-Werror",
                "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                "-DRENEGADE_AUDIO_MPG123=1", "-DRENEGADE_MILES_MANUAL_MIX=1", "-D_UNIX=1", "-pthread",
                "-I", str(work), "-I", str(ROOT / "port/audio/miles"),
                "-I", str(ROOT / "port/compatibility/include"), "-I", str(ROOT / "port/audio/vita"),
                str(ROOT / "tools/vita_music_background_load_test.cpp"),
                str(ROOT / "port/audio/vita/renegade_wave_decoder.cpp"),
                str(ROOT / "port/audio/vita/renegade_miles_provider.cpp"),
                "-l:libmpg123.so.0", "-o", str(work / "probe")], check=True)
            # Constant and variable rate, MPEG-1 stereo and MPEG-2 mono.
            for name, rate, channels, options in (
                    ("cbr", 44100, 2, ["-b:a", "192k"]),
                    ("vbr", 44100, 2, ["-q:a", "0"]),
                    ("low", 22050, 1, ["-b:a", "160k"])):
                track = work / f"{name}.mp3"
                subprocess.run(["ffmpeg", "-v", "error", "-f", "lavfi", "-i",
                    f"anoisesrc=duration=16:sample_rate={rate}:seed=7:amplitude=0.4", "-ac", str(channels),
                    "-codec:a", "libmp3lame", *options, str(track)], check=True)
                with self.subTest(track=name):
                    ran = subprocess.run([str(work / "probe"), str(track)],
                                         capture_output=True, text=True, timeout=120)
                    self.assertEqual(ran.returncode, 0, ran.stderr)


if __name__ == "__main__":
    unittest.main()
