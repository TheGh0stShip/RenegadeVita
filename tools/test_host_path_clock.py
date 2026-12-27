"""Equal host runs give the path finder equal work per frame; the console keeps its real clock."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
WWPHYS = ROOT / "staging/wwphys"

# The original loops of pathmgr.cpp and pathsolve.cpp over paths whose nodes take
# a different time in every run.
PROGRAM = r'''
#include <cstdio>
#include <cstdlib>
#include <time.h>
#include "renegade_path_clock.h"
typedef unsigned int uint32;
#ifndef __int64
#define __int64 int64_t
#endif
struct Vector3 {};
#define WWMEMLOG(x)
static unsigned Delay;
static void Burn()
{
	timespec begin, now; clock_gettime(CLOCK_MONOTONIC, &begin);
	const long wait = Delay ? rand() % Delay : 0;
	do clock_gettime(CLOCK_MONOTONIC, &now);
	while ((now.tv_sec - begin.tv_sec) * 1000000000L + now.tv_nsec - begin.tv_nsec < wait);
}
#ifdef HOOK
extern "C" int Renegade_Host_Path_Clock(LARGE_INTEGER *counter)
{
	if (getenv("REAL")) return 0;
	static LARGE_INTEGER counted = 0; counted += 2000; *counter = counted; return 1;
}
#endif
struct PathNodeClass {
	int Sector; int Peek_Sector() { return Sector; } void Add_Ref() {} void On_Final_Path(bool) {}
	PathNodeClass *Peek_Parent_Node() { return NULL; }
};
struct Heap { int Left; PathNodeClass Node; PathNodeClass *Remove_Min() { Node.Sector = --Left; return &Node; } };
class PathSolveClass {
public:
	enum STATE_DESC { THINKING, SOLVED_PATH, ERROR_NO_PATH };
	STATE_DESC m_State = THINKING; int m_DestSector = 0; Heap m_BinaryHeap; PathNodeClass *m_CompletedNode = NULL;
	static __int64 _TicksPerMilliSec;
	void Post_Process_Path() {} void Process_Portals(PathNodeClass *) { Burn(); } void Unlink_Pathfind_Hooks() {}
	void Resolve_Path(unsigned int milliseconds);
	STATE_DESC Timestep(unsigned int milliseconds) { if (m_State == THINKING) Resolve_Path(milliseconds); return m_State; }
};
__int64 PathSolveClass::_TicksPerMilliSec = 1000000;
class PathMgrClass {
public:
	static __int64 TicksPerMilliSec; static PathSolveClass *ActivePath, Paths[40]; static int Next;
	static void Activate_New_Priority_Path(const Vector3 &) { if (Next < 40) ActivePath = &Paths[Next++]; }
	static void Resolve_Paths(const Vector3 &camera_pos, uint32 milliseconds);
};
__int64 PathMgrClass::TicksPerMilliSec = 1000000;
PathSolveClass *PathMgrClass::ActivePath, PathMgrClass::Paths[40]; int PathMgrClass::Next;
namespace Solve {
#include "solve.inc"
}
namespace Manage {
#include "manage.inc"
}
int main(int, char **argv)
{
	srand(atoi(argv[1])); Delay = atoi(argv[2]);
	for (int i = 0; i < 40; ++i) PathMgrClass::Paths[i].m_BinaryHeap.Left = 100 + i * 397 % 5000;
	for (int frame = 0; frame < 60; ++frame) {
		PathMgrClass::Resolve_Paths(Vector3(), 5);
		int left = 0; for (PathSolveClass &path : PathMgrClass::Paths) left += path.m_BinaryHeap.Left;
		printf("%d %d\n", PathMgrClass::Next, left);
	}
	return 0;
}
'''


def function(source, head):
    """Get_Time() and the function that starts with this head."""
    clock = source[source.index("static inline __int64\nGet_Time (void)"):]
    clock = clock[:clock.index("\n}") + 2]
    body = source[source.index("void\n" + head):]
    return clock + "\n" + body[:body.index("\n}") + 2] + "\n"


class HostPathClock(unittest.TestCase):
    def setUp(self):
        self.manage = (WWPHYS / "pathmgr.cpp").read_text(encoding="latin-1").replace("\r\n", "\n")
        self.solve = (WWPHYS / "pathsolve.cpp").read_text(encoding="latin-1").replace("\r\n", "\n")

    def runs(self, manage, solve, *flags, env=None):
        with tempfile.TemporaryDirectory(prefix="renegade-path-clock-") as work:
            work = Path(work)
            # Definitions of class members stand outside of a namespace.
            program = PROGRAM.replace("namespace Solve {", "").replace("namespace Manage {", "")
            program = program.replace('#include "solve.inc"\n}', '#define Get_Time Solve_Time\n#include "solve.inc"\n#undef Get_Time')
            program = program.replace('#include "manage.inc"\n}', '#include "manage.inc"')
            (work / "path.cpp").write_text(program)
            (work / "manage.inc").write_text(function(manage, "PathMgrClass::Resolve_Paths ("))
            (work / "solve.inc").write_text(function(solve, "PathSolveClass::Resolve_Path ("))
            subprocess.run(["g++", "-std=gnu++17", "-O1", "-w", "-fpermissive", *flags,
                            "-I", str(ROOT / "port/compatibility/include"), "-I", str(work),
                            str(work / "path.cpp"), "-o", str(work / "path")], check=True)
            results = []
            for seed, delay in (("1", "0"), ("2", "3000"), ("3", "9000")):
                result = subprocess.run([str(work / "path"), seed, delay], check=True, capture_output=True,
                                        text=True, env=env or {}, timeout=60)
                results.append(result.stdout)
            return results

    def test_equal_runs_find_equal_paths(self):
        runs = self.runs(self.manage, self.solve, "-DHOOK")
        self.assertEqual(len(set(runs)), 1)
        # Paths were still under way at the end of frames, and all were found at last.
        steps = [line.split() for line in runs[0].splitlines()]
        self.assertGreater(len({step[1] for step in steps}), 10)
        self.assertEqual(steps[-1], ["40", "0"])

    def test_one_file_on_the_real_clock_is_noticed(self):
        # Either the runs scatter, or a share of a frame no longer has the right end.
        right = set(self.runs(self.manage, self.solve, "-DHOOK"))
        real = lambda text: text.replace("Renegade_Path_Clock (", "::QueryPerformanceCounter (")
        for manage, solve in ((real(self.manage), self.solve), (self.manage, real(self.solve))):
            self.assertNotEqual((manage, solve), (self.manage, self.solve))
            self.assertNotEqual(set(self.runs(manage, solve, "-DHOOK")), right)

    def test_real_time_without_the_hook(self):
        self.assertGreater(len(set(self.runs(self.manage, self.solve))), 1)
        self.assertGreater(len(set(self.runs(self.manage, self.solve, "-DHOOK", env={"REAL": "1"}))), 1)

    def test_the_console_reads_its_own_clock(self):
        header = ROOT / "port/compatibility/include/renegade_path_clock.h"
        for flags, hooks in ((["-D__vita__"], 0), ([], 3)):
            text = subprocess.run(["g++", "-std=gnu++17", "-E", "-P", "-x", "c++", *flags,
                                   "-I", str(ROOT / "port/compatibility/include"), str(header)],
                                  check=True, capture_output=True, text=True).stdout
            self.assertEqual(text.count("Renegade_Host_Path_Clock"), hooks)
            clock = text[text.index("void Renegade_Path_Clock("):]
            self.assertIn("QueryPerformanceCounter(counter);", clock)
        for path in (ROOT / "port").rglob("*.cpp"):
            self.assertNotIn("Renegade_Host_Path_Clock", path.read_text(errors="replace"), path)


if __name__ == "__main__":
    unittest.main()
