"""M10 objectives 1001/1002/1004/1005 survive a key-conversation preemption.

Source contract for scripts-a38-m10-objective-conversation-resend.patch. The
four follow-up conversations are not key, so ActiveConversationClass::
Start_Conversation stops them at once while a key conversation plays. The
patch registers the monitor before Start_Conversation, so that stop reaches
Action_Complete, and guards each objective send with a saved flag.
"""
from collections import Counter
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
MISSION10 = ROOT / 'staging/scripts/Mission10.cpp'
UPSTREAM_MISSION10 = ROOT / 'upstream/CnC_Renegade/Code/Scripts/Mission10.cpp'
ACTIVE = ROOT / 'staging/combat/activeconversation.cpp'
COMMANDS = ROOT / 'staging/combat/scriptcommands.cpp'
STAGE = ROOT / 'tools/stage_sources.sh'
PATCH = 'scripts-a38-m10-objective-conversation-resend.patch'

# script, trigger, conversation, action id, objective, guard flag, save id
SITES = (
    ('M10_Power_Plant', 'Killed', 'M10CON014', 100014, 1001, 'objective_sent', 2),
    ('M10_Con_Yard', 'Killed', 'M10CON005', 100005, 1002, 'objective_sent', 1),
    ('M10_Comm_Center', 'Killed', 'M10CON011', 100011, 1004, 'objective_sent', 1),
    ('M10_Gate_Check', 'Poked', 'M10CON002', 100002, 1005, 'objective_1005_sent', 4),
)


def script_body(source, name):
    start = re.search(r'DECLARE_SCRIPT\s*\(\s*' + name + r'\s*,', source)
    assert start is not None, name
    following = re.search(r'\nDECLARE_SCRIPT\s*\(', source[start.end():])
    end = start.end() + following.start() if following else len(source)
    return source[start.start():end]


def method(body, name):
    """Return one member function, matched by brace depth."""
    match = re.search(r'void\s+' + name + r'\s*\([^)]*\)\s*\{', body)
    assert match is not None, name
    depth, index = 1, match.end()
    while depth:
        depth += {'{': 1, '}': -1}.get(body[index], 0)
        index += 1
    return body[match.start():index]


def function(source, signature):
    start = source.index(signature)
    brace = source.index('{', start)
    depth, index = 1, brace + 1
    while depth:
        depth += {'{': 1, '}': -1}.get(source[index], 0)
        index += 1
    return source[start:index]


class M10ObjectiveConversationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.source = MISSION10.read_text(errors='replace')

    def test_monitor_registered_before_start(self):
        for script, trigger, conversation, action, _, _, _ in SITES:
            with self.subTest(script=script):
                body = method(script_body(self.source, script), trigger)
                create = body.index('Create_Conversation("%s"' % conversation)
                start = body.index('Start_Conversation(id, %d);' % action)
                monitor = body.index('Monitor_Conversation(obj, id);', create)
                self.assertLess(create, monitor)
                self.assertLess(monitor, start)
                self.assertEqual(body.count('Start_Conversation(id, %d);' % action), 1)
                fallback = body[start:]
                self.assertRegex(fallback, r'if \(id < 0\)\s*\{\s*Action_Complete\(obj, %d, '
                                 r'ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT\);' % action)

    def test_objective_sent_once_behind_saved_flag(self):
        for script, _, _, action, objective, flag, save_id in SITES:
            with self.subTest(script=script):
                body = script_body(self.source, script)
                ids = [int(value) for value in re.findall(r'SAVE_VARIABLE\s*\(\s*\w+\s*,\s*(\d+)\s*\)', body)]
                self.assertEqual(len(ids), len(set(ids)), 'duplicate SAVE_VARIABLE id')
                self.assertRegex(body, r'SAVE_VARIABLE\s*\(\s*%s\s*,\s*%d\s*\)' % (flag, save_id))
                self.assertIn('%s = false;' % flag, method(body, 'Created'))
                complete = method(body, 'Action_Complete')
                send = 'Send_Custom_Event(obj, obj_con, %d, 1);' % objective
                self.assertEqual(complete.count(send), 1)
                self.assertEqual(body.count(send), 1, 'objective must have one sender')
                guard = complete.index('!%s' % flag)
                assign = complete.index('%s = true;' % flag)
                self.assertLess(complete.index('action_id == %d' % action), guard)
                self.assertLess(guard, assign)
                self.assertLess(assign, complete.index(send))

    def test_engine_preemption_and_single_notify_assumptions(self):
        active = ACTIVE.read_text(errors='replace')
        start = function(active, 'ActiveConversationClass::Start_Conversation (void)')
        self.assertRegex(start, r'Is_Key_Conversation_Playing \(\)\) \{\s*'
                         r'Stop_Conversation \(ACTION_COMPLETE_CONVERSATION_INTERRUPTED\);')
        self.assertNotIn('MonitorArray', start)
        register = function(active, 'ActiveConversationClass::Register_Monitor (ScriptableGameObj *game_obj)')
        self.assertNotIn('State', register)
        stop = function(active, 'ActiveConversationClass::Stop_Conversation (ActionCompleteReason reason)')
        self.assertRegex(stop, r'if \(Is_Finished \(\)\) \{\s*return ;')
        self.assertEqual(stop.count('Notify_Monitors_On_End (reason);'), 1)
        notify = function(active, 'ActiveConversationClass::Notify_Monitors_On_End (ActionCompleteReason reason)')
        self.assertIn('->Action_Complete (game_obj, ActionID, reason);', notify)
        self.assertNotIn('if (reason', notify)
        commands = COMMANDS.read_text(errors='replace')
        monitor = function(commands, 'void\tMonitor_Conversation( GameObject * object, int active_conversation_id )')
        self.assertIn('Find_Active_Conversation( active_conversation_id);', monitor)
        self.assertIn('Register_Monitor( object );', monitor)

    def test_other_conversation_sites_keep_retail_order(self):
        if not UPSTREAM_MISSION10.is_file():
            self.skipTest('upstream source not present in this checkout')
        pattern = re.compile(r'Start_Conversation\((\w+), (\d+)\);\s*\n\s*Commands->Monitor_Conversation\(obj, \1\);')
        upstream = Counter(pattern.findall(UPSTREAM_MISSION10.read_text(errors='replace')))
        staged = Counter(pattern.findall(self.source))
        # The NW/NE confirmations (008/017) no longer monitor for credit.
        # Include the northeast gate briefing and the two airstrip zones.
        # A count alone would miss moving the wrong conversation.
        changed = [site[3] for site in SITES] + [
            100008, 100017, 100018, 100021, 100031, 100036, 100037, 100038, 100040, 100043, 100045]
        self.assertEqual(upstream, staged + Counter(('id', str(action)) for action in changed))

    def test_retail_gate_owners(self):
        from tools.audit_m13_level_owners import MixArchive, chunks, level_records
        path = ROOT / 'retail-pc/Data/M10.mix'
        if not path.is_file():
            self.skipTest('M10 retail level unavailable')
        level = level_records(chunks(MixArchive(path).read_binary('m10.ldd')))
        gates = [(r['owner']['instance_id'], r['parameters'])
                 for r in level['script_records'] if r['name'] == 'M10_Gate_Check']
        self.assertCountEqual(gates, [(1100166, '1005,1286010,1286011'),
                                      (1100169, '1007,1286007,1286006'),
                                      (2017706, '1006,1286008,0'),
                                      (1100170, '0,0,1286009')])

    def test_distinct_gate_consoles(self):
        boundary = (ROOT / 'port/platform/a31_gameplay_boundary.cpp').read_text()
        query = '\n'.join(function(boundary, name) for name in (
            'static bool Primary_Objective_Has_Status(',
            'bool A31_Interactive_Has_Completed_Primary_Objective('))
        gate = script_body(self.source, 'M10_Gate_Check')
        source = r"""
#include <algorithm>
#include <cassert>
#include <cstring>
#include <cstdlib>
#include "a31_mission_completion_latch.h"
struct Objective { int ID, Type, Status; };
struct ObjectiveManager {
    enum { TYPE_PRIMARY=1, STATUS_ACCOMPLISHED=1 };
    static Objective *list[4];
    static int Get_Objective_Count() { return 4; }
    static const Objective *Get_Objective(int i) { return list[i]; }
};
Objective *ObjectiveManager::list[4]={};
A31MissionCompletionLatch g_mission_completion_latch;
bool g_mission_completion_observation_active=true;
// QUERY
enum ActionCompleteReason { ended, interrupted, ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT };
struct GameObject { int objective; } controller, star, consoles[]={{1005},{1007},{1006}};
#define STAR (&star)
#define DECLARE_SCRIPT(name, params) struct name : Params
#define REGISTER_VARIABLES() void Register()
#define SAVE_VARIABLE(value, id) ((void)0)
struct Params {
    int objective;
    int Get_Int_Parameter(const char *name) {
        return !strcmp(name, "Objective") ? objective : !strcmp(name, "Gate1") ? 1 : 2;
    }
};
struct Engine {
    int mode, animations, joins, selected, attempts[20], credits[3];
    bool key;
    GameObject *monitor;
    bool Has_Key(GameObject *who, int id) { assert(who==STAR && id==1); return key; }
    GameObject *Find_Object(int id) { assert(id==1100154); return &controller; }
    void Static_Anim_Phys_Goto_Last_Frame(int id, void*) { assert(id==1+animations%2); ++animations; }
    int Create_Conversation(const char *name, int priority, int, bool) {
        assert(priority==99 && !strncmp(name,"M10CON",6));
        selected=std::atoi(name+6);
        assert(selected==2 || selected==8 || selected==17);
        ++attempts[selected];
        joins=0;
        monitor=nullptr;
        return mode==2 ? -1 : selected;
    }
    void Join_Conversation(GameObject *who, int id) {
        assert(id==selected || (id<0 && selected==2));
        assert(who==(joins ? STAR : nullptr));
        ++joins;
    }
    void Monitor_Conversation(GameObject *obj, int) {
        assert(selected==2 && obj==consoles);
        monitor=obj;
    }
    void Start_Conversation(int id, int action);
    void Send_Custom_Event(GameObject *obj, GameObject *to, int id, int param) {
        int n=int(obj-consoles);
        assert(to==&controller && id==consoles[n].objective && param==1);
        assert(++credits[n]==1);
        ObjectiveManager::list[n]->Status=1;
    }
} engine, *Commands=&engine;
// GATE
M10_Gate_Check gates[3];
void Engine::Start_Conversation(int id, int action) {
    assert(action==100000+selected && joins==(selected==17 ? 2 : 1));
    if (id<0) { assert(selected==2); return; }
    assert(id==selected && (monitor!=nullptr)==(id==2));
    if (monitor && mode==1) gates[0].Action_Complete(monitor,action,interrupted);
}
int main() {
    int order[]={0,1,2};
    do {
        for (int mode : {0,1,2}) {
            engine=Engine{};
            engine.mode=mode;
            Objective state[]={{1005,1,0},{1007,1,0},{1006,1,0}};
            for (int i=0;i<3;i++) {
                ObjectiveManager::list[i]=&state[i];
                gates[i].objective=state[i].ID;
                gates[i].Created(consoles+i);
                gates[i].Poked(consoles+i,STAR);
            }
            assert(engine.animations==0);
            engine.key=true;
            for (int i : order) {
                // Old saves can contain local flags from a different terminal.
                gates[i].first=!state[0].Status;
                gates[i].second=!state[1].Status;
                gates[i].Poked(consoles+i,STAR);
                gates[i].Poked(consoles+i,STAR);
                if (!i && !mode) assert(!engine.credits[0]);
                else assert(engine.credits[i]==1);
                int action=i==0 ? 100002 : i==1 ? 100008 : 100017;
                gates[i].Action_Complete(consoles+i,action,ended);
                gates[i].Action_Complete(consoles+i,action,interrupted);
                assert(engine.credits[i]==1);
            }
            M10_Gate_Check side{};
            side.Created(&controller);
            side.Poked(&controller,STAR);
            assert(engine.animations==8 && engine.attempts[2]==1);
            assert(engine.attempts[8]==(order[0]==0 && order[1]==1));
            assert(engine.attempts[17]==(order[2]==2));
            std::fill_n(ObjectiveManager::list,4,nullptr);
        }
    } while (std::next_permutation(order,order+3));
    Objective test={1005,1,1};
    ObjectiveManager::list[3]=&test;
    auto complete=[] {return A31_Interactive_Has_Completed_Primary_Objective(1005);};
    assert(complete() && !A31_Interactive_Has_Completed_Primary_Objective(1006));
    for (int s : {0,2,3}) { test.Status=s; assert(!complete()); }
    test={1005,2,1}; assert(!complete());
    test.Type=1;
    g_mission_completion_observation_active=false; assert(!complete());
    g_mission_completion_observation_active=true;
    g_mission_completion_latch.Star_Killed(); assert(!complete());
    g_mission_completion_latch.Reset();
    g_mission_completion_latch.Mission_Complete(true); assert(!complete());
}
""".replace('// QUERY', query).replace('// GATE', gate)
        with tempfile.TemporaryDirectory() as work:
            exe = Path(work) / 'gates'
            subprocess.run(['c++', '-std=c++17', '-I', ROOT / 'port/platform',
                            '-O1', '-g', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', '-no-pie', '-x', 'c++', '-', '-o', exe],
                           input=source, text=True, check=True)
            subprocess.run([exe], check=True, timeout=15)

    def test_patch_registered_once_after_existing_m10_patches(self):
        stage = STAGE.read_text()
        self.assertEqual(stage.count(PATCH), 1)
        self.assertTrue((ROOT / 'port/patches' / PATCH).is_file())
        for earlier in ('scripts-a35-apache-controller-bounds.patch',
                        'scripts-a36-m10-gate-check-save-flags.patch',
                        'scripts-a36-m10-stealth-attack-loc-bounds.patch'):
            self.assertLess(stage.index(earlier), stage.index(PATCH))
        patch = (ROOT / 'port/patches' / PATCH).read_text()
        self.assertEqual(re.findall(r'^\+\+\+ (\S+)', patch, re.M), ['b/Mission10.cpp'])


if __name__ == '__main__':
    unittest.main()
