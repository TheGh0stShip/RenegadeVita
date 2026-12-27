"""M13: the gunners stop at the end of their target list; copied emitters keep their settings."""
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STAGING = ROOT / 'staging'


def script(source, name):
    start = re.search(r'DECLARE_SCRIPT\s*\(\s*' + name + r'\s*,', source).start()
    return source[start:source.index('\n};', start) + 3]


def run(code):
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder)
        (path / 'case.cpp').write_text(code)
        subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-w', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=all', path / 'case.cpp', '-o', path / 'case'], check=True)
        return subprocess.run([path / 'case'], capture_output=True, text=True, timeout=20)


TARGETS = r'''
#include <cassert>
#include <cstdio>
#include <vector>
#define DECLARE_SCRIPT(name, params) struct name
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(value, id) ((void)0)
enum { INNATE_PRIORITY_ENEMY_SEEN };
enum ActionCompleteReason { DONE };
struct Vector3 { Vector3(float, float, float) {} };
struct GameObject { int id; };
struct ActionParamsStruct {
	int WaypathID; bool AttackActive; GameObject *target;
	template <class... A> void Set_Basic(A...) {}
	template <class... A> void Set_Movement(A...) {}
	template <class... A> void Set_Attack(GameObject *object, A...) { target = object; }
};
std::vector<GameObject> world;
std::vector<int> attacked, asked;
int freed = 0;
struct Engine {
	GameObject *Find_Object(int id)
	{
		asked.push_back(id);
		for (GameObject &object : world) if (object.id == id) return &object;
		return NULL;
	}
	void Action_Attack(GameObject *, const ActionParamsStruct &params) { attacked.push_back(params.target->id); }
	void Innate_Enable(GameObject *) { ++freed; }
	template <class... A> void Attach_Script(A...) {}
	template <class... A> int Create_Conversation(A...) { return 1; }
	template <class... A> void Join_Conversation(A...) {}
	template <class... A> void Start_Conversation(A...) {}
	template <class... A> void Action_Goto(A...) {}
	template <class... A> void Action_Reset(A...) {}
	template <class... A> void Modify_Action(A...) {}
	template <class... A> void Send_Custom_Event(A...) {}
	template <class... A> void Debug_Message(A...) {}
	int Get_Random(int low, int) { return low; }
} engine, *Commands = &engine;
%s
int main()
{
	// Objects whose numbers a script could only name by reading past its list.
	for (int id = 0; id < 9; ++id) world.push_back({id ? id : 9});
	for (int id : {MX0_A03_NOD_BUGGIE_ID, MX0_A03_NOD_HARVESTER_ID, MX0_A03_NOD_TURRET_ONE, MX0_A03_NOD_TURRET_TWO})
		world.push_back({id});
	GameObject self = {1500000001};
	%s
	for (int id : attacked) printf("%%d ", id);
	printf("freed=%%d", freed);
}
'''


class TargetListTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = (STAGING / 'scripts/MissionX0.cpp').read_text(encoding='latin-1')
        header = (STAGING / 'scripts/MissionX0.h').read_text(encoding='latin-1')
        cls.defines = '#define M00_SEND_OBJECT_ID 1\n' + '\n'.join(re.findall(r'^#define\s+MX0_A03_\w+\s+\d+', header, re.M)) + '\n'

    def play(self, name, moves):
        done = run(TARGETS % (self.defines + script(self.source, name), moves))
        self.assertEqual(done.returncode, 0, done.stderr[-1500:])
        return done.stdout

    def test_the_humvee_takes_buggy_and_harvester_and_then_whoever_it_sees(self):
        moves = '''MX0_A03_HUMVEE car; car.Created(&self);
	car.Action_Complete(&self, 0, DONE);
	for (int i = 0; i < 4; ++i) car.Action_Complete(&self, 1, DONE);
	car.Action_Complete(&self, 0, DONE);	// the way there ends after the fighting
	car.Custom(&self, 2, 0, NULL);'''
        self.assertEqual(self.play('MX0_A03_HUMVEE', moves), '1400081 1400001 freed=3')

    def test_the_tank_takes_turrets_buggy_and_harvester_and_then_nobody(self):
        moves = '''MX0_A03_TANK tank; tank.Created(&self);
	for (int i = 0; i < 7; ++i) { tank.Custom(&self, 0, 0, NULL); tank.Action_Complete(&self, 0, DONE); }'''
        self.assertEqual(self.play('MX0_A03_TANK', moves), '1400144 1400146 1400081 1400001 freed=0')


COPIES = r'''
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>
#define SET_REF_OWNER(object) ((void)0)
#define _strdup strdup
struct Vector3 { float x = 0, y = 0, z = 0; };
struct Quaternion { float x = 0, y = 0, z = 0, w = 1; };
struct Vector3Randomizer { Vector3Randomizer *Clone() const { return new Vector3Randomizer; } };
struct RenderObjClass { RenderObjClass() {} RenderObjClass(const RenderObjClass &) {} };
struct ParticleEmitterClass;
struct ParticleBufferClass {
	RenderObjClass *Clone() const { return (RenderObjClass *) new ParticleBufferClass; }
	void Set_Emitter(ParticleEmitterClass *) {}
};
struct ParticleEmitterClass : RenderObjClass {
	ParticleEmitterClass() {}
	ParticleEmitterClass(const ParticleEmitterClass &);
%s
};
%s
int main()
{
	alignas(ParticleEmitterClass) static unsigned char first[sizeof(ParticleEmitterClass)], second[sizeof(ParticleEmitterClass)];
	for (int remove = 0; remove < 2; ++remove) for (int fill : {0x00, 0x01, 0xbe}) {
		memset(first, 0, sizeof(first));
		ParticleEmitterClass *source = new (first) ParticleEmitterClass;
		source->PosRand = source->VelRand = NULL;
		source->Buffer = new ParticleBufferClass;
		source->NameString = strdup("effect");
		source->UserString = NULL;
		source->OneTimeBurst = source->IsComplete = source->Active = false;
		source->RemoveOnComplete = remove;
		memset(second, fill, sizeof(second));		// memory somebody else has used
		ParticleEmitterClass *copy = new (second) ParticleEmitterClass(*source);
		unsigned char flag;
		memcpy(&flag, &copy->RemoveOnComplete, 1);
		if (flag != remove || copy->UserString != NULL) { printf("fill %%#x: flag %%d instead of %%d", fill, flag, remove); return 1; }
		free(copy->NameString); free(source->NameString);
		delete copy->Buffer; delete source->Buffer;
	}
}
'''


class EmitterCopyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        header = (STAGING / 'ww3d2/part_emt.h').read_text(encoding='latin-1')
        start = re.search(r'unsigned int\s+EmitRate;', header).start()
        cls.members = header[start:header.index('Buffer;', start) + 7]
        cls.members = '\n'.join(line for line in cls.members.splitlines() if ';' in line.split('//')[0])
        source = (STAGING / 'ww3d2/part_emt.cpp').read_text(encoding='latin-1')
        start = source.index('ParticleEmitterClass::ParticleEmitterClass(const ParticleEmitterClass & src)')
        cls.copy = source[start:source.index('\n}', start) + 2]

    def test_a_finished_copy_goes_by_the_flag_of_its_model_not_by_old_memory(self):
        done = run(COPIES % (self.members, self.copy))
        self.assertEqual(done.returncode, 0, done.stdout + done.stderr[-1500:])

    def test_the_copy_sets_every_member(self):
        names = re.findall(r'(\w+)\s*;', re.sub(r'//.*', '', self.members))
        self.assertGreater(len(names), 20)
        for name in names:
            self.assertRegex(self.copy, r'\b' + name + r'\s*(=[^=]|\()', name)


if __name__ == '__main__':
    unittest.main()
