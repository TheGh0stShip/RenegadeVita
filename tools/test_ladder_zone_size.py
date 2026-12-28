"""Exercise the original ladder coordination bounds and membership query."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / "staging"
DECLARED = "AABoxClass new_zone;"
INITIALIZER = "new_zone.Extent.Set (0, 0, 0);"

PROGRAM = r'''
#include "always.h"
#include "aabox.h"
#include "obbox.h"
#include "vector.h"
#include <stdio.h>

struct TransitionInstanceClass {
    OBBoxClass Zone;
    Matrix3D End;
    const OBBoxClass &Get_Zone() const { return Zone; }
    const Matrix3D &Get_Ending_TM() const { return End; }
};
static DynamicVectorClass<TransitionInstanceClass *> Ladders;
struct TransitionManager {
    static void Build_Ladder_List(DynamicVectorClass<TransitionInstanceClass *> &list) { list = Ladders; }
};
struct UnitCoordinationZoneMgr {
    static DynamicVectorClass<AABoxClass> ZoneList;
    static void Detect_Ladder_Zones();
    static bool Is_Unit_In_Zone(const Vector3 &pos);
};
DynamicVectorClass<AABoxClass> UnitCoordinationZoneMgr::ZoneList;
static float prior;
#include "zones.inc"

int main() {
    using Manager = UnitCoordinationZoneMgr;
    Manager::Detect_Ladder_Zones();
    if (Manager::Is_Unit_In_Zone(Vector3(0, 0, 0))) return 2;

    // A wide trigger, a narrow trigger and a rotated trigger with the exit on the left.
    TransitionInstanceClass ladders[3];
    const Matrix3 rotated(Vector3(0,-1,0), Vector3(1,0,0), Vector3(0,0,1));
    for (int i = 0; i < 3; ++i) {
        const float x = 100.0f * i;
        ladders[i].Zone = OBBoxClass(Vector3(x,0,1), Vector3(i ? 0.5f : 6,1,1),
                                     i == 2 ? rotated : Matrix3(true));
        ladders[i].End = Matrix3D(Vector3(x + (i == 2 ? -2 : 2),0,5));
        Ladders.Add(&ladders[i]);
    }
    const float seeds[] = {0, 9, -3e20f};
    for (float seed : seeds) {
        prior = seed;
        Manager::ZoneList.Delete_All();
        Manager::Detect_Ladder_Zones();
        if (Manager::ZoneList.Count() != 3) return 3;
        const float lo[] = {-6, 99.5f, 198}, hi[] = {6, 102, 201}, y[] = {1, 1, 0.5f};
        for (int i = 0; i < 3; ++i) {
            const auto inside = Manager::Is_Unit_In_Zone;
            const float x = 100.0f * i;
            if (!inside(ladders[i].End.Get_Translation()) || !inside(Vector3(x,0,1)) ||
                !inside(Vector3(lo[i],-y[i],0)) || !inside(Vector3(hi[i],y[i],5)) ||
                inside(Vector3(lo[i]-0.125f,0,1)) || inside(Vector3(hi[i]+0.125f,0,1)) ||
                inside(Vector3(x,y[i]+0.125f,1)) || inside(Vector3(x,-y[i]-0.125f,1)) ||
                inside(Vector3(x,0,-0.125f)) || inside(Vector3(x,0,5.125f))) {
                printf("wrong bounds for ladder %d with prior extent %g\n", i, prior);
                return 1;
            }
        }
    }
}
'''


class LadderZoneTests(unittest.TestCase):
    def test_ladder_bounds_and_membership(self):
        source = (STAGE / "combat/unitcoordinationzonemgr.cpp").read_text(encoding="latin-1")
        parts = []
        for name in ("void\nUnitCoordinationZoneMgr::Detect_Ladder_Zones",
                     "bool\nUnitCoordinationZoneMgr::Is_Unit_In_Zone"):
            start = source.index(name)
            parts.append(source[start:source.index("\n}\n", start) + 3])
        methods = "".join(parts)
        # Fill otherwise unspecified storage deterministically before production initialization.
        self.assertEqual(methods.count(DECLARED), 1)
        methods = methods.replace(DECLARED, DECLARED + " new_zone.Extent.Set (prior, prior, prior);")
        with tempfile.TemporaryDirectory(prefix="renegade-ladder-") as folder:
            folder = Path(folder)
            (folder / "test.cpp").write_text(PROGRAM)
            command = ["c++", "-std=gnu++17", "-O1", "-fpermissive", "-w", "-ffunction-sections",
                       "-fdata-sections", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                       "-DNDEBUG=1", "-D_UNIX=1", "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
                       "-include", str(ROOT / "port/compatibility/include/msvc_compat.h")]
            for relative in ("port/platform", "port/compatibility/include", "staging/wwmath", "staging/wwlib",
                             "staging/wwsaveload", "upstream/CnC_Renegade/Code/wwdebug"):
                command += ["-I", str(ROOT / relative)]
            command += [str(folder / "test.cpp")]
            command += [str(STAGE / "wwmath" / f"{name}.cpp")
                        for name in ("aabox", "obbox", "matrix3", "matrix3d", "wwmath")]
            for body, expected in ((methods, 0), (methods.replace(INITIALIZER, ""), 1)):
                (folder / "zones.inc").write_text(body, encoding="latin-1")
                built = subprocess.run(command + ["-Wl,--gc-sections", "-o", str(folder / "test")],
                                       capture_output=True, text=True)
                self.assertEqual(built.returncode, 0, built.stderr[-3000:])
                result = subprocess.run([str(folder / "test")], capture_output=True, text=True)
                self.assertEqual(result.returncode, expected, result.stdout + result.stderr)
                if expected:
                    self.assertIn("wrong bounds for ladder 0 with prior extent 9", result.stdout)


if __name__ == "__main__":
    unittest.main()

# Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
# GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
