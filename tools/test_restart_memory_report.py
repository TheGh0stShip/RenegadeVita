import unittest

from tools.restart_memory_report import summarize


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
