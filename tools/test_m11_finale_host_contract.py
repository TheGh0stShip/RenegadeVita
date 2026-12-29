import pathlib
import unittest

from tools import check_m11_finale


ROOT = pathlib.Path(__file__).resolve().parents[1]
PROBE = ROOT / "tools" / "host_a30_definitions" / "m11_finale_probe.h"
MAIN = ROOT / "tools" / "host_a30_definitions" / "a31_interactive_main.cpp"


class M11FinaleHostContract(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.probe = PROBE.read_text(encoding="utf-8")
        cls.main = MAIN.read_text(encoding="utf-8")

    def test_original_mission_owners_remain_authoritative(self):
        for forbidden in (
            "Mission_Complete(",
            "Set_Objective_Status(",
            "Add_Objective(",
            "Send_Custom_Event(",
            "sydney->Set_Position(",
        ):
            self.assertNotIn(forbidden, self.probe)

    def test_authored_objective_and_boss_zones_are_crossed(self):
        for required in (
            "M11_End_First_Objective_Zone_JDG",
            "M11_Start_Third_Objective_Zone_JDG",
            "M11_PowerCore_EntryZone_JDG",
            "M11_End_Third_Objective_Zone_JDG",
            "M11_Okay_ToPlay_MidtroZone_JDG",
            "M11_Level03Key_Script_JDG",
        ):
            self.assertIn(required, self.probe)

    def test_all_escort_rallies_and_elevators_are_exercised(self):
        for required in (
            "M11_Sydney_Rally_Zone_01_JDG",
            "M11_Sydney_Rally_Zone_02_JDG",
            "M11_Sydney_Rally_Zone_03_JDG",
            "M11_Sydney_Rally_Zone_03b_JDG",
            "M11_Silo_ElevatorZone01_JDG",
            "M11_Silo_ElevatorZone01_Top_JDG",
            "M11_Silo_ElevatorZone04_JDG",
            "M11_Silo_ElevatorZone04_Top_JDG",
        ):
            self.assertIn(required, self.probe)

        self.assertIn("endpoint == 100149", self.probe)
        self.assertIn("endpoint == 100162", self.probe)

    def test_real_interaction_boundaries_are_used(self):
        self.assertIn("star->Set_Position(center)", self.probe)
        self.assertIn("moveable->Link_To_Carrier(nullptr, nullptr)", self.probe)
        self.assertIn("powerup->Grant(star)", self.probe)
        self.assertIn("Strike(star, petrova)", self.probe)

    def test_route_is_opt_in_and_checkpointed(self):
        self.assertIn('getenv("A31_HOST_M11_ROUTE")', self.main)
        self.assertIn("m11_finale_probe.Step", self.main)
        self.assertIn("m11_finale_probe.Checkpoint(false)", self.main)
        self.assertIn("m11_finale_probe.Passed", self.main)


class FinaleSessionTests(unittest.TestCase):
    movie = check_m11_finale.MOVIE
    ranks = "RVRANK1\nCOUNT 1\nM11 4\nEND\n"
    movies = f"RVMOV1\nCOUNT 1\n{movie.encode().hex()} {b'IDS_Finale_Movie'.hex()}\nEND\n"
    lines = [
        "[LIFECYCLE] START status=begin mode=append candidate=test",
        "Runtime identity: candidate=test display=test",
        r"A4 Bink: skip requested buttons=1 movie=Data\Movies\R_Intro.bik",
        "A4 main menu: On_Menu_Activate this=1 onoff=1",
        r"A4 campaign: original selection source=save\late.sav archive=M11.mix save=1 mix_valid=1",
        "A4 campaign: dispatching observed mission success to original CampaignManager",
        "A3.5 mission ranks: write=1 op=set key=M11 value=4 entries=1 error=0 original_registry=1",
        "A4 campaign: original Continue returned combat_inactive=1 score_active=1",
        f"A4 Bink: playback started movie={movie} source=800x600 audio=1",
        f"A4 Bink: playback complete movie={movie} frames=3",
        f"A4 Bink: playback stats reason=complete movie={movie} frames=3 video_uploaded/dropped=2/1 audio_queued_samples=0",
        "A4 MovieGameMode: continuing campaign after movie",
        "A4 main menu: On_Menu_Activate this=2 onoff=1",
        "A3.1 interactive: complete ready=1 frames=219 exit=1 render_error=0 teardown=1 mission_complete/success/star=1/1/0",
        "[LIFECYCLE] END status=clean candidate=test recovered_load_failures=0",
    ]

    def check(self, lines):
        return check_m11_finale.check("\n".join(lines), self.ranks, self.movies, "test", 3)

    def test_one_clean_session_and_ordered_end_required(self):
        self.assertIn("2 uploaded, 1 dropped", self.check(self.lines))
        for i in [0, 1, *range(4, len(self.lines))]:
            with self.subTest(line=i), self.assertRaises(ValueError):
                self.check(self.lines[:i] + self.lines[i+1:])
        with self.assertRaises(ValueError):
            self.check(self.lines * 2)
        with self.assertRaises(ValueError):
            self.check(self.lines[:9] + self.lines[10:11] + self.lines[9:10] + self.lines[11:])

    def test_current_eof_includes_the_final_drawn_frame(self):
        current = [line + " drawn_frame=3" if "playback complete movie=" in line else line
                   for line in self.lines]
        self.assertIn("2 uploaded, 1 dropped", self.check(current))
        for actual in ("0", "2", "4", "unknown"):
            with self.subTest(actual=actual), self.assertRaises(ValueError):
                self.check([line.replace("drawn_frame=3", "drawn_frame=" + actual)
                            for line in current])

    def test_a_complete_stats_line_cannot_hide_an_interrupted_film(self):
        for event in ["skip requested", "playback stopped early", "playback failed"]:
            with self.subTest(event=event), self.assertRaises(ValueError):
                self.check(self.lines[:9] + [f"A4 Bink: {event} movie={self.movie.upper()}"] + self.lines[9:])
        for before, after in [("2/1", "2/2"), ("frames=3", "frames=2"),
                              ("queued_samples=0", "queued_samples=1"), ("1/1/0", "1/0/0"),
                              ("onoff=1", "onoff=0"), ("candidate=test", "candidate=other")]:
            with self.subTest(before=before), self.assertRaises(ValueError):
                self.check([line.replace(before, after) for line in self.lines])

    def test_profile_must_match_rank_and_unlock(self):
        for ranks, movies in [(self.ranks.replace("M11 4", "M11 2"), self.movies),
                              (self.ranks, "RVMOV1\nCOUNT 0\nEND\n"),
                              (self.ranks, self.movies.replace("COUNT 1", "COUNT 2")),
                              (self.ranks, self.movies.replace(self.movie.encode().hex(), "xx"))]:
            with self.subTest(ranks=ranks, movies=movies), self.assertRaises(ValueError):
                check_m11_finale.check("\n".join(self.lines), ranks, movies, "test", 3)

    def test_native_record_boundaries_and_other_movie_descriptions(self):
        movies = self.movies.replace("COUNT 1\n", "COUNT 3\n4142 -\n43 FF\n")
        self.assertIn("rank 4", check_m11_finale.check("\n".join(self.lines), self.ranks, movies, "test", 3))
        for record, magic in [(self.ranks, "RVRANK1"), (self.movies, "RVMOV1")]:
            for damaged in (record[:-1], record + "\n", record.replace("\n", "\r\n"),
                            record.replace(" 4\n", "  4\n") if magic == "RVRANK1" else
                            record.replace(self.movie.encode().hex(), "410042")):
                with self.subTest(magic=magic, data=damaged), self.assertRaises(ValueError):
                    check_m11_finale.entries(damaged, magic)


if __name__ == "__main__":
    unittest.main()
