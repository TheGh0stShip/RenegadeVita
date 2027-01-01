#!/usr/bin/env python3
"""Receive a VitaStream webcam and stereo live on Windows (also from WSL).

Only the host writes the recording. Never fall back to a PC webcam or microphone.
"""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import statistics
import subprocess
import sys
import tempfile
import threading


# A VitaStream picture normally arrives every 17 or 33 ms and an AAC block
# every 21 ms. Allow initial device skew, codec padding and ordinary jitter.
MAX_TIMESTAMP_GAP_MS = 200


def inputs(listing):
    """Match the named USB endpoints, never DirectShow's first available device."""
    found = {"video": [], "audio": []}
    for match in re.finditer(r'"([^"\r\n]+)"\s+\((video|audio)\)', listing):
        name, kind = match.groups()
        if re.search(r'\bvitastream\b', name, re.I) and not re.search(r'[:=\x00-\x1f]', name):
            found[kind].append(name)
    if any(len(names) != 1 for names in found.values()):
        raise ValueError("Expected exactly one VitaStream video source and one VitaStream audio source")
    return found["video"][0], found["audio"][0]


def directory_name(path, ffmpeg):
    if os.name != "nt" and str(ffmpeg).lower().endswith(".exe"):
        return subprocess.check_output(["wslpath", "-w", str(path.resolve())], text=True).strip()
    return str(path.resolve())


def input_args(ffmpeg, pair, size, rate, seconds):
    return [ffmpeg, "-hide_banner", "-nostdin", "-n", "-nostats",
            "-f", "dshow", "-rtbufsize", "128M", "-thread_queue_size", "96",
            "-pixel_format", "nv12", "-video_size", size, "-framerate", str(rate),
            "-sample_rate", "48000", "-sample_size", "16", "-channels", "2",
            "-audio_buffer_size", "40", "-use_video_device_timestamps", "false",
            "-i", f"video={pair[0]}:audio={pair[1]}", "-t", str(seconds),
            "-map", "0:v:0", "-map", "0:a:0"]


def encoder_args(ffmpeg, pair, size, rate, seconds):
    return input_args(ffmpeg, pair, size, rate, seconds) + [
            "-vf", "scale=in_range=full:out_range=tv",
            "-c:v", "libx264", "-preset", "veryfast", "-tune", "zerolatency",
            "-crf", "16", "-pix_fmt", "yuv420p", "-colorspace", "smpte170m",
            "-fps_mode", "passthrough", "-enc_time_base:v", "1:90000", "-g", str(rate),
            "-c:a", "aac", "-ar", "48000", "-ac", "2", "-b:a", "192k"]


def timings(samples):
    if len(samples) < 2:
        raise ValueError("Missing decoded samples")
    intervals = [b - a for a, b in zip(samples, samples[1:])]
    if min(intervals) <= 0:
        raise ValueError("Non-increasing presentation times")
    ordered = sorted(intervals)
    return {"count": len(samples), "first_s": round(samples[0], 6), "last_s": round(samples[-1], 6),
            "mean_rate": round(len(intervals) / (samples[-1] - samples[0]), 3),
            "median_ms": round(statistics.median(intervals) * 1000, 3),
            "p95_ms": round(ordered[(len(ordered) * 95 - 1) // 100] * 1000, 3),
            "p99_ms": round(ordered[(len(ordered) * 99 - 1) // 100] * 1000, 3),
            "worst_ms": round(ordered[-1] * 1000, 3)}


def frames(text):
    # Machine-readable records stay intact even when decoder threads interleave stderr.
    clocks = {}
    points = {"video": [], "audio": []}
    pictures = set()
    for line in text.splitlines():
        tick = re.fullmatch(r"#tb ([01]): (\d+)/([1-9]\d*)", line)
        if tick:
            clocks[tick[1]] = int(tick[2]) / int(tick[3])
        if not line or line.startswith("#"):
            continue
        fields = [part.strip() for part in line.split(",")]
        if len(fields) < 6 or fields[0] not in clocks:
            raise ValueError("Malformed FFmpeg frame checksum record")
        stream = fields[0]
        pts = int(fields[2]) * clocks[stream]
        if stream == "0":
            points["video"].append(pts)
            pictures.add(fields[5])
        else:
            points["audio"].append(pts)
    return points, pictures


def stereo_levels(log):
    """Read each channel independently. Digital silence has no finite dB value."""
    channels = {}
    current = None
    for line in log.splitlines():
        match = re.search(r"\[Parsed_astats_\d+ @ [^]]+\]\s+(.*)", line)
        if not match:
            continue
        item = match[1].strip()
        if item.startswith("Channel: "):
            channel = item.split()[-1]
            if channel not in ("1", "2") or channel in channels:
                raise ValueError("Unexpected or repeated audio channel")
            current = channels[channel] = {}
        elif item == "Overall":
            current = None
        elif current is not None:
            level = re.fullmatch(r"(Peak|RMS) level dB: (-?[\d.]+|-inf)", item)
            if level:
                key = level[1].lower() + "_dbfs"
                if key in current:
                    raise ValueError("Repeated audio level")
                current[key] = None if level[2] == "-inf" else float(level[2])
    if len(channels) != 2 or any(len(levels) != 2 for levels in channels.values()):
        raise ValueError("Expected peak and RMS levels for both audio channels")
    return {"left": channels["1"], "right": channels["2"]}


def measure(command, timeout, *, recorded=False):
    command = command + [
               "-fps_mode:v", "passthrough", "-enc_time_base:v", "1:90000",
               "-c:v", "rawvideo", "-c:a", "pcm_s16le", "-af",
               "aformat=sample_fmts=s16,astats=measure_perchannel=Peak_level+RMS_level:measure_overall=none",
               "-f", "framehash", "-hash", "adler32", "-"]
    if recorded:
        result = subprocess.run(command, stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                                timeout=timeout, check=False, encoding="utf-8", errors="replace")
        data, log = result.stdout, result.stderr
        if result.returncode:
            raise ValueError("Frame measurement failed\n" + log[-900:])
    else:
        data, log = retry_input(lambda: live_hashes(command, timeout))
    video, audio = ("h264", "aac") if recorded else ("rawvideo", "pcm_s16le")
    if not re.search(rf"Video: {video}\b", log) or not re.search(rf"Audio: {audio}\b.*48000 Hz, stereo", log):
        raise ValueError(f"Expected {video} with 48 kHz stereo {audio}")
    points, pictures = frames(data)
    channels = stereo_levels(log)
    peaks = [side["peak_dbfs"] for side in channels.values()]
    v = timings(points["video"])
    a = timings(points["audio"])
    start = round((v["first_s"] - a["first_s"]) * 1000, 3)
    end = round((v["last_s"] - a["last_s"]) * 1000, 3)
    problems = warnings(log)
    for edge, delta in (("First", start), ("Last", end)):
        if abs(delta) > MAX_TIMESTAMP_GAP_MS:
            problems.append(f"{edge} video and audio timestamps differ by {abs(delta):.3f} ms")
    # Matching endpoints can hide an interruption in the middle. Look at
    # timestamps, so a still screen or an intentional pause in sound is OK.
    for track, stats in (("audio", a), ("video", v)):
        if stats["worst_ms"] > MAX_TIMESTAMP_GAP_MS:
            times = points[track]
            index = max(range(1, len(times)), key=lambda i: times[i] - times[i - 1])
            problems.append(f"{track} timestamp gap of {stats['worst_ms']:.3f} ms "
                            f"after {times[index - 1]:.3f} s")
    return {"video": v, "audio_blocks": a, "different_decoded_frames": len(pictures),
            "audio_channels": channels,
            "audio_above_noise_floor": all(peak is not None and peak > -65 for peak in peaks),
            "capture_warnings": problems,
            "audio_peak_db": max((peak for peak in peaks if peak is not None), default=None),
            "start_delta_ms": start, "last_pts_delta_ms": end}


def warnings(log):
    return [line for line in log.splitlines()
            if re.search(r"\bdrop(?:ped|ping|s)?\b|overrun|discontinui|non.monoton|corrupt", line, re.I)]


def check_duration(report, seconds):
    # Both pins can stop early together and still agree to the millisecond.
    for label, key in (("video", "video"), ("audio", "audio_blocks")):
        track = report[key]
        span = track["last_s"] - track["first_s"]
        if round((seconds - span) * 1000, 3) > MAX_TIMESTAMP_GAP_MS:
            report["capture_warnings"].append(
                f"Requested {seconds} s but {label} timestamps span only {span:.3f} s")


def decode(path, ffmpeg):
    command = [ffmpeg, "-hide_banner", "-nostdin", "-nostats", "-xerror",
               "-i", directory_name(path, ffmpeg), "-map", "0:v:0", "-map", "0:a:0"]
    return measure(command, 900, recorded=True)


def player_args(vlc):
    # VLC owns the Windows event loop and the audio device. No network endpoint.
    return [vlc, "--ignore-config", "--no-one-instance", "--no-media-library",
            "--no-video-title-show", "--no-qt-privacy-ask", "--no-metadata-network-access",
            "--play-and-exit", "-I", "dummy", "--file-caching=180", "--demux=ts", "-vv", "-"]


def live_output(path=None):
    if path is None:
        return ["-muxdelay", "0", "-f", "mpegts", "pipe:1"]
    # The MP4 is the primary output. The player can lag or close independently.
    # FFmpeg's tee muxer treats these characters as syntax inside a destination.
    path = path.replace("\\", "/")
    if any(c in path for c in "|'\r\n"):
        raise ValueError("Choose a simple local folder for live recording")
    return ["-flags:v", "+global_header", "-f", "tee",
            "[f=mp4:movflags=+faststart]" + path + "|[f=mpegts:bsfs/v=h264_mp4toannexb:"
            "onfail=ignore:use_fifo=1:fifo_options=drop_pkts_on_overflow=1]pipe:1"]


def stop(process):
    if process.poll() is None:
        process.kill()
        process.wait(timeout=5)


class InputStalled(ValueError):
    """DirectShow opened but FFmpeg could not start the combined A/V output."""


def run_input(command, output, timeout, startup=6):
    # A USB camera alone can keep producing checksums while the audio pin
    # delivers nothing. Wait for the combined output, not the video-only one.
    log = []
    started = threading.Event()
    process = subprocess.Popen(command, stdout=output, stderr=subprocess.PIPE)

    def drain():
        with process.stderr:
            for line in process.stderr:
                log.append(line)
                if b"Output #0, " in line:
                    started.set()
        started.set()  # An early device error should surface immediately.

    reader = threading.Thread(target=drain, daemon=True)
    reader.start()
    try:
        if not started.wait(startup):
            raise InputStalled("USB audio and video did not start together")
        process.wait(timeout=timeout)
    finally:
        stop(process)
        reader.join(timeout=3)
    text = b"".join(log).decode("utf-8", errors="replace")
    if process.returncode:
        raise ValueError("USB stream failed\n" + text[-1300:])
    return text


def retry_input(operation):
    try:
        return operation()
    except InputStalled:
        print("USB audio and video did not start together. Reopening once.", file=sys.stderr)
        return operation()


def live_hashes(command, timeout):
    with tempfile.TemporaryFile() as raw:
        log = run_input(command, raw, timeout)
        raw.seek(0)
        return raw.read().decode("ascii"), log


def play(command, vlc, seconds):
    # Keep both diagnostic pipes drained even when the user closes the player.
    with tempfile.TemporaryFile() as player_log:
        player = subprocess.Popen(player_args(vlc), stdin=subprocess.PIPE,
                                  stdout=subprocess.DEVNULL, stderr=player_log)
        try:
            with player.stdin:
                log = run_input(command, player.stdin, seconds + 10)
            player.wait(timeout=7)
        finally:
            stop(player)
        player_log.seek(0)
        events = player_log.read().decode("utf-8", errors="replace")
        playback = {kind: f"using {kind} decoder module" in events for kind in ("video", "audio")}
        playback["audio_output"] = bool(re.search(r'using audio output module "(?!adummy")', events))
        playback["video_output"] = bool(re.search(r'using vout display module "(?!vdummy")', events))
        playback["exit"] = player.returncode
        return log, playback


def verify_playback(playback):
    if playback["exit"] or not all(playback[key] for key in ("video", "audio", "video_output", "audio_output")):
        raise ValueError("VLC did not confirm both video and audio output. Check the Windows playback device.")


def hash_args(seconds, destination):
    # A frozen input can acquire many checksums after lossy compression.
    return ["-map", "0:v:0", "-t", str(seconds), "-an", "-fps_mode", "passthrough",
            "-enc_time_base:v", "1:90000", "-c:v", "rawvideo",
            "-f", "framehash", "-hash", "adler32", destination]


def record(command, path, args):
    # Keep checksum text out of the player's binary stream. tee bypasses
    # FFmpeg's usual -n safeguard, so publish from a unique sibling directory.
    with tempfile.TemporaryDirectory(dir=path.parent) as stage:
        movie = Path(stage) / "stream.mp4"
        destination = directory_name(movie, args.ffmpeg)
        if args.preview:
            raw = Path(stage) / "frames.txt"
            mux = command + live_output(destination) + hash_args(args.seconds, directory_name(raw, args.ffmpeg))
            log, playback = play(mux, args.vlc, args.seconds)
            hashes = raw.read_text(encoding="ascii")
        else:
            mux = command + ["-movflags", "+faststart", destination] + hash_args(args.seconds, "-")
            hashes, log = live_hashes(mux, args.seconds + 10)
            playback = None
        if not movie.is_file() or not movie.stat().st_size:
            raise ValueError("Missing live recording")
        try:
            os.link(movie, path)
        except FileExistsError:
            raise
        except OSError:
            with movie.open("rb") as source, path.open("xb") as target:
                shutil.copyfileobj(source, target)
        return hashes, log, playback


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ffmpeg", default="ffmpeg.exe" if os.name == "nt" else "ffmpeg")
    parser.add_argument("--vlc", default=r"C:\Program Files\VideoLAN\VLC\vlc.exe" if os.name == "nt" else "vlc")
    parser.add_argument("--size", choices=["896x504", "960x544", "864x488", "480x272"], default="864x488")
    parser.add_argument("--rate", type=int, choices=(30, 60), default=60)
    parser.add_argument("--seconds", type=int, default=20,
                        help="2–3600 for live playback or recording, 2–300 for measurement")
    parser.add_argument("--preview", action="store_true",
                        help="Also play live video and audio in VLC while recording")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--probe", action="store_true")
    group.add_argument("--live", action="store_true", help="Play live video and stereo in VLC without a recording")
    group.add_argument("--measure", action="store_true",
                       help="Measure live video and audio with no media output file")
    group.add_argument("--record", type=Path, metavar="OUTPUT.mp4")
    group.add_argument("--check", type=Path, metavar="INPUT.mp4")
    args = parser.parse_args(argv)
    if args.preview and not args.record:
        parser.error("--preview requires --record")
    if args.check:
        report = decode(args.check, args.ffmpeg)
        print(json.dumps(report, indent=2))
        if report["capture_warnings"] or not report["audio_above_noise_floor"]:
            raise ValueError("Check the reported input errors or near-silent audio channels")
        return
    # Long captures stay on the PC. Bound the size of the two checksum logs.
    maximum = 3600 if args.record or args.live else 300
    if not 2 <= args.seconds <= maximum:
        parser.error(f"Choose 2 to {maximum} seconds")
    listing = subprocess.run([args.ffmpeg, "-hide_banner", "-list_devices", "true", "-f",
                              "dshow", "-i", "dummy"], stdout=subprocess.DEVNULL, stderr=subprocess.PIPE,
                             encoding="utf-8", errors="replace", timeout=12, check=False)
    pair = inputs(listing.stderr)
    if args.probe:
        print(json.dumps({"video": pair[0], "audio": pair[1]}))
        return
    if args.measure:
        command = input_args(args.ffmpeg, pair, args.size, args.rate, args.seconds)
        report = measure(command, args.seconds + 10)
        check_duration(report, args.seconds)
        print(json.dumps(report, indent=2))
        if report["capture_warnings"]:
            raise ValueError("Check the reported USB input warnings")
        return
    command = encoder_args(args.ffmpeg, pair, args.size, args.rate, args.seconds)
    if args.live:
        log, playback = retry_input(lambda: play(command + live_output(), args.vlc, args.seconds))
        print(json.dumps({"playback": playback, "capture_warnings": warnings(log)}, indent=2))
        verify_playback(playback)
        if warnings(log):
            raise ValueError("Check the reported USB input warnings")
        return
    path = args.record
    if path.suffix.lower() != ".mp4" or path.exists() or not path.parent.is_dir():
        parser.error("Choose an unused .mp4 path in an existing folder")
    hashes, log, playback = retry_input(lambda: record(command, path, args))
    report = decode(path, args.ffmpeg)
    if args.preview:
        report["playback"] = playback
    raw, pictures = frames(hashes)
    report["usb_video"] = timings(raw["video"])
    report["different_usb_frames"] = len(pictures)
    report["capture_warnings"].extend(warnings(log))
    check_duration(report, args.seconds)
    print(json.dumps(report, indent=2))
    if args.preview:
        verify_playback(playback)
    if report["usb_video"]["count"] != report["video"]["count"]:
        raise ValueError("USB and decoded picture counts differ")
    if len(pictures) < 2:
        raise ValueError("The USB picture did not change during the recording")
    if report["capture_warnings"] or not report["audio_above_noise_floor"]:
        raise ValueError("Check the reported input errors or near-silent audio")


if __name__ == "__main__":
    try:
        main()
    except (ValueError, OSError, subprocess.SubprocessError) as error:
        sys.exit(str(error))
