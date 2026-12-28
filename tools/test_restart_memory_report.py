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
