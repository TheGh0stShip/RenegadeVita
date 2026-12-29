"""Exercise bounded IMA decoding through the real stream owner and mixer."""
from pathlib import Path
import os
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class ImaWindow(unittest.TestCase):
    def probe(self, flags, archive=False):
        with tempfile.TemporaryDirectory(prefix="ima-window-") as temp:
            probe = Path(temp) / "window"
            subprocess.run([
                "g++", "-std=c++17", "-Wall", "-Wextra", "-Werror", "-pthread",
                "-D_UNIX=1", "-DRENEGADE_MILES_MANUAL_MIX=1", *flags,
                "-Iport/audio/miles", "-Iport/audio/vita", "-Iport/compatibility/include",
                "tools/host_ima_window_test.cpp", "port/audio/vita/renegade_wave_decoder.cpp",
                "-o", probe], check=True, cwd=ROOT)
            result = subprocess.run([probe], check=True, capture_output=True, timeout=90,
                                    env={**os.environ, "ASAN_OPTIONS": "detect_leaks=1:halt_on_error=1"})
            self.assertIn(b"IMA equivalence PASS", result.stdout)
            if archive:
                self.compare_local_streams(probe)

    def compare_local_streams(self, probe):
        from tools.renegade_cinematic_dependency_scan import MixArchive
        arc = MixArchive(ROOT / "retail-pc/Data/always.dat")
        payload = bytearray()
        for name, _, _, size in arc.entry_records:
            if size <= 256 * 1024 or not name.lower().endswith(".wav"):
                continue
            data = arc.read_binary(name)
            fmt = data.find(b"fmt ")
            if not data.startswith(b"RIFF") or fmt < 0 or data[fmt+8:fmt+10] != b"\x11\x00":
                continue
            payload += struct.pack("<I", len(data))
            payload += data
        result = subprocess.run([probe, "--archive"], check=True, input=payload,
                                capture_output=True, timeout=120)
        lines = result.stdout.splitlines()
        self.assertEqual(len(lines), 26)
        self.assertTrue(all(row.startswith(b"window ") for row in lines))
        self.assertEqual(sum(int(row.split()[2]) for row in lines), 17083611)

    def test_sanitized(self):
        self.probe(["-O1", "-g", "-no-pie", "-fsanitize=address,undefined",
                    "-fno-omit-frame-pointer", "-fno-sanitize-recover=all"])

    def test_optimized(self):
        self.probe(["-O3", "-fno-math-errno", "-fno-trapping-math"])

    @unittest.skipUnless((ROOT / "retail-pc/Data/always.dat").is_file(), "private archive unavailable")
    def test_archive(self):
        self.probe(["-O3"], archive=True)
