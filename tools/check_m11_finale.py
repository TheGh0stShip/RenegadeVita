"""Check one M11 Load Game session and the profile copied after Quit."""
import argparse
from pathlib import Path
import re


MOVIE = r"Data\Movies\R_Finale.bik"


def movie_field(text):
    # The original registry stores bytes, including non-ASCII descriptions.
    if not re.fullmatch(r"(?:[0-9A-Fa-f]{2}){1,191}", text):
        raise ValueError("invalid movie field")
    value = bytes.fromhex(text)
    if b"\0" in value:
        raise ValueError("embedded zero in movie field")
    return value


def entries(text, magic):
    # Both native readers require LF after END followed by immediate EOF.
    if not text.endswith("END\n") or "\r" in text:
        raise ValueError(f"invalid {magic} trailer or line endings")
    lines = text[:-1].split("\n")
    capacity = 64 if magic == "RVMOV1" else 128
    if (not 3 <= len(lines) <= capacity + 3 or lines[0] != magic or lines[-1] != "END"
            or lines[1] != f"COUNT {len(lines) - 3}"):
        raise ValueError(f"invalid {magic} file or count")
    rows = {}
    for line in lines[2:-1]:
        name, value = line.split(" ")
        if magic == "RVMOV1":
            name = movie_field(name)
            value = b"" if value == "-" else movie_field(value)
        elif (not re.fullmatch(r"[A-Za-z0-9_.-]{1,95}", name) or not re.fullmatch(r"-?[0-9]+", value)
              or not -(2**31) <= int(value) < 2**31):
            raise ValueError("invalid mission rank")
        if name.lower() in rows:
            raise ValueError(f"duplicate {magic} entry")
        rows[name.lower()] = value
    return rows


def check(session, ranks, movies, candidate, frames):
    lines = session.splitlines()
    if (not lines or frames < 1 or not candidate
            or not lines[0].startswith("[LIFECYCLE] START status=begin ")
            or f"candidate={candidate}" not in lines[0].split()
            or lines[-1] != f"[LIFECYCLE] END status=clean candidate={candidate} recovered_load_failures=0"
            or sum(line.startswith("[LIFECYCLE] START") for line in lines) != 1
            or sum(line.startswith("[LIFECYCLE] END") for line in lines) != 1):
        raise ValueError("expected one clean session for this candidate")

    def one(pattern):
        hits = [(i, match) for i, line in enumerate(lines) if (match := re.fullmatch(pattern, line))]
        if len(hits) != 1:
            raise ValueError(f"expected one matching event for {pattern}")
        return hits[0]

    identity, _ = one(r"Runtime identity: candidate=" + re.escape(candidate) + r" .*")
    if sum(line.startswith("Runtime identity:") for line in lines) != 1:
        raise ValueError("multiple runtime identities")
    selection, _ = one(r"A4 campaign: original selection source=\S+ archive=M11\.mix save=1 mix_valid=1")
    success, _ = one("A4 campaign: dispatching observed mission success to original CampaignManager")
    rank_at, rank = one(r"A3\.5 mission ranks: write=1 op=set key=M11 value=([1-5]) entries=(\d+) error=0 original_registry=1")
    score, _ = one("A4 campaign: original Continue returned combat_inactive=1 score_active=1")
    # Historical players also logged reason=complete after a skip. Require
    # the distinct EOF record and match the last draw when recorded.
    movie = "(?i:" + re.escape(MOVIE) + ")"
    start, _ = one(r"A4 Bink: playback started movie=" + movie + r" .* audio=1(?: .*)?")
    end, _ = one(r"A4 Bink: playback complete movie=" + movie +
                 f" frames={frames}(?: drawn_frame={frames})?")
    stats_at, stats = one(r"A4 Bink: playback stats reason=complete movie=" + movie + r" (.+)")
    resume, _ = one("A4 MovieGameMode: continuing campaign after movie")
    outcome, _ = one(r"A3\.1 interactive: complete .* frames=[1-9]\d* exit=1 render_error=0 teardown=1 "
                     r".*mission_complete/success/star=1/1/0(?: .*)?")
    if not identity < selection < success < rank_at < score < start < end < stats_at < resume < outcome:
        raise ValueError("out-of-order score or movie events")
    if any(MOVIE.lower() in line.lower() and re.search(r"skip|stopped early|failed", line, re.I)
           for line in lines):
        raise ValueError("finale skipped, stopped or failed")
    if not any(line.startswith("A4 main menu: On_Menu_Activate ") and "onoff=1" in line.split()
               for line in lines[resume+1:outcome]):
        raise ValueError("missing main menu after the finale")
    fields = [item.split("=", 1) for item in stats[1].split() if "=" in item]
    values = dict(fields)
    if len(values) != len(fields):
        raise ValueError("ambiguous playback totals")
    uploaded, dropped = map(int, values.get("video_uploaded/dropped", "").split("/"))
    if (values.get("frames") != str(frames) or uploaded < 1 or dropped < 0 or uploaded + dropped != frames
            or values.get("audio_queued_samples") != "0"):
        raise ValueError("inconsistent video totals or undrained audio")
    saved = entries(ranks, "RVRANK1")
    if len(saved) != int(rank[2]) or saved.get("m11") != rank[1]:
        raise ValueError("saved M11 rank differs from the score")
    if entries(movies, "RVMOV1").get(MOVIE.lower().encode("ascii")) != b"IDS_Finale_Movie":
        raise ValueError("finale unlock missing")
    return f"M11 rank {rank[1]}, {frames} decoded, {uploaded} uploaded, {dropped} dropped, menu and unlock verified"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("session", type=Path)
    parser.add_argument("profile", type=Path, help="directory containing the two post-exit .cfg files")
    parser.add_argument("--candidate", required=True)
    parser.add_argument("--frames", type=int, required=True, help="expected count from the source movie")
    args = parser.parse_args()
    try:
        print(check(args.session.read_text(errors="replace"),
                    (args.profile / "mission-ranks-v1.cfg").read_bytes().decode("ascii"),
                    (args.profile / "movie-unlocks-v1.cfg").read_bytes().decode("ascii"),
                    args.candidate, args.frames))
    except (OSError, ValueError) as error:
        parser.error(str(error))


if __name__ == "__main__":
    main()
