import unittest

from tools.restart_memory_report import summarize, summarize_death_restarts


def load(owner="initial-load", free=1200):
    return [
        f"A4 level preparation: begin owner={owner} archive=M08.mix campaign=1",
        "[LIFECYCLE] MEMORY point=play mission=M08.mix frame=1",
        "[LIFECYCLE] MEMORY point=level-start mission=M08.mix frame=0 "
        "heap limit/claimed/used/left/lowest=900/700/500/400/200 graphics=1 "
        f"ram/vram/slow/all/lowest=100/{free}/200/{free+300}/100 "
        "textures=50 meshes=20 sounds=10 stopped=none measure_us=7",
        f"A4 level preparation: complete owner={owner} archive=M08.mix elapsed_us=123",
    ]


class RestartMemoryTests(unittest.TestCase):
    def setUp(self):
        self.trace = load() + load("campaign-restart", 900) + load("campaign-restart", 950)

    def test_current_pools_and_signed_changes(self):
        result = summarize(self.trace)
        self.assertEqual([s["bytes"]["graphics_free"] for s in result["samples"]],
                         [1500, 1200, 1250])
        self.assertEqual(result["change_bytes"]["vram_free"], -250)
        self.assertEqual(result["samples"][0]["bytes"]["heap_left"], 400)
        self.assertEqual(result["samples"][2]["preparation_us"], 123)

    def test_incomplete_or_duplicate(self):
        for lines in ([], load(), self.trace[:-1], self.trace[4:],
                      load() + ["[LIFECYCLE] START status=begin mode=append"] + self.trace[4:],
                      self.trace[:6] + self.trace[7:], self.trace[:7] + self.trace[6:]):
            with self.subTest(lines=lines), self.assertRaises(ValueError):
                summarize(lines)

    def test_unrelated_or_unmeasured(self):
        for old, new in (("graphics=1", "graphics=0"), ("M08.mix", "M01.mix"),
                         ("campaign-restart", "initial-load"), ("campaign=1", "campaign=0"),
                         ("frame=0", "frame=37"), ("elapsed_us=123", "elapsed_us=")):
            with self.subTest(new=new), self.assertRaises(ValueError):
                summarize(load() + [line.replace(old, new) for line in self.trace[4:]])


class DeathRestartTests(unittest.TestCase):
    def setUp(self):
        def activate(frame):
            return [
                f"[dev input-route 7] gameplay activation: active=1 frame={frame} mode=0 start_sample=0/0",
                f"A3.5 mission progress: original player control available for route activation frame={frame} objectives=3",
            ]

        self.trace = [
            "[LIFECYCLE] START status=begin mode=append candidate=dev log_path=local",
            r"A4 campaign: original selection source=save\check.sav archive=M08.mix save=1 mix_valid=1",
            r"A3.5 direct loader: phase=thread-entry map=save\check.sav",
            r"A3.5 direct loader: phase=load-game-entry file=save\check.sav",
            *load(), *activate(0),
            "A4 death: original popup active dialogs=1 id=196; entering WWUI pump",
            "A4 pause: original death dialog entered; Combat suspended=1; retained WWUI owner",
            "A4 pause: original death dialog left; resumed=1 exit=0",
            "A4 campaign-restart: original reload begin map=M08.mix frame=4321",
            "A3.5 direct loader: phase=thread-entry map=M08.MIX",
            "A3.5 direct loader: phase=load-game-entry file=M08.ldd",
            *load("campaign-restart", 1150),
            "A4 campaign-restart: original reload returned map=M08.MIX; spawn/render unverified",
            *activate(4321),
            "[LIFECYCLE] END status=clean candidate=dev recovered_load_failures=0",
        ]

    def test_signed_unexplained_difference_and_live_displacement(self):
        trace = [line.replace("textures=50", "textures=120") if "1150/" in line else line for line in self.trace]
        trace[10:10] = [
            "A3.5 effects: reason=first-visible-frame frame=0 player=1 position=(1,2,3) health=10 physics=1",
            "A3.5 effects: reason=checkpoint frame=120 player=1 position=(4,6,-8) health=8 physics=1",
            "A3.5 effects: reason=checkpoint frame=240 player=1 position=(9,9,0) health=0 physics=1",
        ]
        result = summarize_death_restarts(iter(trace))
        self.assertEqual(result["candidate"], "dev")
        start, restart = result["samples"]
        self.assertEqual((start["live_samples"], start["max_horizontal_m"]), (2, 5))
        self.assertIsNone(restart["max_horizontal_m"])
        self.assertEqual(restart["control_frame"], 4321)
        self.assertEqual(restart["vram_drop_less_texture_mesh_growth"], -20)

    def test_failure_is_distinct_from_death_and_checks_both_loads(self):
        failed = [line.replace("id=196", "id=197") for line in self.trace]
        result = summarize_death_restarts(failed, mission_failure=True)
        self.assertEqual((result["mode"], result["popup_id"]), ("mission-failure-restart", 197))
        self.assertEqual(summarize_death_restarts(self.trace)["popup_id"], 196)
        with self.assertRaises(ValueError):
            summarize_death_restarts(failed)
        with self.assertRaises(ValueError):
            summarize_death_restarts(self.trace, mission_failure=True)
        for old, new in [(r"file=save\check.sav", r"file=save\other.sav"),
                         (r"map=save\check.sav", "map=M08.MIX"),
                         ("thread-entry map=M08.MIX", r"thread-entry map=save\check.sav"),
                         ("file=M08.ldd", r"file=save\check.sav"),
                         ("file=M08.ldd", "file=M07.ldd"),
                         ("id=197", "id=-1"), ("dialogs=1", "dialogs=0")]:
            with self.subTest(old=old, new=new), self.assertRaises(ValueError):
                summarize_death_restarts([line.replace(old, new) for line in failed], mission_failure=True)

    def test_delayed_control_must_match_activation_and_starts_a_new_origin(self):
        trace = [line.replace("frame=4321 ", "frame=4391 ") for line in self.trace]
        def position(frame, x):
            return (f"A3.5 effects: reason=checkpoint frame={frame} player=1 "
                    f"position=({x},0,0) health=10 physics=1")
        trace[10:10] = [position(30, 900)]
        trace[-1:-1] = [position(4392, 1), position(4400, 3)]
        life = summarize_death_restarts(trace)["samples"][1]
        self.assertEqual((life["load_frame"], life["control_frame"]), (4321, 4391))
        self.assertEqual(life["max_horizontal_m"], 2)
        with self.assertRaises(ValueError):
            summarize_death_restarts([line.replace("frame=4391 ", "frame=4300 ") for line in trace])

    def test_missing_duplicate_or_reordered_transitions(self):
        for i, line in enumerate(self.trace):
            if "point=play" in line:
                continue
            for replacement in ([], [line, line]):
                with self.subTest(line=line, replacement=replacement), self.assertRaises(ValueError):
                    summarize_death_restarts(self.trace[:i] + replacement + self.trace[i+1:])
        with self.assertRaises(ValueError):
            summarize_death_restarts(self.trace[:10] + self.trace[10:12][::-1] + self.trace[12:])

    def test_wrong_identity_failed_resume_or_pilot(self):
        for old, new in [("source=save", "source=other"), ("resumed=1", "resumed=0"),
                         ("mode=0 ", "mode=2 "), ("mode=0 ", "mode=1 "), ("M08", "M12"),
                         ("exit=0", "exit=1"), ("map=M08.MIX", "map=M07.MIX"),
                         ("frame=4321 mode", "frame=4322 mode"), ("[dev input", "[other input"),
                         ("frame=4321 objectives", "frame=0 objectives"), ("status=clean", "status=failed"),
                         ("failures=0", "failures=1"), ("point=play", "A4 campaign pilot: t=1"),
                         ("point=play", "A4 load: pause request queued")]:
            with self.subTest(new=new), self.assertRaises(ValueError):
                summarize_death_restarts([line.replace(old, new) for line in self.trace])

    def test_depth_attached_at_start_and_after_collector_cycles(self):
        initial = ("[LIFECYCLE] DEPTH v1 point=level-start mission=M08.mix frame=0 purge_cycles=42 "
                   "created=3 attached=2 bytes=1024 vram_bytes=512 attached_256=1 vram_bytes_256=512 "
                   "vram_free=1200 textures=50 meshes=20")
        later = initial.replace("level-start", "post-start").replace("frame=0", "frame=120").replace("cycles=42", "cycles=50")
        trace = self.trace[:7] + [initial] + self.trace[7:10] + [later] + self.trace[10:]
        sample = summarize_death_restarts(trace)["samples"][0]
        self.assertEqual(sample["depth"]["vram_bytes_256"], 512)
        self.assertEqual(sample["post_start"]["purge_cycles"], 50)
        play = later.replace("post-start", "play").replace("frame=120", "frame=7200")
        for report in (summarize_death_restarts, summarize):
            lives = report(trace[:12] + [play] + trace[12:])["samples"]
            self.assertEqual(lives[0]["play_depth"][0]["frame"], 7200)
            self.assertNotIn("play_depth", lives[1])
        for old, new in [("cycles=50", "cycles=49"), ("attached=2", "attached=4"),
                         ("vram_bytes_256=512", "vram_bytes_256=513"), ("DEPTH v1", "DEPTH v0")]:
            with self.subTest(new=new), self.assertRaises(ValueError):
                summarize_death_restarts([line.replace(old, new) for line in trace])


class SaveReloadMemoryTests(unittest.TestCase):
    selection = r"A4 campaign: original selection source=save\check.sav archive=M08.mix save=1 mix_valid=1"
    request = r"A4 load: pause request queued; original session cleanup required source=save\check.sav"

    def setUp(self):
        self.initial = [self.selection, *load()]
        self.repeat = [self.request, self.selection, *load(free=1100)]

    def test_eva_loads_are_a_separate_series(self):
        trace = self.initial + self.repeat * 4
        with self.assertRaises(ValueError):
            summarize(trace)
        result = summarize(trace, save_reloads=True)
        self.assertEqual(result["mode"], "eva-save-reload")
        self.assertEqual([s["reload"] for s in result["samples"]], list(range(5)))
        self.assertNotIn("restart", result["samples"][1])
        self.assertEqual(result["change_bytes"]["vram_free"], -100)
        self.assertEqual(result["samples"][0]["bytes"]["heap_claimed"], 700)
        self.assertEqual(result["samples"][0]["bytes"]["heap_used"], 500)

    def test_require_a_matching_request_selection_and_preparation(self):
        for fragment in (self.repeat[:1], self.repeat[:2], self.repeat[1:],
                         [self.request, *load()], [self.request] + self.repeat,
                         self.repeat[:2] + [self.selection] + load(),
                         self.repeat[:2] + load("campaign-restart"),
                         ["[LIFECYCLE] START status=begin"] + self.repeat):
            with self.subTest(fragment=fragment), self.assertRaises(ValueError):
                summarize(self.initial + self.repeat + fragment, save_reloads=True)

    def test_reject_other_slots_changed_missions_and_failed_selections(self):
        for index, before, after in ((0, "check.sav", "other.sav"),
                                     (1, "check.sav", "other.sav"),
                                     (1, "M08.mix", "M07.mix"),
                                     (1, "save=1", "save=0"),
                                     (1, "mix_valid=1", "mix_valid=0")):
            repeat = list(self.repeat)
            repeat[index] = repeat[index].replace(before, after)
            with self.subTest(index=index, after=after), self.assertRaises(ValueError):
                summarize(self.initial + repeat, save_reloads=True)
