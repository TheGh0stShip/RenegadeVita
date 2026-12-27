"""An aiming ray that starts inside an object must still give a finite aiming point."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CAMERA = ROOT / "staging/combat/ccamera.cpp"

PROGRAM = r'''
#include "wwmath.h"
#include "vector3.h"
#include "lineseg.h"
#include <math.h>
#include <stdio.h>
@HELPER@
struct Vehicle { void Get_Position(Vector3 *) {} };
struct Star {
	Vector3 position;
	Vehicle *Get_Profile_Vehicle() { return 0; }
	void Get_Position(Vector3 *set) { *set = position; }
};
struct Result { float Fraction; };
struct Test { Result *Result; };

static Vector3 Aim(const Vector3 &player, const Vector3 &cast_start, const Vector3 &end, float fraction)
{
	Star star = {player};
	Star *COMBAT_STAR = &star;
	Result result = {fraction};
	Test raytest = {&result};
	LineSegClass ray(cast_start, end);
	Vector3 StarTargetingPosition;
@BLOCK@
	return StarTargetingPosition;
}

#define CHECK(test) if (!(test)) { printf("line %d: %s\\n", __LINE__, #test); return 1; }

static bool Finite(const Vector3 &v) { return isfinite(v.X) && isfinite(v.Y) && isfinite(v.Z); }

int main()
{
	// Half a metre in front of the player, inside a tank: the hit is the start itself.
	const Vector3 player(567.0f, 256.3f, -62.4f), start(567.5f, 256.3f, -60.8f);
	const Vector3 ends[] = {Vector3(667.5f, 256.3f, -60.8f), Vector3(600, 300, -80), Vector3(567.5f, 256.3f, -160.8f)};
	for (int i = 0; i < 3; ++i) {
		const Vector3 aim = Aim(player, start, ends[i], 0);
		CHECK(Finite(aim));
		CHECK((aim - player).Length() < 5);
	}
	// It lies ahead along the ray, 1.1 times as far as the player is from the start.
	const Vector3 aim = Aim(player, start, ends[0], 0);
	CHECK(fabsf(aim.X - 568.05f) < 0.01f && fabsf(aim.Y - 256.3f) < 0.01f);
	// A target in front of the player stays where it was hit.
	const Vector3 far_hit = Aim(player, start, ends[0], 0.5f);
	CHECK(fabsf(far_hit.X - 617.5f) < 0.01f);
	// The original correction for a close, but separate, hit is unchanged.
	const Vector3 near_hit = Aim(player, start, ends[0], 0.0025f);
	CHECK(fabsf(near_hit.X - (567.5f + 1.1f * 0.5f / 0.25f)) < 0.01f);
	return 0;
}
'''


class CameraTargetInsideObjectTests(unittest.TestCase):
    def test_aiming_point_stays_finite(self):
        source = CAMERA.read_text(encoding="latin1")
        name = "static float Distance_Past_Player("
        helper = source[source.index(name):].split("\n}\n", 1)[0] + "\n}\n" if name in source else ""
        block = source[source.index("ray.Compute_Point( raytest.Result->Fraction, &StarTargetingPosition );"):]
        block = block[:block.index("//Debug_Say(( \"Targeting")]
        program = PROGRAM.replace("@HELPER@", helper).replace("@BLOCK@", block)
        with tempfile.TemporaryDirectory(prefix="camera-target-") as folder:
            path = Path(folder) / "test.cpp"
            path.write_text(program, encoding="latin1")
            include = [f"-I{ROOT / part}" for part in
                       ("port/compatibility/include", "staging/wwmath", "staging/wwlib", "staging/wwdebug")]
            subprocess.run(["g++", "-std=gnu++17", "-w", "-fpermissive", "-DRENEGADE_HOST_ABI_TEST=1", *include,
                            str(path), "-o", str(Path(folder) / "test")], check=True)
            run = subprocess.run([str(Path(folder) / "test")], capture_output=True, text=True)
        self.assertEqual(run.returncode, 0, run.stdout)


if __name__ == "__main__":
    unittest.main()
