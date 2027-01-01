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

LEVELS = """[Parsed_astats_1 @ a] Channel: 1
[Parsed_astats_1 @ a] Peak level dB: -0.1
[Parsed_astats_1 @ a] RMS level dB: -14.0
[Parsed_astats_1 @ a] Channel: 2
[Parsed_astats_1 @ a] Peak level dB: -1.2
[Parsed_astats_1 @ a] RMS level dB: -15.0
"""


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

    def test_full_mission_goes_to_pc_without_a_player(self):
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder) / "mission.mp4"
            listing = subprocess.CompletedProcess([], 1, stderr=LIST)
            with patch.object(usb.subprocess, "run", return_value=listing), \
                    patch.object(usb, "record", side_effect=OSError("test stop")) as record, \
                    patch.object(usb, "play") as player, redirect_stderr(io.StringIO()):
                for seconds in (301, 1800, 3600):
                    with self.assertRaisesRegex(OSError, "test stop"):
                        usb.main(["--record", str(path), "--seconds", str(seconds)])
                    cmd, target, args = record.call_args.args
                    self.assertEqual((target, args.preview), (path, False))
                    self.assertEqual(cmd[cmd.index("-t") + 1], str(seconds))
                for mode in (["--record", str(path), "--seconds", "3601"],
                             ["--live", "--seconds", "3601"], ["--measure", "--seconds", "301"]):
                    with self.assertRaises(SystemExit):
                        usb.main(mode)
                player.assert_not_called()
                self.assertEqual(record.call_count, 3)

    def test_measured_raw_video_is_independent_of_compression(self):
        listing = subprocess.CompletedProcess([], 1, stderr=LIST)
        for last_hash, peak, count, seconds, problem in [
                ("1111", True, 120, 2, "did not change"),
                ("2222", False, 120, 2, "near-silent"),
                ("2222", True, 119, 2, "counts differ"),
                ("2222", True, 120, 20, "reported input errors"),
                ("2222", True, 120, 2, None)]:
            raw = "#tb 0: 1/90000\n" + "".join(
                f"0, {i*1500}, {i*1500}, 1500, 100, {last_hash if i else '1111'}\n"
                for i in range(120))
            decoded = {"video": {"count": count, "first_s": 0.06, "last_s": 1.983},
                       "audio_blocks": {"first_s": 0, "last_s": 1.984},
                       "different_decoded_frames": 2,
                       "audio_above_noise_floor": peak, "capture_warnings": []}
            args = ["--record", "dummy.mp4", "--ffmpeg", "ffmpeg", "--seconds", str(seconds)]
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
                if seconds == 20:
                    self.assertIn("Requested 20 s", output.getvalue())

    def test_measure_rejects_an_early_end_even_if_both_tracks_match(self):
        listing = subprocess.CompletedProcess([], 1, stderr=LIST)
        for last, passes in ((9.8, True), (9.799, False)):
            track = {"first_s": 0, "last_s": last}
            report = {"video": track, "audio_blocks": track, "capture_warnings": []}
            with patch.object(usb.subprocess, "run", return_value=listing), \
                    patch.object(usb, "measure", return_value=report), redirect_stdout(io.StringIO()):
                if passes:
                    usb.main(["--measure", "--seconds", "10"])
                    self.assertEqual(report["capture_warnings"], [])
                else:
                    with self.assertRaisesRegex(ValueError, "input warnings"):
                        usb.main(["--measure", "--seconds", "10"])
                    self.assertEqual(len(report["capture_warnings"]), 2)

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
""" + LEVELS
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
        self.assertEqual(report["audio_channels"]["right"], {"peak_dbfs": -1.2, "rms_dbfs": -15.0})
        self.assertTrue(report["audio_above_noise_floor"])
        self.assertEqual(report["start_delta_ms"], 20)
        self.assertEqual(report["last_pts_delta_ms"], 18.667)
        self.assertEqual(report["capture_warnings"], [])
        with patch.object(usb.subprocess, "run", return_value=subprocess.CompletedProcess([], 1, stderr=data)):
            with self.assertRaises(ValueError):
                usb.decode(Path("fixture.mp4"), "ffmpeg")

        for channel, peak, rms in (("right", "-1.2", "-15.0"), ("left", "-0.1", "-14.0")):
            muted = data.replace(peak, "-inf").replace(rms, "-inf")
            done = subprocess.CompletedProcess([], 0, stdout=records, stderr=muted)
            output = io.StringIO()
            with patch.object(usb.subprocess, "run", return_value=done), redirect_stdout(output):
                with self.assertRaisesRegex(ValueError, "near-silent"):
                    usb.main(["--check", "fixture.mp4"])
            result = json.loads(output.getvalue())
            self.assertIsNone(result["audio_channels"][channel]["peak_dbfs"])
            self.assertFalse(result["audio_above_noise_floor"])
            self.assertGreater(result["audio_peak_db"], -65)

    def test_check_rejects_missing_packets_even_when_both_channels_have_sound(self):
        data = "Video: h264 (High)\nAudio: aac (LC), 48000 Hz, stereo\n" + LEVELS
        for stream, label in ((0, "video"), (1, "audio")):
            for missing, warning in [
                    (range(12), "first"),
                    (range(38, 50), "last"),
                    (range(14, 26), label)]:
                with self.subTest(track=label, warning=warning):
                    rows = ["#tb 0: 1/1000", "#tb 1: 1/1000"]
                    for i in range(50):
                        for track in (0, 1):
                            if track == stream and i in missing:
                                continue
                            rows.append(f"{track}, {i*20}, {i*20}, 20, 4096, {i:08x}")
                    done = subprocess.CompletedProcess([], 0, stdout="\n".join(rows), stderr=data)
                    output = io.StringIO()
                    with patch.object(usb.subprocess, "run", return_value=done), redirect_stdout(output):
                        with self.assertRaises(ValueError):
                            usb.main(["--check", "fixture.mp4"])
                    report = json.loads(output.getvalue())
                    self.assertTrue(report["audio_above_noise_floor"])
                    self.assertIn(warning, " ".join(report["capture_warnings"]).lower())
                    if warning == label:
                        self.assertEqual(report["start_delta_ms"], 0)
                        self.assertEqual(report["last_pts_delta_ms"], 0)
                        self.assertIn("0.260 s", report["capture_warnings"][0])

    def test_incomplete_or_mixed_stereo_reports_are_rejected(self):
        for data in ("", LEVELS.split("Channel: 2")[0], LEVELS.replace("Channel: 2", "Channel: 1"),
                     LEVELS.replace("RMS level dB: -15.0", "Overall"), LEVELS + LEVELS):
            with self.subTest(data=data), self.assertRaises(ValueError):
                usb.stereo_levels(data)
