"""A sentence that fills the viseme parser's copy is read without going past it."""
import shutil
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATCH = ROOT / 'port/patches/combat-a45-viseme-sentence-end.patch'

PROGRAM = r'''
#include "Viseme.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>
int main(int argc, char **argv)
{
	VisemeManager manager;
	int list[400];
	if (argc > 1) {		// one long sentence with each last letter
		for (char last = 'a'; last <= 'z'; ++last) {
			std::string text(126, 'b');
			text += last;
			text += "nd so on";
			assert(manager.Get_Visemes(text.c_str(), list, 400) > 0);
		}
		return 0;
	}
	// What the original finds in ordinary words.
	for (const char *text : {"Affirmative, Captain", "Move out", "a", "one two three four five six seven eight nine",
			"This is the Tiberium Refinery and I am the one who guards the gate"}) {
		const int count = manager.Get_Visemes(text, list, 400);
		for (int i = 0; i < count; ++i) printf("%d ", list[i]);
		printf("\n");
	}
	return 0;
}
'''


class VisemeSentenceEnd(unittest.TestCase):
    def build(self, folder, name, source):
        program = Path(folder) / 'main.cpp'
        program.write_text(PROGRAM)
        binary = Path(folder) / name
        subprocess.run(['g++', '-std=gnu++17', '-O0', '-g', '-w', '-fpermissive', '-fsanitize=address',
                        '-DRENEGADE_HOST_ABI_TEST=1', '-DRENEGADE_VITA_PORT=1', '-D_UNIX=1', '-DNDEBUG=1',
                        '-UNDEBUG', '-include', 'msvc_compat.h',
                        *(f'-I{ROOT / path}' for path in ('port/compatibility/include', 'staging/combat',
                                                          'staging/wwdebug', 'staging/wwlib')),
                        str(program), str(source), '-o', str(binary)], check=True)
        return binary

    def test_long_sentences(self):
        with tempfile.TemporaryDirectory() as folder:
            staged = ROOT / 'staging/combat/viseme.cpp'
            before = Path(folder) / 'viseme.cpp'
            shutil.copy(staged, before)
            subprocess.run(['patch', '-R', '--batch', '--fuzz=0', '-p1', '-i', str(PATCH)], cwd=folder,
                           check=True, stdout=subprocess.DEVNULL)
            old, new = self.build(folder, 'old', before), self.build(folder, 'new', staged)
            # Without the patch the last letter looks past the copy.
            failed = subprocess.run([str(old), 'long'], capture_output=True, text=True)
            self.assertIn('stack-buffer-overflow', failed.stderr)
            subprocess.run([str(new), 'long'], check=True)
            # Ordinary sentences give the same mouth shapes as before.
            words = [subprocess.run([str(binary)], check=True, capture_output=True, text=True).stdout
                     for binary in (old, new)]
            self.assertEqual(words[0], words[1])
            self.assertTrue(all(line.strip() for line in words[1].splitlines()))


if __name__ == '__main__':
    unittest.main()
