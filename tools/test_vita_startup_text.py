"""What the screens before the menu say, and that a good start waits for nobody."""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
VITA = ROOT / 'port/platform/vita'
LOG = 'ux0:data/renegade/user/logs/runtime.log'

PAGES = r'''
#include "vita_startup_text.h"
using namespace VitaStartup;
const char *const log_path = "%s";
void Show(const char *name, const Page &page) { printf("@%%s\n%%s", name, page.text); }
int main()
{
	const auto good = []() {
		Report report = {};
		unsigned index = 0U;
		Inspect(report, [&](const char *path) {
			const unsigned i = index++;
			const bool there = i != Nested;
			return Entry{path, there ? 0 : int(0x80010002), 0, there && i >= Always, there && i < Always};
		});
		return report;
	};
	const auto check = [&](const char *name, const Report &report, int log_result) {
		Page page;
		const char *failure = report.Failure(log_result);
		if (failure == nullptr || strcmp(failure, name)) { printf("WRONG %%s\n", failure ? failure : "none"); return; }
		Write_Check_Failure(page, report, failure, log_result, log_path);
		Show(name, page);
	};
	const auto lose = [](Entry &entry) { entry.regular = entry.directory = false; entry.result = int(0x80010002); };
	Report r = good();
	if (r.Failure(0) != nullptr) puts("WRONG good");
	r.directory_failure = "ux0:data/renegade/user/config"; r.directory_result = int(0x8001001C);
	check("user-directory", r, 0);
	r = good(); check("runtime-log", r, int(0x8001001C));
	r = good(); lose(r.paths[Retail]); lose(r.paths[Data]); check("retail-root", r, 0);
	r = good(); lose(r.paths[Data]); check("retail-data", r, 0);
	r = good(); lose(r.paths[Always2]); lose(r.paths[Database]); check("mission-file", r, 0);
	r.paths[Nested].directory = true; check("nested-data", r, 0);
	const char *const stages[][2] = { %s };
	for (const auto &stage : stages) {
		Page page;
		Write_Start_Stopped(page, stage[0], stage[1], "ux0:data/renegade/retail/Data", log_path);
		Show(stage[0], page);
	}
	Page page;
	for (int i = 0; i < 400; ++i) page.Add("%%s", "longer than the page");
	if (page.length != strlen(page.text)) puts("WRONG length");
}
'''

# Words of the source, not of a player.
DEVELOPER = re.compile(r'(?i)\b(?:mix|factor(?:y|ies)|index(?:es)?|cache|pre-?(?:cache|warm|compute)|vitagl|framebuffer|runtime|'
                       r'receipt|bootstrap|init\w*|ww\w+|probe|M\d\d|retail (?!/))\b')


def stopped_stages():
    """Every stage and detail that the runtime stops with."""
    runtime = (VITA / 'a31_vita_runtime.cpp').read_text()
    calls = re.findall(r'Show_Startup_Stop\(startup_screen_result,\s*"([\w-]+)",\s*([^;]*?)\);', runtime)
    return [(stage, re.fullmatch(r'"([^"]*)"', detail).group(1) if detail.startswith('"') else 'Data\\\\Always2.dat')
            for stage, detail in calls]


class StartupTextTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        stages = ', '.join('{ "%s", "%s" }' % pair for pair in stopped_stages())
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'pages'
            subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined', '-I', str(VITA),
                            '-x', 'c++', '-', '-o', str(exe)], input=PAGES % (LOG, stages), text=True, check=True)
            output = subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout
        cls.output = output
        cls.pages = dict(part.split('\n', 1) for part in output.split('@')[1:])

    def test_every_failure_says_what_to_do(self):
        self.assertNotIn('WRONG', self.output)
        self.assertGreaterEqual(len(self.pages), 13)
        for name, page in self.pages.items():
            self.assertTrue(page.startswith('The game cannot start.\n\n'), name)
            self.assertRegex(page, r'Check that there is free space|Copy (?:it|them|the)|Move everything|start it again', name)
            self.assertIn('Error: ' + name, page)
            self.assertIn('Log: ' + LOG, page)
            words = '\n'.join(line for line in page.splitlines() if not re.match(r'  |Error:|Log:', line))
            self.assertNotRegex(words, DEVELOPER, name)
            self.assertLessEqual(max(map(len, page.splitlines())), 118, name)

    def test_paths_where_the_player_has_to_act(self):
        for name in ('retail-root', 'retail-data', 'nested-data', 'archive-mount', 'required-read'):
            self.assertIn('  ux0:data/renegade/retail/Data\n', self.pages[name], name)
        self.assertIn('  ux0:data/renegade/user/config\n', self.pages['user-directory'])
        files = self.pages['mission-file']
        self.assertIn('/Always2.dat\n', files)
        self.assertIn('/always.dbs\n', files)
        self.assertNotIn('/always.dat\n', files)
        self.assertIn('Error: mission-file 80010002', files)

    def test_ordinary_screens_are_plain_and_short(self):
        runtime = (VITA / 'a31_vita_runtime.cpp').read_text()
        details = re.findall(r'Draw_Engine_Setup_Screen\(startup_screen_result,\s*"[^"]*",\s*"([^"]*)"\)', runtime)
        self.assertEqual(len(details), runtime.count('Draw_Engine_Setup_Screen(startup_screen_result,'))
        self.assertGreater(len(details), 9)
        for detail in details:
            self.assertNotRegex(detail, DEVELOPER)
            self.assertLessEqual(len(detail), 40)
        for path in (VITA / 'a30_main.cpp', VITA / 'a31_vita_runtime.cpp'):
            for text in re.findall(r'psvDebugScreenPrintf\(((?:[^;"]|"[^"]*")*)\);', path.read_text()):
                self.assertNotRegex(' '.join(re.findall(r'"([^"]*)"', text)), DEVELOPER)

    def test_only_a_failure_waits(self):
        main = (VITA / 'a30_main.cpp').read_text()
        self.assertIn('const bool show_failure = failure && screen_result >= 0;', main)
        self.assertEqual(main.count('Wait_For_Photo('), 2)
        self.assertIn('if (show_failure) VitaStartup::Wait_For_Photo();', main)
        self.assertNotIn('ReadyMs', main + (VITA / 'vita_startup_report.h').read_text())
        runtime = (VITA / 'a31_vita_runtime.cpp').read_text()
        self.assertEqual(runtime.count('Wait_For_Photo('), 1)
        stop = runtime[runtime.index('void Show_Startup_Stop('):]
        self.assertIn('Wait_For_Photo();', stop[:stop.index('\n}\n')])


if __name__ == '__main__':
    unittest.main()
