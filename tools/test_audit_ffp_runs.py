"""Exercise postflight checks with synthetic logs and the reviewed source pack."""
import hashlib
from pathlib import Path
import tempfile
import unittest

if __package__:
    from . import audit_ffp_runs as audit
else:
    import audit_ffp_runs as audit


def record(events):
    return "".join(f"[A3.5-dev532 ffp-program-cache {i:03}] {s}\n"
                   for i, s in enumerate(events)).encode()


START = [
    "pack: version=1 programs=1386 likely=39 loaded=5/34 links=83 linked=83 packed_bytes=84344 failures=0",
    f"prewarm: version=1 enabled=1 tag={audit.TAG} record=absent rejects=0 pack=1",
    "unpack: version=1 complete=1 blocks=30/30 failures=0",
]


class RunTests(unittest.TestCase):
    def test_link_only_and_incomplete(self):
        r = audit.audit_log(record(START + [
            "first-use: version=1 kind=link phase=play stage=f key=000300EF:002A0200:00000000 us=34",
            "first-use total: version=1 level=M04.mix compile=0 storage=0 pack=0 link=1 link_max_us=34"]))
        self.assertEqual(r["closed_levels"], {"M04": 1})
        self.assertEqual(r["closed_link_max_us"], 34)
        self.assertFalse(r["review"])
        self.assertFalse(audit.audit_log(record(START[:-1]))["startup_verified"])

    def test_generator_drops_and_unknown_events_need_review(self):
        r = audit.audit_log(record(START + [
            "batch: version=1 state=begin step=1 programs=200",
            "window: version=1 total_compiles=0 disk_loads=0/0 events_lost=1",
            "extra: version=1 foo=1",
            "record: version=1 rc=00000001"]))
        self.assertEqual(set(r["review"]), {"generator batch active", "events_lost",
                                            "unrecognized cache event", "key record write failed"})

    def test_no_double_count_and_unfinished_play(self):
        r = audit.audit_log(record(START + [
            "first-use: version=1 kind=compile stage=f key=12345678:000000AB:000000CD",
            "first-use total: version=1 level=M05.mix compile=1 storage=0 pack=0 link=0 link_max_us=0",
            "first-use: version=1 kind=storage stage=v key=00000028:00000000:00000000"]))
        self.assertEqual(r["events"], {"compile": 1, "storage": 1})
        self.assertEqual(r["closed_counts"]["compile"], 1)
        self.assertEqual(r["disk_or_compiler_keys"], ["f/12345678-000000CD000000AB.gxp", "v/00000028-0.gxp"])
        self.assertTrue(r["review"])

    def test_missing_diagnostics_or_incompatible_tag(self):
        for row in ("window: version=1 total_compiles=0 disk_loads=0/0 events_lost=1",
                    "record: version=1 rc=FFFFFFFF", "unknown: version=2",
                    "window: version=1 total_compiles=1 disk_loads=0/0"):
            self.assertTrue(audit.audit_log(record(START + [row]))["review"])
        for data in (b"", record(START).replace(audit.TAG.encode(), b"old"),
                     record(START) + record(START).replace(b"dev532", b"dev533")):
            with self.assertRaises(ValueError):
                audit.audit_log(data)


class CaptureTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.items = {p.split("/", 1)[1]: b for p, b in audit.cache_files().items() if p.endswith(".gxp")}
        cls.vertex = next(p for p in cls.items if p.startswith("v/"))
        cls.fragment = next(p for p in cls.items if p.startswith("f/"))

    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.dest = Path(work.name) / "snapshot"
        self.files = {}
        self.pulls = []
        self.corrupt = False

    def fs(self, op, remote, *args):
        if op == "state":
            self.assertEqual(remote, audit.REMOTE)
            return {"state": "directory"}
        self.assertTrue(remote.startswith(audit.REMOTE + "/"))
        rel = remote[len(audit.REMOTE) + 1:]
        if op == "manifest":
            self.assertIn(rel, ("v", "f"))
            return {"entries": [dict(type="file", path=p[2:], size=len(data),
                                     sha256=hashlib.sha256(data).hexdigest())
                                for p, data in self.files.items() if p.startswith(rel + "/")]}
        self.assertEqual(op, "pull")
        self.pulls.append(rel)
        Path(args[0]).write_bytes(self.files[rel] if not self.corrupt else b"x")

    def test_known_program_is_not_downloaded(self):
        self.files = self.items
        r = audit.capture(self.fs, self.dest)
        self.assertEqual(r["identical"], 1386)
        self.assertEqual(r["review"], {})
        self.assertFalse(self.pulls)
        self.assertFalse(list(self.dest.iterdir()))

    def test_quarantine_new_and_changed(self):
        data = self.items[self.vertex]
        new = "f/FFFFFFFF-0000001A0000002B.gxp"
        self.files = {self.vertex: data[:-1] + bytes([data[-1] ^ 1]), new: self.items[self.fragment]}
        r = audit.capture(self.fs, self.dest)
        self.assertEqual(r["review"], {self.vertex: "different", new: "new"})
        self.assertIn("f FFFFFFFF 0000002B 0000001A ", (self.dest / "review-keys.lst").read_text())
        for name, data in self.files.items():
            self.assertEqual((self.dest / audit.FOLDER / name).read_bytes(), data)
        with self.assertRaises(FileExistsError):
            audit.capture(self.fs, self.dest)

    def test_reject_unrelated_path_wrong_stage_and_corrupt_transfer(self):
        for leaf in ("../save", "ABCDEF12-1.gxp", "program-keys.txt", "FFFFFFFF-0.gxp.tmp"):
            self.files = {"v/" + leaf: self.items[self.vertex]}
            with self.assertRaises(ValueError):
                audit.capture(self.fs, self.dest)
            self.assertFalse(self.pulls)
        for i, corrupt in enumerate((True, False)):
            self.corrupt = corrupt
            self.files = {"v/FFFFFFFF-0.gxp": self.items[self.fragment]}
            folder = self.dest / str(i)
            with self.assertRaises(ValueError):
                audit.capture(self.fs, folder)
            self.assertFalse(list(folder.rglob("*.gxp")))


if __name__ == "__main__":
    unittest.main()
