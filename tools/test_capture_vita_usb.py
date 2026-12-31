"""Host-only checks for selecting the Vita and measuring received timestamps."""
from contextlib import redirect_stderr, redirect_stdout
import io
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from tools import capture_vita_usb as usb


LIST = '''
[dshow @ a] "Other camera" (video)
[dshow @ b] "vitastream" (video)
[dshow @ c] "Microphone" (audio)
[dshow @ d] "Line (vitastream)" (audio)
'''


class VitaUsbTest(unittest.TestCase):
    def test_pick_pair(self):
        self.assertEqual(usb.inputs(LIST), ("vitastream", "Line (vitastream)"))

    def test_no_fallback_or_ambiguous_selection(self):
        for listing in ("", LIST.replace("Line (vitastream)", "Line"),
                        LIST.replace('"vitastream"', '"Vita cam"'),
                        LIST + LIST, LIST + '"Digital Audio (vitastream)" (audio)',
                        LIST.replace("Line (vitastream)", "Line:audio=(vitastream)")):
            with self.subTest(listing=listing), self.assertRaises(ValueError):
                usb.inputs(listing)

    def test_capture(self):
        args = usb.encoder_args("ffmpeg", usb.inputs(LIST), "896x504", 60, 12)
        self.assertEqual(args[args.index("-i") + 1], "video=vitastream:audio=Line (vitastream)")
        for option, value in [("-t", "12"), ("-pixel_format", "nv12"), ("-c:v", "libx264"),
                              ("-c:a", "aac"), ("-ar", "48000"), ("-ac", "2"),
                              ("-fps_mode", "passthrough"), ("-framerate", "60")]:
            self.assertEqual(args[args.index(option) + 1], value)
        self.assertIn("-n", args)
        self.assertNotIn("-r", args)

    def test_reject_malformed_or_missing_clock(self):
        for raw in ("0, 1, 2, 3, 4, abcd", "#tb 0: 1/0\n0, 1, 2, 3, 4, abcd",
                    "#tb 0: 1/90000\n0, 2, broken"):
            with self.assertRaises(ValueError):
                usb.frames(raw)

    def test_measured_raw_video_is_independent_of_compression(self):
        listing = subprocess.CompletedProcess([], 1, stderr=LIST)
        for last_hash, peak, count, problem in [
                ("1111", True, 2, "did not change"),
                ("2222", False, 2, "near-silent"),
                ("2222", True, 1, "counts differ"),
                ("2222", True, 2, None)]:
            raw = f"#tb 0: 1/90000\n0, 0, 0, 1500, 100, 1111\n0, 1500, 1500, 1500, 100, {last_hash}\n"
            decoded = {"video": {"count": count}, "different_decoded_frames": 2,
                       "audio_above_noise_floor": peak, "capture_warnings": []}
            args = ["--record", "dummy.mp4", "--ffmpeg", "ffmpeg"]
            output = io.StringIO()
            with patch.object(usb.subprocess, "run", return_value=listing), \
                    patch.object(usb, "record", return_value=(raw, "", None)), \
                    patch.object(usb, "decode", return_value=decoded), \
                    patch.object(usb.Path, "exists", return_value=False), redirect_stdout(output):
                if problem:
                    with self.assertRaisesRegex(ValueError, problem):
                        usb.main(args)
                else:
                    usb.main(args)
                self.assertEqual(json.loads(output.getvalue())["different_usb_frames"],
                                 1 if last_hash == "1111" else 2)

    def test_live_stream_keeps_stereo_and_does_not_open_a_socket(self):
        listing = subprocess.CompletedProcess([], 1, stderr=LIST)
        playback = dict(audio=True, video=True, video_output=True, audio_output=True, exit=0)
        with patch.object(usb.subprocess, "run", return_value=listing), \
                patch.object(usb, "play", return_value=("", playback)) as play, \
                redirect_stdout(io.StringIO()):
            usb.main(["--live", "--vlc", "vlc.exe", "--seconds", "10"])
        command, player, seconds = play.call_args.args
        self.assertEqual((player, seconds), ("vlc.exe", 10))
        self.assertIn("aac", command)
        self.assertIn("0:a:0", command)
        self.assertNotIn("-an", command)
        self.assertEqual(command[-3:], ["-f", "mpegts", "pipe:1"])
        self.assertNotIn("://", " ".join(command))
        self.assertEqual(usb.player_args(player)[-1], "-")
        for field in ("video_output", "audio_output", "audio", "video", "exit"):
            with self.assertRaises(ValueError):
                usb.verify_playback({**playback, field: not playback[field]})

    def test_preview_uses_the_same_encode_and_a_buffered_player(self):
        target = usb.live_output(r"C:\test files\clip.mp4")[-1]
        self.assertIn("C:/test files/clip.mp4", target)
        self.assertIn("onfail=ignore", target)
        self.assertIn("drop_pkts_on_overflow=1", target)
        self.assertTrue(target.endswith("pipe:1"))
        self.assertFalse(usb.warnings(target))
        self.assertTrue(usb.warnings("real-time buffer nearly full! frame dropped!"))
        for bad in ("C:/foo|file", "D:/bad\npath", "D:/quote's"):
            with self.assertRaises(ValueError):
                usb.live_output(bad)

    def test_stalled_audio_pin_kills_the_pair_and_retries_only_once(self):
        command = [sys.executable, "-u", "-c",
                   "import sys,time;print('Output #1, framehash',file=sys.stderr);time.sleep(10)"]
        with tempfile.TemporaryFile() as stream, self.assertRaises(usb.InputStalled):
            usb.run_input(command, stream, 3, startup=0.3)
        with patch.object(usb, "play", side_effect=[usb.InputStalled(), usb.InputStalled(), 1]) as once, \
                redirect_stderr(io.StringIO()), self.assertRaises(usb.InputStalled):
            usb.retry_input(once)
        self.assertEqual(once.call_count, 2)

    def test_publish_does_not_replace_an_existing_clip(self):
        with tempfile.TemporaryDirectory() as folder:
            existing = Path(folder) / "original.mp4"
            existing.write_bytes(b"keep")
            args = type("Options", (), dict(seconds=3, ffmpeg="ffmpeg", preview=False))

            def source(command, timeout):
                Path(command[command.index("+faststart") + 1]).write_bytes(b"new")
                return "", ""

            with patch.object(usb, "live_hashes", side_effect=source), self.assertRaises(FileExistsError):
                usb.record([], existing, args)
            self.assertEqual(existing.read_bytes(), b"keep")

    def test_irregular_timing(self):
        result = usb.timings([0, 0.016, 0.033, 0.100])
        self.assertEqual(result["count"], 4)
        self.assertEqual(result["worst_ms"], 67)
        self.assertEqual(result["mean_rate"], 30)
        for samples in ([], [0], [0, 0], [2, 1]):
            with self.assertRaises(ValueError):
                usb.timings(samples)

    def test_check_separates_frame_and_audio_clocks(self):
        data = """Video: h264 (High)
Audio: aac (LC), 48000 Hz, stereo
[Parsed_volumedetect_1 @ a] max_volume: -0.1 dB
"""
        records = """#tb 0: 1/90000
#tb 1: 1/48000
0, 3600, 3600, 1800, 100, ab123456
1, 960, 960, 1024, 4096, a0000001
0, 5400, 5400, 1800, 100, ab123456
1, 1984, 1984, 1024, 4096, a0000002
"""
        done = subprocess.CompletedProcess([], 0, stdout=records, stderr=data)
        with patch.object(usb.subprocess, "run", return_value=done):
            report = usb.decode(Path("fixture.mp4"), "ffmpeg")
        self.assertEqual(report["video"]["count"], 2)
        self.assertEqual(report["different_decoded_frames"], 1)
        self.assertEqual(report["audio_peak_db"], -0.1)
        self.assertEqual(report["start_delta_ms"], 20)
        self.assertEqual(report["last_pts_delta_ms"], 18.667)
        with patch.object(usb.subprocess, "run", return_value=subprocess.CompletedProcess([], 1, stderr=data)):
            with self.assertRaises(ValueError):
                usb.decode(Path("fixture.mp4"), "ffmpeg")
