"""Every square of the map has a cover of its own, also where a shift by 32 gives nothing."""
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STAGING = ROOT / 'staging'

CASE = r'''
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
using std::min;
using std::max;
typedef uint32_t uint32;
struct Vector2 { float X, Y; };
struct Vector3 { float X, Y, Z; };
struct Vector2i { int I, J; };
// A shift by a register as ARM does it: only a count below 32 leaves anything.
static uint32 Shift(uint32 value, int count)
{
	const unsigned low = unsigned(count) & 255U;
	return low < 32 ? value << low : 0;
}
struct MapMgrClass {
	enum { CLOUD_WIDTH = 20, CLOUD_HEIGHT = 20, CLOUD_VECTOR_SIZE = ((CLOUD_WIDTH * CLOUD_HEIGHT) / 32) + 1 };
	static Vector2 MapSize, MapCenterPoint, MapScale;
	static uint32 CloudVector[CLOUD_VECTOR_SIZE];
	static void Clear_Cloud_Cell(const Vector3 &);
	static void Clear_Cloud_Cell(int, int);
	static void Clear_Cloud_Cells(const Vector3 &, int);
	static void Clear_Cloud_Cell_By_Pixel(int, int);
	static bool Is_Cell_Visible(int, int);
};
Vector2 MapMgrClass::MapSize = {200, 200}, MapMgrClass::MapCenterPoint = {0, 0}, MapMgrClass::MapScale = {1, 1};
uint32 MapMgrClass::CloudVector[CLOUD_VECTOR_SIZE];
struct MapCtrlClass {
	std::vector<uint32> bits = std::vector<uint32>(13, 0xFFFFFFFFU);
	uint32 *CloudVector = bits.data();
	Vector2i CloudSize = {20, 20};
	void Set_Cloud_Cell(int, int, bool);
	bool Is_Cell_Shrouded(int, int);
};
%s
#include "map_cover_line.h"
static void Fill(int byte) { memset(MapMgrClass::CloudVector, byte, sizeof(MapMgrClass::CloudVector)); }
static int Seen()
{
	int count = 0;
	for (int cell = 0; cell < 400; ++cell) count += MapMgrClass::Is_Cell_Visible(cell %% 20, cell / 20);
	return count;
}
int main()
{
	int wrong = 0;
	%s
	printf("%%d", wrong);
}
'''

SQUARES = r'''
	Fill(0xFF);
	wrong += Seen() != 0;
	for (int cell = 0; cell < 400; ++cell) {
		const int x = cell % 20, y = cell / 20;
		for (int way = 0; way < 3; ++way) {
			Fill(0xFF);
			if (way == 0) MapMgrClass::Clear_Cloud_Cell(x, y);
			if (way == 1) MapMgrClass::Clear_Cloud_Cell(Vector3{x * 10 + 5.0f, -(y * 10 + 5.0f), 0});
			if (way == 2) MapMgrClass::Clear_Cloud_Cell_By_Pixel(x * 10 + 5, y * 10 + 5);
			wrong += Seen() != 1 || !MapMgrClass::Is_Cell_Visible(x, y);
		}
	}
'''

SCREEN = r'''
	for (int cell = 0; cell < 400; ++cell) {
		MapCtrlClass covered, open;
		for (int other = 0; other < 400; ++other) {
			covered.Set_Cloud_Cell(other % 20, other / 20, other == cell);
			open.Set_Cloud_Cell(other % 20, other / 20, other != cell);
		}
		for (int other = 0; other < 400; ++other) {
			wrong += covered.Is_Cell_Shrouded(other % 20, other / 20) != (other != cell);
			wrong += open.Is_Cell_Shrouded(other % 20, other / 20) != (other == cell);
		}
	}
'''

LINE = r'''
	char line[192];
	Fill(0xFF);
	Renegade_Format_Map_Cover<MapMgrClass>(line, sizeof(line));
	wrong += strncmp(line, "open=0 of 400 rows=00000/00000/", 31) != 0;
	MapMgrClass::Clear_Cloud_Cell(0, 0);
	MapMgrClass::Clear_Cloud_Cell(19, 1);
	Renegade_Format_Map_Cover<MapMgrClass>(line, sizeof(line));
	wrong += strncmp(line, "open=2 of 400 rows=00001/80000/00000/", 37) != 0;
	Fill(0);
	wrong += Renegade_Format_Map_Cover<MapMgrClass>(line, sizeof(line)) != 140 || strlen(line) != 140;
	char tight[40];
	Renegade_Format_Map_Cover<MapMgrClass>(tight, sizeof(tight));	// cut, not written past
	wrong += strlen(tight) != 39;
'''

DIALOG = r'''
	for (int cell = 0; cell < 400; ++cell) {
		Fill(0xFF);
		MapMgrClass::Clear_Cloud_Cell(cell % 20, cell / 20);
		MapCtrlClass screen;	// filled as the map tab does it
		for (int x = 0; x < 20; ++x)
			for (int y = 0; y < 20; ++y) screen.Set_Cloud_Cell(x, y, MapMgrClass::Is_Cell_Visible(x, y));
		for (int other = 0; other < 400; ++other)
			wrong += screen.Is_Cell_Shrouded(other % 20, other / 20) != (other != cell);
	}
'''

EDGE = r'''
	Fill(0xFF);
	MapMgrClass::Clear_Cloud_Cells(Vector3{5, -5, 0}, 35);	// squares -3 to 4 both ways
	for (int cell = 0; cell < 400; ++cell)
		wrong += MapMgrClass::Is_Cell_Visible(cell % 20, cell / 20) != (cell % 20 < 5 && cell / 20 < 5);
	Fill(0xFF);
	MapMgrClass::Clear_Cloud_Cells(Vector3{195, -195, 0}, 35);
	for (int cell = 0; cell < 400; ++cell)
		wrong += MapMgrClass::Is_Cell_Visible(cell % 20, cell / 20) != (cell % 20 > 15 && cell / 20 > 15);
'''


def functions(name, pattern):
    source = (STAGING / name).read_text(encoding='latin1')
    found = [source[m.start():source.index('\n}', m.start()) + 3]
             for m in re.finditer(pattern, source, re.M)]
    return '\n'.join(found)


class MapCover(unittest.TestCase):
    def wrong(self, body):
        code = '\n'.join((
            functions('combat/mapmgr.h', r'^inline \w+\s+MapMgrClass::(Clear_Cloud_Cell|Is_Cell_Visible)'),
            functions('combat/mapmgr.cpp', r'^void\s+MapMgrClass::Clear_Cloud_Cells '),
            functions('wwui/mapctrl.h', r'^inline bool\s+MapCtrlClass::Is_Cell_Shrouded'),
            functions('wwui/mapctrl.cpp', r'^void\s+MapCtrlClass::Set_Cloud_Cell')))
        code, shifts = re.subn(r'1 << (\w+)', r'Shift(1, \1)', code)
        self.assertEqual((shifts, code.count('<<')), (7, 0))
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)
            (path / 'case.cpp').write_text(CASE % (code, body))
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-w', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', f"-I{ROOT / 'port/developer'}", path / 'case.cpp', '-o', path / 'case'], check=True)
            done = subprocess.run([path / 'case'], capture_output=True, text=True, timeout=60)
        self.assertEqual(done.returncode, 0, done.stderr[:600])
        return int(done.stdout)

    def test_each_square_is_covered_and_cleared_alone(self):
        self.assertEqual(self.wrong(SQUARES), 0)

    def test_the_map_screen_shows_each_square_alone(self):
        self.assertEqual(self.wrong(SCREEN), 0)

    def test_what_the_mission_covers_is_covered_on_the_screen(self):
        self.assertEqual(self.wrong(DIALOG), 0)

    def test_the_log_line_shows_every_open_square(self):
        self.assertEqual(self.wrong(LINE), 0)
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        self.assertEqual(runtime.count('Renegade_Format_Map_Cover<MapMgrClass>(cover, sizeof(cover));'), 1)

    def test_a_region_over_the_edge_stays_on_the_map(self):
        self.assertEqual(self.wrong(EDGE), 0)


if __name__ == '__main__':
    unittest.main()
