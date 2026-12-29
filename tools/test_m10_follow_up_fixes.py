"""M10 follow-up fixes after the objective-conversation resend (2026-10-07).

Source contracts for four staging patches on scripts/Mission10.cpp:
- scripts-a38-m10-ne-gate-briefing-monitor-first: M10CON018 (adds primary
  1006) registers its monitor before Start_Conversation.
- scripts-a38-m10-attack-target-save-ids: attack/target id tables set in
  Created() are saved under unused SAVE_VARIABLE ids.
- scripts-a38-m10-paradrop-param-buffer: M10_Chinook_ParaDrop formats the
  owner id into a bounded 16-byte buffer.
- scripts-a38-m10-primary-add-before-accomplish: the objective controller adds
  a primary before marking it accomplished.
"""
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
MISSION10 = ROOT / 'staging/scripts/Mission10.cpp'
OBJECTIVES = ROOT / 'staging/combat/objectives.cpp'
STAGE = ROOT / 'tools/stage_sources.sh'
PREVIOUS = 'scripts-a38-m10-objective-conversation-resend.patch'
PATCHES = (
    'scripts-a38-m10-ne-gate-briefing-monitor-first.patch',
    'scripts-a38-m10-attack-target-save-ids.patch',
    'scripts-a38-m10-paradrop-param-buffer.patch',
    'scripts-a38-m10-primary-add-before-accomplish.patch',
)
PRIMARIES = (1001, 1002, 1003, 1004, 1005, 1006, 1007, 1012)


def script_body(source, name):
    start = re.search(r'DECLARE_SCRIPT\s*\(\s*' + name + r'\s*,', source)
    assert start is not None, name
    following = re.search(r'\nDECLARE_SCRIPT\s*\(', source[start.end():])
    end = start.end() + following.start() if following else len(source)
    return source[start.start():end]


def block(text, opener):
    """Return the brace block that starts at the first '{' after opener."""
    start = text.index(opener)
    index = text.index('{', start) + 1
    depth = 1
    while depth:
        depth += {'{': 1, '}': -1}.get(text[index], 0)
        index += 1
    return text[start:index]


def save_ids(body):
    return {name: int(value) for name, value in
            re.findall(r'SAVE_VARIABLE\s*\(\s*(\w+)\s*,\s*(\d+)\s*\)', body)}


class M10FollowUpTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = MISSION10.read_text(errors='replace')

    def test_selection_callbacks(self):
        # Exercise the staged C++ with an RNG that always chooses the first
        # or last available entry. Unbounded retries cannot make progress.
        source = r"""
#include <cassert>
#include <cstdlib>
#include <cstring>
#define DECLARE_SCRIPT(name, params) struct name
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(value, id) ((void)0)
enum { MAMMOTH, ATTACK, TARGET, INNATE_PRIORITY_ENEMY_SEEN };
struct GameObject { int index; };
struct ActionParamsStruct {
    bool AttackCheckBlocked, AttackActive;
    GameObject *target;
    void Set_Basic(void*, int, int) {}
    void Set_Attack(GameObject *p, float, float, bool) { assert(p); target=p; }
};
struct Engine {
    bool high;
    int line, draws, present, attacked, timers;
    GameObject objects[4]={{0},{1},{2},{3}};
    int Get_Random_Int(int low, int end) {
        assert(low==0 && end>0 && ++draws<=1);
        return high ? end-1 : 0;
    }
    int Create_Conversation(const char *name,int,int,bool) {
        assert(std::strncmp(name,"M10CON",6)==0);
        return std::atoi(name+6);
    }
    void Join_Conversation(GameObject*,int) {}
    void Monitor_Conversation(GameObject*,int id) { assert(id==line); }
    void Start_Conversation(int id,int key) {
        assert(key==100000+id && id>=65 && id<=70);
        line=id;
    }
    GameObject *Find_Object(int id) {
        int i = id==2000788 ? 0 : id-2000794;
        assert(i>=0 && i<4);
        return present&(1<<i) ? &objects[i] : nullptr;
    }
    void Action_Attack(GameObject*,ActionParamsStruct p) { attacked=1<<p.target->index; }
    void Start_Timer(GameObject*,void*,float delay,int id) {
        assert(delay==5 && id==0);
        ++timers;
    }
} engine, *Commands=&engine;
"""
        for name in ('M10_SoldierPoke', 'M10_Mammoth_Attack'):
            source += script_body(self.source, name) + '\n'
        source += r"""
int main() {
    for (int high=0; high<2; ++high) {
        engine.high=high;
        for (int mask=0; mask<64; ++mask) {
            M10_SoldierPoke soldier{};
            int seen=mask;
            for (int i=0;i<6;++i) soldier.already_picked[i]=mask&(1<<i);
            for (int step=0;step<13;++step) {
                if (seen==63) seen=0;
                engine.draws=engine.line=0;
                soldier.Poked(nullptr,nullptr);
                assert(engine.draws==1 && engine.line>=65 && engine.line<=70);
                int bit=1<<(engine.line-65);
                assert(!(seen&bit));
                seen|=bit;
                for (int i=0;i<6;++i) assert(soldier.already_picked[i]==bool(seen&(1<<i)));
            }
        }
        for (int mask=0;mask<16;++mask) for (int live=0;live<16;++live)
        for (int choice=-1;choice<=4;++choice) {
            M10_Mammoth_Attack tank{};
            engine.draws=0;
            tank.Created(nullptr);
            for (int i=0;i<4;++i) tank.valid[i]=mask&(1<<i);
            engine.present=live;
            engine.draws=engine.timers=engine.attacked=0;
            tank.choice=choice;
            tank.Timer_Expired(nullptr,0);
            assert(!tank.attacking && engine.timers==1);
            if (mask&live) assert(engine.attacked&mask&live);
            else assert(!engine.attacked);
            if (choice>=0 && choice<4 && (mask&live&(1<<choice)))
                assert(engine.attacked==(1<<choice) && !engine.draws);
        }
    }
}
"""
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'm10'
            subprocess.run(['g++', '-std=c++17', '-O1', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', '-x', 'c++', '-', '-o', exe],
                           input=source, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)

    def test_ne_gate_briefing_monitor_precedes_start(self):
        body = script_body(self.source, 'M10_Conversation_Zone')
        case = block(body, 'case 18:')
        create = case.index('Create_Conversation("M10CON018"')
        monitor = case.index('Monitor_Conversation(obj, id);')
        start = case.index('Start_Conversation(id, 100018);')
        self.assertLess(case.index('already_entered = true;'), create)
        self.assertLess(create, monitor)
        self.assertLess(monitor, start)
        self.assertEqual(case.count('Monitor_Conversation(obj, id);'), 1)
        self.assertRegex(case[start:], r'if \(id < 0\)\s*\{\s*Action_Complete\(obj, 100018, '
                         r'ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT\);')
        complete = block(body, 'void Action_Complete')
        handler = block(complete, 'if (action_id == 100018)')
        self.assertIn('Send_Custom_Event(obj, obj_con, 1006, 3);', handler)
        self.assertNotIn('reason', handler)
        # 1006 is added nowhere else, so this briefing is the only source of its guidance.
        self.assertEqual(self.source.count('1006, 3)'), 1)

    def test_attack_tables_saved_with_unique_ids(self):
        expected = {
            'M10_Stealth_Attack_01': {'attack_loc': 9, 'same': 8},
            'M10_Stealth_Attack_02': {'attack_loc': 8, 'same': 9},
            'M10_Mammoth_Attack': {'target': 4},
        }
        for script, wanted in expected.items():
            with self.subTest(script=script):
                body = script_body(self.source, script)
                ids = save_ids(body)
                values = [int(v) for v in re.findall(r'SAVE_VARIABLE\s*\(\s*\w+\s*,\s*(\d+)\s*\)', body)]
                self.assertEqual(len(values), len(set(values)), 'duplicate SAVE_VARIABLE id')
                self.assertTrue(all(0 < value < 256 for value in values))
                for name, save_id in wanted.items():
                    self.assertEqual(ids.get(name), save_id)
                created = block(body, 'void Created')
                for name in wanted:
                    self.assertRegex(created, r'\b%s\s*(\[\s*\d+\s*\])?\s*=' % name)
        # Auto_Save_Variable drops anything over 250 bytes.
        for script, array, count in (('M10_Stealth_Attack_01', 'attack_loc', 13),
                                     ('M10_Stealth_Attack_02', 'attack_loc', 13),
                                     ('M10_Mammoth_Attack', 'target', 4)):
            body = script_body(self.source, script)
            self.assertRegex(body, r'int\s+%s\s*\[\s*%d\s*\]' % (array, count))
            self.assertLessEqual(count * 4, 250)

    def test_paradrop_parameter_buffer_bounded(self):
        body = script_body(self.source, 'M10_Chinook_ParaDrop')
        self.assertIn('char params[16];', body)
        self.assertIn('snprintf(params, sizeof(params), "%d", Commands->Get_ID(obj));', body)
        self.assertNotRegex(body, r'\bsprintf\s*\(\s*params')
        self.assertGreaterEqual(16, len(str(-2**31)) + 1)

    def test_primary_added_before_accomplished(self):
        body = script_body(self.source, 'M10_Objective_Controller')
        custom = block(body, 'void Custom')
        add = custom.index('Add_An_Objective(type);')
        accomplish = custom.index('Commands->Set_Objective_Status(type, OBJECTIVE_STATUS_ACCOMPLISHED);')
        count = custom.index('++primary_count')
        self.assertLess(add, accomplish)
        self.assertLess(accomplish, count)
        guard = custom.rindex('if (type < 1008 || type == 1012)', 0, add)
        self.assertNotIn('}', custom[guard:add])
        self.assertEqual(custom.count('Add_An_Objective(type);'), 2)  # case 3 and the new site
        helper = block(body, 'void Add_An_Objective')
        for objective in PRIMARIES:
            case = block(helper, 'case %d:' % objective)
            self.assertIn('Add_Objective(%d, OBJECTIVE_TYPE_PRIMARY' % objective, case)
            self.assertNotIn('Send_Custom_Event', case)
        # Duplicate adds return before creating a second objective or a message.
        objectives = OBJECTIVES.read_text(errors='replace')
        add_fn = block(objectives, 'void\tObjectiveManager::Add_Objective(')
        self.assertRegex(add_fn, r'if \( Find_Objective\( id \) != NULL \) \{\s*'
                         r'Debug_Say\(\( "Adding a duplicate Objective ID\\n" \)\);\s*return;')

    def test_shared_radar_warning(self):
        scripts = MISSION10.read_text(encoding="latin1")
        commands = (ROOT / "staging/combat/scriptcommands.cpp").read_text(encoding="latin1")
        scramble = script_body(scripts, "M10_Radar_Scramble")
        restore = script_body(scripts, "M10_Radar_UnScramble")
        code = r"""
#include <cassert>
#include <cstring>
#include "string_ids.h"
static_assert(IDS_M01DSGN_DSGN0281I1EVAG_TXT == 3765);
enum { ENTERED = 1 };
struct GameObject { int id; } zones[] = {{1110022}, {1100160}, {1153932}, {1153931}};
struct ConversationMgrClass {
    static inline bool key;
    static bool Is_Key_Conversation_Playing() { return key; }
};
struct SoldierGameObj {
    static inline int spoken;
    static void Say_Dynamic_Dialogue(int text, SoldierGameObj *actor) {
        assert(text == 3765 && !actor);
        ++spoken;
    }
};
@ANNOUNCE@
struct Sink {
    bool radar=true, missing=false;
    int lookups=0, disabled=0, start=0, joined=0, monitored=0;
    GameObject *offline=nullptr;
    float Get_Health(GameObject *g) { return g == offline ? 0 : 100; }
    GameObject *Find_Object(int id) {
        for (auto &zone : zones) if (zone.id == id) return &zone;
        assert(false); return nullptr;
    }
    void Send_Custom_Event(GameObject*, GameObject*, int, int);
    int Create_Conversation(const char *name, int priority, int distance, bool interruptible) {
        assert(!strcmp(name,"M03CON068") && priority==99 && distance==2000 && !interruptible);
        ++lookups;
        return missing ? -1 : 37;
    }
    void Join_Conversation(GameObject *g, int id) { assert(!g && id==37); ++joined; }
    void Start_Conversation(int id, int action) { assert(id==37 && action==100068); ++start; }
    void Monitor_Conversation(GameObject *g, int id) { assert(g==zones && id==37); ++monitored; }
    void Enable_Radar(bool on) { radar=on; disabled += !on; }
} sink, *Commands=&sink;
struct Zone {
    bool already_entered=false;
    @CUSTOM@
    @ENTER@
} a, b;
struct Exit { @EXIT@ };
void Sink::Send_Custom_Event(GameObject *sender, GameObject *dest, int type, int param) {
    assert(dest == zones || dest == zones+1);
    (dest == zones ? a : b).Custom(dest,type,param,sender);
}
int main() {
    for (int scenario=0; scenario<3; ++scenario) {
        a=Zone{}; b=Zone{}; sink=Sink{};
        sink.missing=scenario!=0;
        SoldierGameObj::spoken=0;
        ConversationMgrClass::key=scenario==2;
        for (int i : {2,3}) {
            sink.offline=zones+i;
            a.Entered(zones,nullptr);
            assert(sink.radar && !sink.lookups && !a.already_entered && !b.already_entered);
        }
        sink.offline=nullptr;
        a.Entered(zones,nullptr);
        assert(!sink.radar && a.already_entered && b.already_entered);
        Exit{}.Entered(nullptr,nullptr);
        assert(sink.radar);
        b.Entered(zones+1,nullptr);
        assert(!sink.radar && sink.disabled==2 && sink.lookups==1);
        assert(sink.start==(scenario==0) && sink.joined==sink.start && sink.monitored==sink.start);
        assert(SoldierGameObj::spoken==(scenario==1));
    }
}
"""
        for tag, source, name in (
            ("ANNOUNCE", commands, "void A35_Play_Non_Key_Announcement("),
            ("CUSTOM", scramble, "void Custom("),
            ("ENTER", scramble, "void Entered ("),
            ("EXIT", restore, "void Entered ("),
        ):
            code = code.replace(f"@{tag}@", block(source, name))
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / "radar"
            subprocess.run(["g++", "-std=c++17", "-include", "initializer_list",
                            "-I", str(MISSION10.parent), "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-no-pie", "-x", "c++", "-", "-o", str(exe)],
                           input=code, text=True, check=True)
            subprocess.run([str(exe)], check=True)

    def test_patches_registered_after_resend_patch(self):
        stage = STAGE.read_text()
        previous = stage.index(PREVIOUS)
        for patch in PATCHES:
            with self.subTest(patch=patch):
                self.assertEqual(stage.count(patch), 1)
                self.assertLess(previous, stage.index(patch))
                text = (ROOT / 'port/patches' / patch).read_text()
                self.assertEqual(re.findall(r'^\+\+\+ (\S+)', text, re.M), ['b/Mission10.cpp'])
        positions = [stage.index(patch) for patch in PATCHES]
        self.assertEqual(positions, sorted(positions))


if __name__ == '__main__':
    unittest.main()
