"""After the loading picture play reads no model, animation or effect from storage.

Drives missions in the host engine through ordinary controller input, after the
console's own loading steps (a31_console_preparation.cpp). The engine reports
every archive member that the game thread opens on storage while frames run; the
archives' own directories turn the positions into names.
"""
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from tools.merge_play_loads import Archives

DATA = ROOT / "retail-pc/Data"
SECONDS = 240
# Models, animations and effects are all .w3d files. Not watched here:
#  - pictures (.dds, .tga): the host engine does not open them, but it reports
#    those it first draws in play (pictures_in_play);
#  - sounds and music: they have their own read-ahead and tests.
WATCHED = (".w3d", ".txt", ".tbl")
# Name -> why play may still read it. Keep this short: a model that many
# missions meet belongs to RenegadeAssetStore, one that a mission's scripts
# create to list_script_presets.py, any other to recorded_first_use.txt.
ALLOWED = {}


class Names:
    """Position in an archive -> member name."""
    def __init__(self, folder):
        self.archives, self.folder, self.tables = Archives(folder), Path(folder), {}
        self.files = {path.name.lower(): path.name for path in self.folder.iterdir()}

    def find(self, archive, start, length):
        leaf = re.split(r"[\\/]", archive)[-1].lower()
        if leaf not in self.tables:
            self.tables[leaf] = {(offset, size): name for name, (_, offset, size)
                                 in self.archives.index(self.files[leaf]).items()}
        return self.tables[leaf].get((start, length), f"{leaf}@{start}+{length}")


def reads_in_play(text, names):
    """[(frame, archive, name)] of everything the game thread opened on storage."""
    return [(int(frame), archive, names.find(archive, int(start), int(length))) for frame, archive, start, length in
            re.findall(r"^a31\.play_storage frame=(\d+) archive=(.+?) start=(\d+) length=(\d+)$", text, re.M)]


def offences(reads):
    """What breaks the rule; an unknown position counts, it may be anything."""
    return [(frame, name) for frame, archive, name in reads
            if (name.endswith(WATCHED) or "@" in name) and name not in ALLOWED]


def pictures_in_play(text):
    """[(frame, name)] of the pictures that the loading picture left to play."""
    return [(int(frame), name) for frame, name in re.findall(r"^a31\.play_picture frame=(\d+) name=(\S+)$", text, re.M)]


def fight(text):
    """Positions, hits and health as the log names them, without lines that another message split."""
    return [line for line in re.findall(r"^A4 campaign pilot: (t=.*)$", text, re.M) if not re.search(r"A\d[ .]", line)]


def changed(one, other):
    """A changed value leaves a line on both sides, a split line only on one."""
    first, second = [x for x in one if x not in other], [x for x in other if x not in one]
    return first + second if (first and second) or len(first + second) > 3 else []


class PlayStorageTests(unittest.TestCase):
    def test_rule(self):
        reads = [(3, "Data/always.dat", "e_rock.w3d"), (4, "Data/always.dat", "m00_shot.wav"),
                 (5, "Data/always.dat", "always.dat@16+9"), (6, "Data/M01.mix", "x1c_intro.txt"),
                 (7, "Data/always.dat", "x5d_drop.txt"), (8, "Data/M01.mix", "tower.w3d")]
        self.assertEqual([frame for frame, _ in offences(reads)], [3, 5, 6, 7, 8])

    def test_comparison(self):
        same = ["t=1 health=50", "t=2 health=45", "t=3 health=40"]
        self.assertEqual(changed(same, same[:2]), [])
        self.assertEqual(changed(same, ["t=1 health=50", "t=2 health=44", "t=3 health=40"]),
                         ["t=2 health=45", "t=2 health=44"])
        self.assertEqual(fight("A4 campaign pilot: t=1 heaA2.2 first\nA4 campaign pilot: t=2 health=45\n"), same[1:2])

    def drive(self, mission, mode):
        binary = Path(os.environ.get("RENEGADE_HOST_RUNTIME", ROOT / "build/host-a31-asan/a31_m00_interactive_runtime"))
        if not binary.is_file() or not DATA.is_dir():
            self.skipTest("needs the built host engine and the retail data")
        with tempfile.TemporaryDirectory(prefix="play-storage-") as folder:
            subprocess.run([sys.executable, str(ROOT / "tools/run_campaign_pilot.py"), mission,
                            "--assist", *(["--play-storage", mode] if mode else []), "--seconds", str(SECONDS), "--timeout", "1200",
                            "--binary", str(binary), "--output", folder], check=False, capture_output=True)
            text = next(Path(folder).glob("*/run.log")).read_text(errors="replace")
        # The time limit is the only ending that proves the whole stretch ran.
        self.assertIn("time_limit", text, text[-2000:])
        return text

    def test_missions_read_nothing_in_play(self):
        names = None
        for mission in os.environ.get("RENEGADE_PLAY_STORAGE_MISSIONS", "M13 M05").split():
            with self.subTest(mission=mission):
                text = self.drive(mission, "on")
                names = names or Names(DATA)
                files = re.search(r"^a31\.shared_files .* left_out=(\d+) failed=(\d+) .* listed=(\d+) present=(\d+) "
                                  r"loaded=(\d+) not_loaded=(\d+)$", text, re.M)
                self.assertIsNotNone(files)
                left_out, failed, listed, present, loaded, not_loaded = map(int, files.groups())
                self.assertEqual((left_out, failed), (0, 0))
                # The two emitter definitions now load. The duplicate prototype
                # is the only known rejection. Detect substitutions as well as
                # additional misses, even if the total stays the same.
                self.assertGreater(listed, 1500)
                rejected = re.findall(r"^a31\.shared_rejected map=\S+ file=(\S+)$", text, re.M)
                self.assertEqual(rejected, ["p_pist.w3d"])
                self.assertEqual((present + loaded, not_loaded), (listed - 1, 1))
                self.assertEqual(offences(reads_in_play(text, names)), [])
                self.assertRegex(text, r"(?m)^a31\.pictures map=\S+ all=\d{3,} effects=\d+")
                self.assertEqual(pictures_in_play(text), [])
                # M07 and M10 have no scene text members. Require the exact
                # retail inventory, including a positive report of an empty set.
                archive = f"{mission}.mix"
                members = names.archives.index(names.files[archive.lower()])
                self.assertTrue(members)
                sizes = [size for name, (_, _, size) in members.items()
                         if name.lower().endswith(".txt")]
                observed = re.findall(r"^a31\.level_texts map=(\S+) kept=(\d+) bytes=(\d+)$", text, re.M)
                self.assertEqual(observed, [(archive, str(len(sizes)), str(sum(sizes)))])

    def test_preparation_does_not_change_the_fight(self):
        """The same mission with everything prepared and with nothing: every
        position, hit and health value that the log names is the same."""
        fights = []
        for mode in ("on", None):
            text = self.drive("M01", mode)
            fights.append(fight(text))
        self.assertGreater(min(map(len, fights)), 150)
        self.assertEqual(changed(*fights), [])

    def test_the_report_sees_reads_without_the_shared_files(self):
        text = self.drive("M13", "off")
        self.assertNotIn("a31.shared_files", text)
        self.assertGreater(len(offences(reads_in_play(text, Names(DATA)))), 100)


if __name__ == "__main__":
    unittest.main()
