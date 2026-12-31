"""Read the game's presented FPS from private 116x32 gray8 HUD strips at 5 Hz.

Calibration lives in the capture directory. No shipped font, video frame or
runtime profiling is needed. Indices are zero-based. Each valid sample is a
reading of the display, never a count of frames delivered over USB.
"""
import argparse
import csv
import json
from pathlib import Path

import numpy as np

HZ = 5
WINDOW = 10 * HZ
DIGITS = (22, 34, 52)


def strips(path):
    if not path.stat().st_size or path.stat().st_size % (116 * 32):
        raise ValueError("expected whole 116x32 gray8 frames")
    return np.memmap(path, "u1", mode="r").reshape(-1, 32, 116)


def normalized(pixels):
    rows = pixels.astype("float32").reshape(len(pixels), -1)
    rows -= rows.mean(axis=1, keepdims=True)
    return rows / np.maximum(1.0, np.linalg.norm(rows, axis=1, keepdims=True))


def digits(frames, left):
    return normalized(frames[:, 10:27, left:left + 12])


class Counter:
    def __init__(self, reference, labels):
        # Reference rows have a strip index and an integer count of tenths.
        frames = strips(reference)
        if not labels or any(not (0 <= i < len(frames) and 100 <= rate <= 999)
                             for i, rate in labels):
            raise ValueError("expected labelled two-digit rates")
        ref = frames[[i for i, rate in labels]]
        self.suffix = normalized(ref[:1, 10:27, 70:110])
        aligned, scores = self.align(ref)
        if scores.min() < .90:
            raise ValueError("calibration frame missing FPS suffix")
        samples = np.concatenate([digits(aligned, x) for x in DIGITS])
        ids = np.array([[int(d) for d in str(rate)] for _, rate in labels]).T.flatten()
        if len(set(ids)) != 10:
            raise ValueError("calibration must cover digits 0 through 9")
        self.patterns = normalized(np.stack([np.median(samples[ids == i], axis=0) for i in range(10)]))
        if self.read(ref).tolist() != [rate for i, rate in labels]:
            raise ValueError("calibration labels do not match the counter")

    def align(self, frames):
        # The game moves the counter below EVA text. Handle subpixel rounding
        # here. A larger change in location needs a separate input strip.
        offsets = np.arange(-2, 4)
        scores = np.stack([(normalized(frames[:, 10+i:27+i, 70:110]) @ self.suffix.T).ravel()
                           for i in offsets], axis=1)
        y = offsets[scores.argmax(axis=1)]
        rows = np.clip(np.arange(32)[None, :] + y[:, None], 0, 31)
        return frames[np.arange(len(frames))[:, None], rows], scores.max(axis=1)

    def read(self, frames):
        aligned, suffix = self.align(frames)
        valid = suffix > .90
        result = np.zeros(len(aligned), dtype=np.int32)
        for index, x in enumerate(DIGITS):
            fits = digits(aligned, x) @ self.patterns.T
            values = fits.argmax(axis=1)
            ranked = np.sort(fits, axis=1)
            good = (ranked[:, -1] > .80) & (ranked[:, -1] - ranked[:, -2] > .025)
            if index == 0:
                blank = np.percentile(aligned[:, 11:25, 23:34], 95, axis=(1, 2)) < 70
                values[blank] = 0
                good |= blank
            valid &= good
            result = result * 10 + values
        return np.where(valid, result, -1)

    def scan(self, path, shift=0):
        frames = strips(path)
        if not 0 <= shift <= 16:
            raise ValueError("invalid crop alignment")
        rates = []
        for start in range(0, len(frames), 512):
            block = frames[start:start + 512]
            if shift:
                block = np.pad(block[:, :, :-shift], ((0, 0), (0, 0), (shift, 0)))
            rates.append(self.read(block))
        return np.concatenate(rates)


def summarize(rates, first=0):
    samples = rates[rates >= 0]
    if not len(samples):
        return None
    result = dict(samples=len(samples), visible_seconds=len(samples) / HZ,
                  median_fps=float(np.median(samples)) / 10,
                  seconds_below_20=int(np.count_nonzero(samples < 200)) / HZ)
    if len(rates) >= WINDOW:
        windows = np.lib.stride_tricks.sliding_window_view(rates, WINDOW)
        complete = np.where((windows >= 0).all(axis=1))[0]
        if len(complete):
            medians = np.median(windows[complete], axis=1)
            lowest = medians.argmin()
            result.update(low_10s_fps=float(medians[lowest]) / 10,
                          start_seconds=(first + int(complete[lowest])) / HZ)
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("reference", type=Path, help="private calibration strip")
    parser.add_argument("labels", type=Path, help="JSON pairs of frame index and FPS in tenths")
    parser.add_argument("strip", type=Path, help="one continuous take")
    parser.add_argument("--shift", type=int, default=0, help="right shift the earlier left-corner HUD")
    parser.add_argument("--alternate", type=Path, help="second HUD position from the same capture")
    parser.add_argument("--start", type=float, default=0)
    parser.add_argument("--end", type=float)
    parser.add_argument("--csv", type=Path, help="new file for the accepted samples")
    args = parser.parse_args()
    counter = Counter(args.reference, json.loads(args.labels.read_text()))
    rates = counter.scan(args.strip, args.shift)
    if args.alternate:
        other = counter.scan(args.alternate)
        if len(other) != len(rates) or np.any((rates >= 0) & (other >= 0)):
            parser.error("expected the same timeline with mutually exclusive HUD positions")
        rates = np.maximum(rates, other)
    first = round(args.start * HZ)
    end = len(rates) if args.end is None else round(args.end * HZ)
    if not 0 <= first < end <= len(rates):
        parser.error("invalid range")
    summary = summarize(rates[first:end], first)
    if not summary:
        parser.error("no readable game counter")
    if args.csv:
        with args.csv.open("x", newline="") as out:
            writer = csv.writer(out)
            writer.writerow(["capture_seconds", "game_fps"])
            for i in range(first, end):
                if rates[i] >= 0:
                    writer.writerow([i / HZ, rates[i] / 10])
    print(json.dumps(summary, sort_keys=True))


if __name__ == "__main__":
    main()
