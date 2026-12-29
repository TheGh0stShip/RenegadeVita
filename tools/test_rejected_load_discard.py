"""F4: a rejected load must not leave remapped-but-unlinked post-load state.

Runs the real staged SaveLoadSystemClass/PointerRemapClass/ChunkIO and
ReferencerClass code under host ASan/UBSan with an injected rejection after the
pointer remap, and checks the discard hook overrides in the staged sources.
"""
from contextlib import nullcontext
from pathlib import Path
import os
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'staging'

SHIM = '''#pragma once
#include "reflist.h"
class ScriptableGameObj : public ReferenceableClass<ScriptableGameObj> {
public:
	ScriptableGameObj() : ReferenceableClass<ScriptableGameObj>(this) {}
};
'''


def body(text, signature):
    start = text.index(signature)
    open_brace = text.index('{', start)
    depth = 0
    for index in range(open_brace, len(text)):
        if text[index] == '{':
            depth += 1
        elif text[index] == '}':
            depth -= 1
            if depth == 0:
                return text[open_brace:index + 1]
    raise AssertionError(signature)


def read(relative):
    return (STAGE / relative).read_text(encoding='latin-1')


class RejectedLoadDiscardContract(unittest.TestCase):
    def test_discard_calls_hook_before_clearing_registration(self):
        discard = body(read('wwsaveload/saveload.cpp'),
                       'void SaveLoadSystemClass::Discard_Post_Load_Callbacks')
        self.assertLess(discard.index('obj->On_Post_Load_Discarded();'),
                        discard.index('obj->Set_Post_Load_Registered(false);'))
        self.assertNotIn('On_Post_Load()', discard)
        self.assertIn('virtual void						On_Post_Load_Discarded (void)				{ }',
                      read('wwsaveload/postloadable.h'))

    def test_referencer_drops_unlinked_target(self):
        hook = body(read('combat/reflist.cpp'), 'void	ReferencerClass::On_Post_Load_Discarded')
        self.assertIn('ReferenceTarget = NULL;', hook)
        self.assertIn('TargetReferencerListNext = NULL;', hook)
        self.assertNotIn('->', hook)  # must not dereference a possibly freed target

    def test_scriptable_purges_null_observers_only(self):
        text = read('combat/scriptablegameobj.cpp')
        hook = body(text, 'void ScriptableGameObj::On_Post_Load_Discarded')
        self.assertIn('BaseGameObj::On_Post_Load_Discarded();', hook)
        self.assertIn('observer_list[ index ] == NULL', hook)
        for forbidden in ('ObserverCreatedPending', 'Start_Observers', 'Attach', 'Detach'):
            self.assertNotIn(forbidden, hook)
        self.assertIn('observer->Detach( this );', body(text, 'void ScriptableGameObj::Remove_Observer'))

    def test_moveable_drops_unlinked_carrier(self):
        text = read('wwphys/movephys.cpp')
        hook = body(text, 'void MoveablePhysClass::On_Post_Load_Discarded')
        self.assertIn('DynamicPhysClass::On_Post_Load_Discarded();', hook)
        self.assertIn('Carrier = NULL;', hook)
        self.assertNotIn('Link_To_Carrier', hook)
        self.assertIn('Link_To_Carrier(NULL);', body(text, 'MoveablePhysClass::~MoveablePhysClass(void)'))

    def test_every_override_is_declared(self):
        for header, pattern in (('combat/reflist.h', r'virtual void\s+On_Post_Load_Discarded\(void\);'),
                                ('combat/scriptablegameobj.h', r'virtual\s+void\s+On_Post_Load_Discarded\( void \);'),
                                ('wwphys/movephys.h', r'virtual void\s+On_Post_Load_Discarded \(void\);')):
            self.assertRegex(read(header), pattern, header)
        overrides = set()
        for path in STAGE.rglob('*.cpp'):
            for match in re.finditer(r'(\w+)::On_Post_Load_Discarded\s*\(', path.read_text(encoding='latin-1')):
                overrides.add(match.group(1))
        self.assertTrue({'ReferencerClass', 'ScriptableGameObj', 'MoveablePhysClass'} <= overrides, overrides)


REFUSED = r'''
#undef NDEBUG
#include <cassert>
#include <vector>
struct ScriptableGameObj;
struct GameObjObserverClass { int destroyed = 0; void Destroyed(ScriptableGameObj *) { ++destroyed; } };
struct GameObjObserverList : std::vector<GameObjObserverClass *> {
	int Count() const { return int(size()); }
	void Delete(int index) { erase(begin() + index); }
};
struct BaseGameObj {
	bool pending = false;
	bool Is_Delete_Pending() { return pending; }
	void Set_Delete_Pending() { pending = true; }
	void On_Post_Load_Discarded() {}
};
struct CombatManager {
	static bool Are_Observers_Active() { return true; }
	static void Star_Killed() {}
};
#define COMBAT_STAR nullptr
struct ScriptableGameObj : BaseGameObj {
	bool LoadRefused = false;
	GameObjObserverList Observers;
	const GameObjObserverList &Get_Observers() { return Observers; }
	void Set_Delete_Pending() SET_DELETE_PENDING
	void On_Post_Load_Discarded() DISCARDED
};
int main()
{
	GameObjObserverClass played, refused;
	ScriptableGameObj object, partial;
	object.Observers.push_back(&played);
	partial.Observers.push_back(nullptr);
	partial.Observers.push_back(&refused);
	partial.On_Post_Load_Discarded();
	for (ScriptableGameObj *each : { &object, &partial }) {
		each->Set_Delete_Pending();
		each->Set_Delete_Pending();
		assert(each->pending);
	}
	// A level that was played tells its scripts once, a refused one never.
	assert(played.destroyed == 1);
	assert(refused.destroyed == 0 && partial.Observers.Count() == 1);
	return 0;
}
'''


class RejectedLoadScripts(unittest.TestCase):
    def test_clearing_a_refused_level_is_no_event_for_scripts(self):
        text = read('combat/scriptablegameobj.cpp').replace('\r\n', '\n')
        program = REFUSED.replace('SET_DELETE_PENDING', body(text, 'void	ScriptableGameObj::Set_Delete_Pending')) \
                         .replace('DISCARDED', body(text, 'void ScriptableGameObj::On_Post_Load_Discarded'))
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / 'refused.cpp'
            source.write_text(program)
            subprocess.run(['c++', '-std=c++17', '-g', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', str(source), '-o', str(source.with_suffix(''))], check=True)
            subprocess.run([str(source.with_suffix(''))], check=True, timeout=20)
        self.assertRegex(text, r'LoadRefused\( false \)')


class RejectedLoadNotice(unittest.TestCase):
    def test_save_path_does_not_require_a_readable_header(self):
        source = (ROOT / 'port/platform/a4_frontend_lifecycle_boundary.cpp').read_text()
        predicate = body(source, 'bool A4_Frontend_Is_Save_Path(')
        program = r'''
#include <cassert>
#include <cstring>
#include <strings.h>
#define stricmp strcasecmp
#define strnicmp strncasecmp
struct { char tutorial_map[96]; } g_frontend_trace;
bool IsSave(const char *source)
''' + predicate + r'''
int main() {
    assert(IsSave("save/a.sav"));
    assert(IsSave("SAVE\\QUICKSAVE.SAV"));
    assert(!IsSave(nullptr));
    assert(!IsSave(""));
    assert(!IsSave("M08.mix"));
    assert(!IsSave("save/.sav"));
    assert(!IsSave("save/../a.sav"));
    assert(!IsSave("save/a:s.sav"));
    assert(!IsSave("save/a.sav.bak"));
    char long_path[97];
    memset(long_path, 'a', sizeof(long_path));
    memcpy(long_path, "save/", 5);
    strcpy(long_path + 92, ".sav");
    assert(!IsSave(long_path));
    strcpy(long_path + 91, ".sav");
    assert(IsSave(long_path));
}
'''
        with tempfile.TemporaryDirectory() as folder:
            exe = Path(folder) / 'save-path'
            subprocess.run(['c++', '-std=c++17', '-fsanitize=address,undefined',
                            '-x', 'c++', '-', '-o', str(exe)], input=program, text=True, check=True)
            subprocess.run([exe], check=True, timeout=10)

    def test_early_rejections_and_later_restarts_have_distinct_contexts(self):
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        menu = body(runtime, 'bool Run_Original_Frontend_Intro_And_Menu(')
        self.assertLess(menu.index('A4_Frontend_Is_Save_Path(trace.tutorial_map)'),
                        menu.index('A4_Frontend_Resolve_Single_Player_Archive(trace.tutorial_map'))
        self.assertLess(menu.index('!reload_valid && reload_replay_difficulty < 0'),
                        menu.index('} else if (start_at_main_menu) {'))
        score = body(runtime, 'bool Run_Original_Campaign_Intermission(')
        rejected = score.split('if (defer_local_selection)', 1)[1].split('result.start_exit_requested = true;', 1)[0]
        self.assertIn('!single_player_source && !trace.client_only_selected', rejected)
        self.assertIn('!result.return_to_lan_menu_requested && A4_Frontend_Is_Save_Path(trace.tutorial_map)', rejected)
        self.assertIn('g_refused_save_notice = L"This saved game cannot be loaded.";', rejected)
        run = runtime.split('A31VitaInteractiveResult A31_Vita_Run_Interactive_Runtime(', 1)[1]
        self.assertLess(run.index('g_loading_saved_game = false;'), run.index('"frontend-source-validation"'))
        self.assertLess(run.index('A4_Frontend_Is_Save_Path(load_source)'), run.index('"selected-source"'))
        self.assertLess(run.index('"selected-source"'), run.index('"selected-archive"'))
        active = run.split('g_loading_saved_game = loading_checkpoint;', 1)[1]
        self.assertLess(active.index('g_loading_saved_game = false;'), active.index('if (campaign_restart'))

    def test_the_main_menu_says_why_it_is_there(self):
        runtime = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text('latin1')
        queue = body(runtime, 'void Queue_Local_Load_Failure_Recovery(')
        self.assertIn('if (g_loading_saved_game && !return_to_lan_menu)', queue)
        self.assertIn('L"This saved game is damaged and cannot be loaded."', queue)
        menu = body(runtime, 'bool Run_Original_Frontend_Intro_And_Menu(')
        location = menu.index('} else if (start_at_main_menu) {')
        shown = menu.index('DlgMsgBox::DoDialog(L"Load failed", g_refused_save_notice);')
        self.assertLess(location, menu.index('LOC_MAIN_MENU', location))
        self.assertLess(menu.index('LOC_MAIN_MENU', location), shown)
        self.assertLess(shown, menu.index('g_refused_save_notice = NULL;'))
        # Known before anything of the save is read.
        self.assertLess(runtime.index('g_loading_saved_game = loading_checkpoint;'),
                        runtime.index('CombatManager::Load_Level_Threaded(load_source, false);'))


class RejectedLoadDiscardHost(unittest.TestCase):
    def test_rejected_load_unwinds_under_asan(self):
        retained = os.environ.get('RENEGADE_REJECTED_LOAD_PROBE_DIRECTORY')
        if retained:
            Path(retained).mkdir(parents=True, exist_ok=True)
        with (nullcontext(retained) if retained else tempfile.TemporaryDirectory()) as directory:
            path = Path(directory)
            (path / 'shim').mkdir(exist_ok=True)
            (path / 'shim' / 'scriptablegameobj.h').write_text(SHIM)
            command = ['c++', '-std=c++17', '-O1', '-g', '-fpermissive', '-w', '-DRENEGADE_HOST_ABI_TEST',
                       '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-pthread',
                       '-include', str(ROOT / 'port/compatibility/include/msvc_compat.h'),
                       '-I', str(path / 'shim')]
            for name in ('staging/combat', 'staging/wwsaveload', 'staging/wwlib', 'staging/wwdebug',
                         'staging/wwmath', 'port/compatibility/include', 'port/platform'):
                command += ['-I', str(ROOT / name)]
            command += [str(ROOT / 'tools/host_rejected_load_discard_test.cpp')]
            # reflist.cpp includes "scriptablegameobj.h" by quotes; compile a verbatim
            # copy beside the shim so the quote search finds the shim first.
            (path / 'shim' / 'reflist.cpp').write_bytes((STAGE / 'combat/reflist.cpp').read_bytes())
            command.append(str(path / 'shim' / 'reflist.cpp'))
            for name in ('wwsaveload/saveload.cpp', 'wwsaveload/pointerremap.cpp',
                         'wwsaveload/saveloadsubsystem.cpp',
                         'wwsaveload/persistfactory.cpp', 'wwlib/chunkio.cpp', 'wwlib/ramfile.cpp',
                         'wwlib/slnode.cpp', 'wwlib/systimer.cpp'):
                command.append(str(STAGE / name))
            command += [str(ROOT / 'tools/host_rejected_load_discard_stubs.cpp'), '-o', str(path / 'probe')]
            compiled = subprocess.run(command, capture_output=True, text=True)
            if retained:
                (path / 'compile.log').write_text(compiled.stdout + compiled.stderr)
            self.assertEqual(compiled.returncode, 0, compiled.stderr[-6000:])
            env = dict(os.environ, ASAN_OPTIONS='detect_leaks=0:handle_segv=1')
            result = subprocess.run([str(path / 'probe')], capture_output=True, text=True, env=env)
            if retained:
                (path / 'runtime.log').write_text(result.stdout + result.stderr)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr[-6000:])
            self.assertIn('negative control: unlinked referencer destruction crashed as expected', result.stdout)
            self.assertIn('PASS rejected_load_discard accepted=3 rejected=3 negative_control=crash', result.stdout)


class RejectedLoadBodies(unittest.TestCase):
    """Objects of a refused save may lack a physics body, or point to one that was refused."""

    def test_refused_bodies_live_until_the_scene_is_cleared(self):
        loader = (ROOT / 'staging/wwphys/pscene_saveload.cpp').read_text('latin1')
        load = loader[loader.index('bool PhysicsSceneClass::Load_Dynamic_Objects'):]
        keep = load.index('else RejectedObjList.Add(obj);')
        self.assertLess(load.index('if (object_loaded) Internal_Add_Dynamic_Object(obj);'), keep)
        self.assertLess(load.index('obj->Peek_Model() != NULL'), load.index('DynamicCullingSystem->Add_Object(obj)'))
        self.assertLess(keep, load.index('obj->Release_Ref();', keep))
        scene = (ROOT / 'staging/wwphys/pscene.cpp').read_text('latin1')
        clear = scene[scene.index('void PhysicsSceneClass::Remove_All(void)'):]
        self.assertIn('RejectedObjList.Reset_List();', clear[:clear.index('\n}')])

    def test_refused_objects_stay_while_the_loader_knows_them(self):
        bag = body(read('combat/weaponbag.cpp'), 'WeaponBagClass::Load')
        self.assertIn('if (!weapon->Load(cload)) loaded = false;', bag)
        self.assertNotIn('delete', bag)
        paths = body(read('wwphys/pathmgr.cpp'), 'PathMgrClass::Load (')
        self.assertIn('if (!path_object->Load (cload)) loaded = false;', paths)
        self.assertNotIn('Release_Ref', paths)

    def test_the_most_used_pointers_must_lead_to_their_class(self):
        # Requests that ask for no class: level data, or a target without a kind of its own.
        free = {'m_Waypoints[index]', 'm_EnterPortal', 'm_ExitPortal', 'Observer', 'Carrier', 'script->Get_Owner_Ptr()',
                'PlayerData', 'pointer', 'ArcObjects[index]', 'ThrownObject', 'Mechanism'}
        asked = 0
        for path in sorted([*STAGE.glob('combat/*.cpp'), *STAGE.glob('wwphys/*.cpp')]):
            text = path.read_text('latin1')
            for request in re.finditer(r'^\s*REQUEST_\w*POINTER_REMAP\s*\((?:\s*\([\w ]+\*\*\))?\s*&?(.+?)\s*\);', text, re.M):
                if request[1] in free:
                    continue
                self.assertRegex(text[request.end():request.end() + 80],
                                 r'^\s*SaveLoadSystemClass::Expect_Pointer\( \(void \*\*\)&' + re.escape(request[1]) + ',',
                                 f'{path.name}: {request[1]}')
                asked += 1
        self.assertEqual(asked, 25)
        # And an object is only made by a factory whose class the caller casts to.
        for name in ('wwphys/pscene_saveload.cpp', 'wwphys/phys.cpp', 'combat/soldier.cpp', 'combat/action.cpp'):
            self.assertRegex(read(name), r'Find_Persist_Factory\( ?cload\.Cur_Chunk_ID\(\),\s*(SaveLoadSystemClass::Is_Kind<|\[\])', name)
        self.assertIn('new_obj,CHUNKID);', read('wwsaveload/persistfactory.h'))
        self.assertIn('(CullableClass *)this, Get_Factory().Chunk_ID());', read('wwphys/phys.cpp'))
        self.assertIn('if (!node->Data()->Has_Definition()) loaded = false;', body(read('combat/gameobjmanager.cpp'), 'GameObjManager::Load('))

    def test_a_pointer_that_leads_nowhere_is_harmless_in_play(self):
        for name, function, guard, use in (
                ('combat/vehicledriver.cpp', 'VehicleDriverClass::Drive (void)', 'if (m_GameObj == NULL || m_CurrentPath == NULL) return true;', 'm_CurrentPath->'),
                ('combat/pilot.cpp', 'PilotClass::Think (void)', 'if (m_GameObj == NULL) return true;', 'Process_Hover ();'),
                ('combat/pathaction.cpp', 'PathActionClass::Process (void)', 'if (GameObj == NULL || Path == NULL) Set_Finished ();', 'switch (Type)'),
                ('combat/bullet.cpp', 'BulletClass::On_Post_Load (void)', 'if (Projectile == NULL) {', 'Projectile->Set_Observer(this);'),
                # A seat and its soldier must not keep each other when one side is lost.
                ('combat/soldier.cpp', 'SoldierGameObj::On_Post_Load( void )', '!Vehicle->Contains_Occupant( this ) ) Vehicle = NULL;', '// Hide if in vehicle'),
                ('combat/vehicle.cpp', 'VehicleGameObj::On_Post_Load( void )', 'SeatOccupants[i]->Get_Vehicle() != this ) SeatOccupants[i] = NULL;', 'Create_And_Destroy_Transitions();')):
            text = body(read(name), function)
            self.assertLess(text.index(guard), text.index(use), name)
        vehicle = body(read('combat/vehicle.cpp'), 'VehicleGameObj::On_Post_Load( void )')
        self.assertLess(vehicle.index('SeatOccupants[i] = NULL;'), vehicle.index('OccupiedSeats = Get_Occupant_Count();'))

    def test_unknown_states_and_missing_definitions_are_refused(self):
        weapon = body(read('combat/weapons.cpp'), 'WeaponClass::Load(')
        self.assertIn('if ((unsigned)State > STATE_END_SWITCH) loaded = false;', weapon)
        human = body(read('combat/humanstate.cpp'), 'HumanStateClass::Load(')
        self.assertIn('if ( (unsigned)State > HIGHEST_HUMAN_STATE ) loaded = false;', human)
        self.assertIn('return loaded;', human)
        vehicle = body(read('combat/vehicle.cpp'), 'VehicleGameObj::Load(')
        self.assertLess(vehicle.index('if ( !Has_Definition() )'), vehicle.index('Get_Definition().NumSeats'))
        self.assertIn('if ( Has_Definition() ) Set_Player_Type(', read('combat/building.cpp'))

    def test_damaged_values_do_not_become_an_index_or_a_wild_pointer(self):
        gear = body(read('wwphys/motorvehicle.cpp'), 'bool MotorVehicleClass::Load')
        self.assertIn('if (CurrentGear < 0 || (CurrentGear > 0 && (def == NULL || CurrentGear >= def->GearCount))) loaded = false;', gear)
        vehicle = read('wwphys/vehiclephys.cpp')
        self.assertIn('if (Definition == NULL) loaded = false;', body(vehicle, 'bool VehiclePhysClass::Load'))
        wheels = body(vehicle, 'void VehiclePhysClass::Update_Cached_Model_Parameters')
        self.assertLess(wheels.index('Definition == NULL) return;'), wheels.index('Create_Wheels();'))
        dazzle = body(read('ww3d2/dazzle.cpp'), 'DazzlePersistFactoryClass::Load(')
        self.assertLess(dazzle.index('Get_Type_ID(dazzle_type) < type_count'), dazzle.index('NEW_REF(DazzleRenderObjClass'))
        part = body(read('combat/buildingaggregate.cpp'), 'void BuildingAggregateClass::On_Post_Load(void)')
        self.assertLess(part.index('(unsigned)CurrentState >= BuildingStateClass::STATE_COUNT'), part.index('Set_Current_State('))
        self.assertIn('if ( !HumanState.Has_Human_Phys() ) loaded = false;', body(read('combat/soldier.cpp'), 'SoldierGameObj::Load('))
        self.assertIn('Conversation != NULL && !cload.Has_Error()', body(read('combat/activeconversation.cpp'), 'ActiveConversationClass::Load ('))
        self.assertIn('Is_Kind<SaveLoadSystemClass::KIND_PLAYER_DATA>', read('combat/smartgameobj.cpp'))
        self.assertIn('SaveLoadSystemClass::KIND_PLAYER_DATA);', body(read('commando/player.cpp'), 'cPlayer::Load('))
        self.assertIn('if ( WeaponBag != NULL ) WeaponBag->Restore_Owner();', body(read('combat/armedgameobj.cpp'), 'ArmedGameObj::On_Post_Load('))

    def test_clearing_asks_for_the_body_first(self):
        combat = ROOT / 'staging/combat'
        cinematic = (combat / 'cinematicgameobj.cpp').read_text('latin1')
        end = cinematic[cinematic.index('CinematicGameObj::~CinematicGameObj()'):]
        self.assertLess(end.index('if ( Peek_Physical_Object() != NULL )'), end.index('Remove_From_Dirty_Cull_List'))
        header = (combat / 'physicalgameobj.h').read_text('latin1')
        self.assertIn('Peek_Model( void ) { return PhysObj != NULL ? PhysObj->Peek_Model() : NULL; }', header)
        state = body(read('combat/humanstate.cpp'), 'void	HumanStateClass::Set_State')
        self.assertLess(state.index('if ( HumanPhys == NULL )'), state.index('State = state;'))
        self.assertLess(state.index('if ( HumanPhys == NULL )'), state.index('HumanPhys->'))
        soldier = read('combat/soldier.cpp')
        leave = body(soldier, 'void	SoldierGameObj::Exit_Destroyed_Vehicle')
        self.assertLess(leave.index('if ( Peek_Physical_Object() == NULL )'), leave.index('Peek_Human_Phys()->'))
        burning = body(soldier, 'void	SoldierGameObj::Set_Special_Damage_Mode')
        self.assertLess(burning.index('Peek_Model() != NULL'), burning.index('Peek_Model()->'))


CONVERSATION_HARNESS = r'''
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <initializer_list>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "line %%d: %%s\\n", __LINE__, #x); return 1; } } while (0)
enum ActionCompleteReason { ACTION_COMPLETE_CONVERSATION_ENDED };
static int silenced, ended;
struct SoldierGameObj { void Stop_Current_Speech() { ++silenced; } };
struct PhysicalGameObj {
	SoldierGameObj soldier;
	SoldierGameObj *As_SoldierGameObj() { return &soldier; }
	bool Owns_Conversation(const void *) const { return true; }
};
struct OratorClass { PhysicalGameObj object; PhysicalGameObj *Get_Game_Obj() { return &object; } };
struct ConversationRemarkClass { int Get_Orator_ID() { return 0; } };
struct ConversationClass {
	int remarks;
	int Get_Remark_Count() { return remarks; }
	void Get_Remark_Info(int, ConversationRemarkClass &) {}
};
struct Orators { OratorClass one; int Count() { return 1; } OratorClass *operator[](int) { return &one; } };
static void A35_Campaign_Flight_Conversation_Transition(bool, uint32_t, int32_t, int32_t, int32_t, int, float, int32_t) {}
struct ActiveConversationClass {
	enum { STATE_PLAYING, STATE_FINISHED } State;
	ConversationClass *Conversation;
	int CurrentRemark, ActionID;
	uint32_t DiagnosticInstance;
	float NextRemarkTimer;
	Orators OratorList;
	bool Is_Finished() { return State == STATE_FINISHED; }
	int Get_ID() { return 1; }
	void Stop_Current_Sound() {}
	void Free_Orator_List() {}
	void Notify_Monitors_On_End(ActionCompleteReason) { ++ended; }
	void Stop_Conversation(ActionCompleteReason reason);
};
void ActiveConversationClass::Stop_Conversation(ActionCompleteReason reason)
%s
int main()
{
	// In the middle of a remark of a conversation the game does not know.
	ActiveConversationClass refused = {};
	refused.CurrentRemark = 3;
	refused.Stop_Conversation(ACTION_COMPLETE_CONVERSATION_ENDED);
	CHECK(refused.Is_Finished() && ended == 1 && silenced == 0);
	// The conversation of the next save ends as it always did.
	ConversationClass known = { 4 };
	ActiveConversationClass good = {};
	good.Conversation = &known;
	good.CurrentRemark = 3;
	good.Stop_Conversation(ACTION_COMPLETE_CONVERSATION_ENDED);
	CHECK(good.Is_Finished() && ended == 2 && silenced == 1);
	good.Stop_Conversation(ACTION_COMPLETE_CONVERSATION_ENDED);
	CHECK(ended == 2 && silenced == 1);
	for (int invalid : {-1, 4, 100}) {
		ActiveConversationClass outside = {};
		outside.Conversation = &known; outside.CurrentRemark = invalid;
		outside.Stop_Conversation(ACTION_COMPLETE_CONVERSATION_ENDED);
		CHECK(outside.Is_Finished() && silenced == 1);
	}
	CHECK(ended == 5);
	puts("ended=passed");
	return 0;
}
'''


class RefusedConversation(unittest.TestCase):
    def test_a_conversation_nobody_knows_can_be_ended(self):
        text = (STAGE / 'combat/activeconversation.cpp').read_text('latin1')
        stop = body(text, 'ActiveConversationClass::Stop_Conversation (ActionCompleteReason reason)')
        with tempfile.TemporaryDirectory(prefix='renegade-refused-conversation-') as folder:
            source = Path(folder) / 'ended.cpp'
            source.write_text(CONVERSATION_HARNESS % stop)
            binary = Path(folder) / 'ended'
            subprocess.run(['g++', '-std=c++17', '-g', '-w', '-DRENEGADE_VITA_PORT=1', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', str(source), '-o', str(binary)], check=True)
            run = subprocess.run([str(binary)], capture_output=True, text=True, timeout=60)
            self.assertEqual((run.returncode, run.stdout), (0, 'ended=passed\n'), run.stderr)

if __name__ == '__main__':
    unittest.main()
