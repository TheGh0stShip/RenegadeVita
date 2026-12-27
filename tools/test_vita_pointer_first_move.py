"""The mouse pointer of the dialogs stays hidden until the stick or a finger has moved it."""
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'staging/wwui/mousemgr.cpp'

PROGRAM = r'''
#include <cstddef>
#include <cstdio>
struct Vector3 { float X, Y, Z; Vector3(float x, float y, float z) : X(x), Y(y), Z(z) {} };
bool operator != (const Vector3 &a, const Vector3 &b) { return a.X != b.X || a.Y != b.Y || a.Z != b.Z; }
struct DialogMgrClass { static Vector3 Pos; static const Vector3 &Get_Mouse_Pos() { return Pos; } };
Vector3 DialogMgrClass::Pos(0, 0, 0);
struct ScreenCursorClass { int drawn = 0; void Render() { ++drawn; } };
struct MouseMgrClass { static ScreenCursorClass *MouseCursor; static void Render(void); };
ScreenCursorClass *MouseMgrClass::MouseCursor = NULL;
%s
int main()
{
	ScreenCursorClass cursor;
	const float places[][2] = {{0, 0}, {400, 300}, {0, 300}, {400, 0}, {0, 0}};
	MouseMgrClass::Render();			// no dialog is open
	MouseMgrClass::MouseCursor = &cursor;
	for (const auto &place : places) {
		DialogMgrClass::Pos = Vector3(place[0], place[1], 0);
		cursor.drawn = 0;
		MouseMgrClass::Render();
		printf("%%d", cursor.drawn);
	}
}
'''


class PointerFirstMoveTests(unittest.TestCase):
    def drawn(self, render):
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'pointer'
            subprocess.run(['g++', '-std=c++17', '-fsanitize=address,undefined', '-x', 'c++', '-', '-o', str(exe)],
                           input=PROGRAM % render, text=True, check=True)
            return subprocess.run([str(exe)], capture_output=True, text=True, check=True).stdout

    def test_pointer_waits_for_the_first_move(self):
        source = SOURCE.read_text(encoding='latin-1')
        render = re.search(r'^void\s+MouseMgrClass::Render \(void\)\s*\{.*?^\}', source, re.S | re.M).group(0)
        self.assertEqual(self.drawn(render), '01110')
        # The original draws it in the corner at once.
        original = re.sub(r' && DialogMgrClass::Get_Mouse_Pos \(\) != Vector3 \(0, 0, 0\)', '', render)
        self.assertNotEqual(original, render)
        self.assertEqual(self.drawn(original), '11111')


if __name__ == '__main__':
    unittest.main()
