"""Lightning and war blitz flashes stay inside their seven-phase tables.

Both flashes last 550 ms and look up their intensity by phase. The staged
Update functions are compiled here with array bounds checking and run through
every millisecond of a flash. A bolt also frees its branch array as an array.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / 'staging/combat/backgroundmgr.cpp'

MOCK = r'''
#include <cassert>
#include <cmath>
#include <cstddef>
#include <vector>
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
enum { CLASSID_PSEUDO3D };
struct Vector2 {};
struct Vector3 {
	float X, Y, Z;
	Vector3(float x = 0, float y = 0, float z = 0) : X(x), Y(y), Z(z) {}
	Vector3 &operator*=(float s) { X *= s; Y *= s; Z *= s; return *this; }
};
inline Vector3 operator*(Vector3 a, float s) { return a *= s; }
struct Matrix3D { void Adjust_Translation(const Vector3 &) {} };
struct SoundEnvironmentClass { float Get_Amplitude() const { return 1; } };
struct WW3D { static unsigned Step; static unsigned Get_Frame_Time() { return Step; } };
unsigned WW3D::Step = 1;
struct AudibleSoundClass {
	void Set_Transform(const Matrix3D &) {} void Add_To_Scene() {} void Set_Volume(float) {}
	void Play() {} void Release_Ref() {}
};
struct WWAudioClass {
	static WWAudioClass *Get_Instance() { static WWAudioClass audio; return &audio; }
	AudibleSoundClass *Create_Sound(const char *, void *, int, int) { return NULL; }
};
struct Part {
	bool Visible = false, Branches = false;
	float Red = -1;
	void Set_Transform(const Matrix3D &) {}
	void Configure(const Vector3 &color) { Red = color.X; }
	void Configure(const Vector2 &, const Vector3 &color, float) { Red = color.X; }
	void Set_Visibility(bool on) { Visible = on; }
	void Set_Visibility(bool on, bool recurse) { Visible = on; if (recurse) Branches = on; }
};
typedef Part SkyGlowClass, LightningBoltClass, SkyObjectClass;
struct LightningClass {
	Part Glow, Bolt, Source;
	Part *LightningGlow = &Glow, *LightningBolt = &Bolt, *LightningSource = &Source;
	Vector2 Direction; float Distance = 0;
	unsigned Time = 0, ThunderDelayTime = 100;
	Vector3 ThunderPosition; const char *ThunderSampleName = ""; bool PlayedThunder = false;
	bool Update(Matrix3D &t, Vector3 &additivecolor, SoundEnvironmentClass *soundenvironment);
};
struct WarBlitzClass {
	Part Glow; Part *WarBlitzGlow = &Glow;
	Vector2 Direction; float Distance = 0;
	unsigned Time = 0, SampleDelayTime = 100;
	Vector3 SamplePosition; bool PlayedSample = false;
	bool Update(Matrix3D &t, Vector3 &additivecolor);
};
'''

RUN = r'''
int main() {
	Matrix3D view; SoundEnvironmentClass sound; Vector3 color;
	const float bolt[] = {1.00f, 0.75f, 0.50f, 0.50f, 1.00f, 0.50f, 0.10f};
	const float blitz[] = {0.50f, 1.00f, 0.80f, 0.60f, 0.40f, 0.20f, 0.10f};
	LightningClass lightning;
	WarBlitzClass warblitz;
	for (unsigned time = 1; time < 550; ++time) {
		// 68.75 ms a phase; the faint last one ends with the flash.
		const unsigned phase = MIN(time * 8 / 550, 6u);
		assert(lightning.Update(view, color, &sound));
		assert(std::fabs(lightning.Source.Red - bolt[phase]) < 1e-6f);
		assert(std::fabs(lightning.Bolt.Red - 0.35f * bolt[phase]) < 1e-6f);
		assert(lightning.Source.Visible && lightning.Bolt.Visible);
		assert(lightning.Bolt.Branches == (phase < 4));
		assert(warblitz.Update(view, color));
		assert(std::fabs(warblitz.Glow.Red - 0.95f * blitz[phase]) < 1e-6f);
	}
	assert(lightning.Update(view, color, &sound) && !lightning.Bolt.Visible && color.X == 0);
	for (int i = 0; i < 99; ++i) assert(lightning.Update(view, color, &sound));
	assert(!lightning.Update(view, color, &sound) && lightning.PlayedThunder);
}
'''

BOLT = r'''
#include <cstddef>
#define REF_PTR_RELEASE(x) { if (x) x->Release_Ref(); x = NULL; }
struct LightningBoltClass {
	struct BranchStruct { LightningBoltClass *LightningBolt; };
	int BranchCount; BranchStruct *Branches;
	LightningBoltClass(int count) : BranchCount(count), Branches(count ? new BranchStruct[count] : NULL) {
		for (int b = 0; b < count; ++b) Branches[b].LightningBolt = b % 2 ? new LightningBoltClass(count / 2) : NULL;
	}
	~LightningBoltClass();
	void Release_Ref() { delete this; }
};
'''


def bodies_of(*starts):
    source = SOURCE.read_text(encoding='latin-1')
    bodies = ''
    for start in starts:
        first = source.index(start)
        bodies += source[first:source.index('\n}', first) + 3]
    return bodies


class LightningPhaseRangeTests(unittest.TestCase):
    def test_every_millisecond_of_a_flash(self):
        self.run_checked(MOCK + bodies_of('bool LightningClass::Update (', 'bool WarBlitzClass::Update (') + RUN)

    def test_branches_are_freed_as_an_array(self):
        self.run_checked(BOLT + bodies_of('LightningBoltClass::~LightningBoltClass()') +
                         '\nint main() { LightningBoltClass bolt(6); }\n')

    def run_checked(self, text):
        with tempfile.TemporaryDirectory() as folder:
            unit = Path(folder) / 'flash.cpp'
            unit.write_text(text)
            subprocess.run(['g++', '-std=c++14', '-w', '-g', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', str(unit), '-o', folder + '/flash'],
                           check=True)
            result = subprocess.run([folder + '/flash'], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr[-2000:])


if __name__ == '__main__':
    unittest.main()
