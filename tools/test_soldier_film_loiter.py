"""A soldier who is carried by a film keeps the film's clip: an idle movement in its place shows him gliding."""
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
COMBAT = ROOT / 'staging/combat'

# The original state logic runs with a body, clips and settings that only hold what it asks for.
ENGINE = r'''
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <strings.h>
#include <vector>
#define WWPROFILE(name) ((void)0)
#define Debug_Say(text) ((void)0)
#define SET_REF_OWNER(object) ((void)0)
#define REF_PTR_RELEASE(object) ((void)0)
#define IS_SOLOPLAY true
#define stricmp strcasecmp
#define strnicmp strncasecmp
struct Vector3 {
	float v[3] = {0, 0, 0};
	Vector3() {}
	Vector3(float x, float y, float z) : v{x, y, z} {}
	float &operator[](int i) { return v[i]; }
	Vector3 &operator/=(float by) { for (float &x : v) x /= by; return *this; }
	float Length() const { return sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
};
struct Matrix3D { Vector3 Inverse_Rotate_Vector(const Vector3 &v) const { return v; } };
struct WWMath {
	static float Fabs(float x) { return fabsf(x); }
	static float Clamp(float x, float low, float high) { return x < low ? low : x > high ? high : x; }
};
float frame_seconds = 0;
struct TimeManager { static float Get_Frame_Seconds() { return frame_seconds; } };
int draws = 0;
unsigned seed = 1;
struct Random {
	float Get_Float(float max) { ++draws; seed = seed * 1103515245U + 12345U; return max * ((seed >> 16) & 0x7fff) / 32767.0f; }
	int Get_Int(int max) { ++draws; seed = seed * 1103515245U + 12345U; return (seed >> 16) %% max; }
} FreeRandom;
struct HAnimClass {
	std::string name; int frames; float rate;
	const char *Get_Name() const { return name.c_str(); }
	int Get_Num_Frames() const { return frames; }
	float Get_Frame_Rate() const { return rate; }
	void Add_Ref() {}
	void Release_Ref() {}
};
std::map<std::string, HAnimClass> clips = {
	{"S_A_HUMAN.H_A_WALK", {"S_A_HUMAN.H_A_WALK", 424, 10}}, {"S_A_HUMAN.H_A_STAND", {"S_A_HUMAN.H_A_STAND", 31, 15}},
	{"S_A_HUMAN.H_A_RUN", {"S_A_HUMAN.H_A_RUN", 21, 30}}, {"S_A_HUMAN.H_A_BRUSH", {"S_A_HUMAN.H_A_BRUSH", 61, 30}},
	{"S_A_HUMAN.H_A_STRETCH", {"S_A_HUMAN.H_A_STRETCH", 91, 30}},
	{"S_A_HUMAN.H_A_LANDS", {"S_A_HUMAN.H_A_LANDS", 11, 30}}, {"S_A_HUMAN.H_A_WOUND", {"S_A_HUMAN.H_A_WOUND", 21, 30}}};
struct WW3DAssetManager {
	static WW3DAssetManager *Get_Instance() { static WW3DAssetManager one; return &one; }
	HAnimClass *Get_HAnim(const char *name) { auto found = clips.find(name); return found == clips.end() ? NULL : &found->second; }
};
struct StringClass : std::string {
	StringClass(bool) {}
	StringClass(const char *text, bool) : std::string(text) {}
	StringClass &operator=(const char *text) { assign(text); return *this; }
	bool Is_Empty() const { return empty(); }
	int Get_Length() const { return size(); }
	void Erase(int from, int count) { erase(from, count); }
	void Format(const char *with, char skeleton, const char *name) { char text[80]; snprintf(text, sizeof(text), with, skeleton, name); assign(text); }
	operator const char *() const { return c_str(); }
};
void Strip_Path_From_Filename(StringClass &to, const StringClass &from) { to = from.c_str() + from.rfind('\\') + 1; }
struct RenderObjClass;
struct ChunkSaveClass; struct ChunkLoadClass; struct AnimationDataList;
typedef enum { ANIM_MODE_ONCE, ANIM_MODE_LOOP, ANIM_MODE_STOP, ANIM_MODE_TARGET } AnimMode;
%(channel_class)s
AnimChannelClass::AnimChannelClass(void) : Animation(NULL), Frame(0), NumFrames(0), TargetFrame(0), Mode(ANIM_MODE_ONCE) {}
AnimChannelClass::~AnimChannelClass(void) {}
bool AnimChannelClass::Save(ChunkSaveClass &) { return true; }
bool AnimChannelClass::Load(ChunkLoadClass &) { return true; }
%(channel)s
struct HumanAnimControlClass {
	AnimChannelClass shown; float scale = 1; char Skeleton = 'A';
	char Get_Skeleton() { return Skeleton; }
	void Build_Skeleton_Anim_Name(StringClass &new_name, const char *name);
	void Set_Animation(const char *name, float = 0) { StringClass clip(true); Build_Skeleton_Anim_Name(clip, name); shown.Set_Animation(clip); }
	void Set_Mode(AnimMode mode, float frame = -1) { shown.Set_Mode(mode, frame); }
	void Update(float seconds) { shown.Update(seconds * scale); }
	bool Is_Complete() { return shown.Is_Complete(); }
	void Set_Anim_Speed_Scale(float by) { scale = by; }
	float Get_Anim_Speed_Scale() { return scale; }
	AnimMode Get_Mode() { return shown.Get_Mode(); }
	const char *Get_Animation_Name() { return shown.Get_Animation_Name(); }
};
%(clip_name)s
enum { BULLET_ONLY_COLLISION_GROUP, TERRAIN_ONLY_COLLISION_GROUP, SOLDIER_COLLISION_GROUP };
struct TransitionEffectClass;
struct HumanPhysClass {
	bool ground = true; Vector3 moved;
	void Enable_User_Control(bool) {}
	void Set_Collision_Group(int) {}
	void Set_Immovable(bool) {}
	void Add_Effect_To_Me(TransitionEffectClass *) {}
	bool Is_In_Contact() { return ground; }
	void Get_Animation_Move(Vector3 *move) { *move = moved; }
	void Reset_Animation_Move() { moved = Vector3(); }
	Matrix3D Get_Transform() { return Matrix3D(); }
};
struct CombatMaterialEffectManager { static TransitionEffectClass *Get_Death_Effect() { return NULL; } };
struct CombatManager { static bool I_Am_Server() { return false; } };
struct HumanLoiterGlobalSettingsDef {
	std::vector<const char *> LoiterAnimList = {"always\\\\animations\\\\H_A_BRUSH.W3D", "always\\\\animations\\\\H_A_STRETCH.W3D"};
	float Get_Activation_Delay() { return 15; }
	const char *Pick_Animation() { return LoiterAnimList[FreeRandom.Get_Int(LoiterAnimList.size())]; }
	static HumanLoiterGlobalSettingsDef *Get_Default_Loiters() { static HumanLoiterGlobalSettingsDef one; return &one; }
};
enum { WEAPON_HOLD_STYLE_HANDGUN, WEAPON_HOLD_STYLE_C4, WEAPON_HOLD_STYLE_BEACON, WEAPON_HOLD_STYLE_HANDS_DOWN, WEAPON_HOLD_STYLE_AT_CHEST };
struct HumanStateClass {
%(enums)s
	bool StateLocked = false; HumanStateType State = UPRIGHT; float StateTimer = 0; int StateFlags = 0, SubState = 0;
	int WeaponHoldStyle = 0; float WeaponHoldTimer = 0; bool NetworkMovementLoiters = true, LoitersAllowed = true;
	float LoiterDelay = 0; bool WeaponFired = false;
	HumanPhysClass body, *HumanPhys = &body; HumanAnimControlClass control, *AnimControl = &control;
	HumanLoiterGlobalSettingsDef *HumanLoiterCollection = NULL;
%(members)s
	HumanStateType Get_State() { return State; }
	int Get_Sub_State() { return SubState; }
	void Set_Sub_State(int to) { SubState = to; Update_Animation(); }
	bool Get_State_Flag(int) { return false; }
	const char *Get_State_Name() { return ""; }
	void Begin_Jump() { Set_State(AIRBORNE, 0); }
	void Complete_Jump() { Set_State(LAND, 0); }
	// The table of clips is not needed: a locked soldier keeps his, others stand, run, land or are hit.
	void Update_Animation()
	{
		if (StateLocked) return;
%(kept)s
		if (State == LAND || State == WOUNDED) {
			const char *clip = State == LAND ? "S_A_HUMAN.H_A_LANDS" : "S_A_HUMAN.H_A_WOUND";
%(land)s
			AnimControl->Set_Animation(clip);
			AnimControl->Set_Mode(ANIM_MODE_ONCE);
		} else if (State == UPRIGHT || State == AIRBORNE) {
			AnimControl->Set_Animation(SubState ? "S_A_HUMAN.H_A_RUN" : "S_A_HUMAN.H_A_STAND");
			AnimControl->Set_Mode(ANIM_MODE_LOOP);
		}
	}
	void Set_State(HumanStateType state, int sub_state = 0);
	bool Is_State_Interruptable(void); bool Is_Sub_State_Adjustable(void);
	void Start_Scripted_Animation(const char *anim_name, bool blend, bool looping);
	void Reset_Loiter_Delay(void); void Update_State(void); void Post_Think(void);
};
#define MOVING_THRESHHOLD 0.2
#define WALKING_THRESHHOLD 3.21f
%(state)s
template <class State> auto Carry(State &human, bool carried, int) -> decltype(human.Set_Carried(carried), void()) { human.Set_Carried(carried); }
template <class State> void Carry(State &, bool, long) {}
// A saved game holds the state and the clip on show, not the unseen one.
template <class State> auto Reload(State &human, int) -> decltype(human.FilmClipKept, void()) { human.FilmClipKept = false; human.Unseen.Set_Animation((const char *)NULL); }
template <class State> void Reload(State &, long) {}
// One frame as in SoldierGameObj::Think and Post_Think.
void Frame(HumanStateClass &human, bool carried, float seconds)
{
	frame_seconds = seconds;
	Carry(human, carried, 0);
	human.Update_State();
	human.Post_Think();
	human.AnimControl->Update(seconds);
}
const char *Shown(HumanStateClass &human) { return human.control.shown.Get_Animation_Name(); }
int main(int, char **arguments)
{
	const std::string run = arguments[1];
	const float steps[] = {0.016f, 0.033f, 0.05f, 0.017f, 0.041f};
	seed = atoi(arguments[2]);
	HumanStateClass human;
	human.Set_Loiters(run != "never");
	if (seed %% 2) human.control.Skeleton = 'B';		// a film can use other models
	human.Start_Scripted_Animation("S_A_HUMAN.H_A_WALK", false, run == "looping" || run == "let_go_later" || run == "saved");
	bool carried = run != "level", hit = false, saved = false;
	std::string other, seen; int loiters = 0, last = -1, locked = -1; float at = 0, end = 37, began = 1000, over = 1000;
	for (int frame = 0; at < end; ++frame) {
		const float seconds = steps[(frame + seed) %% 5];
		// A dip in the ground under the way of the bone: he falls for a moment, and the clip's state is gone.
		// The same once more after the idle movement.
		const bool dip = (at > 5 && at < 5.2f) || (run == "dip" && at > over + 1 && at < over + 1.2f);
		human.body.ground = !dip;
		if (dip) human.body.moved = Vector3(0, 0, -0.02f);
		if (run == "hit" && !hit && at > over + 1) { hit = true; human.Set_State(HumanStateClass::WOUNDED); }
		if (run == "saved" && !saved && at > began + 0.5f) { saved = true; Reload(human, 0); }
		if (run == "let_go" && at > began + 0.5f) carried = false;
		if (run == "let_go_later" && at > over + 1) carried = false;
		if (run == "pushed" && human.State == HumanStateClass::LOITER) human.body.moved = Vector3(0.05f, 0, 0);
		Frame(human, carried, seconds);
		at += seconds;
		if (human.State == HumanStateClass::LOITER && last != HumanStateClass::LOITER) {
			++loiters;
			began = at;
			end = at + 11;		// the next one is due 12 seconds later at the earliest
		}
		if (last == HumanStateClass::LOITER && human.State != last) over = at;
		if (!carried) { char now[60]; snprintf(now, sizeof(now), "%%s@%%.1f ", Shown(human), human.control.shown.Get_Frame()); seen += now; }
		if (strcasecmp(Shown(human), "S_A_HUMAN.H_A_WALK") && other.empty()) other = Shown(human);
		if (last != human.State || locked != human.StateLocked) printf("%%d:%%d:%%d:%%d ", frame, int(human.State), human.StateLocked, draws);
		last = human.State;
		locked = human.StateLocked;
	}
	printf("end:%%d\nloiters=%%d other=%%s frame=%%.0f due=%%.0f locked=%%d state=%%d\n", draws, loiters, other.empty() ? "-" : other.c_str(), human.control.shown.Get_Frame(), at * 10, human.StateLocked, int(human.State));
	human.Start_Scripted_Animation("S_A_HUMAN.H_A_RUN", false, false);
	Frame(human, carried, 0.033f);
	printf("%%s %%d\n%%s-\n", Shown(human), human.State == HumanStateClass::ANIMATION, seen.c_str());
}
'''


def function(source, name):
    start = re.search(r'^[^\n;/]*\b' + re.escape(name) + r'\s*\([^;{]*\)\s*\n\{', source, re.M).start()
    end = source.index('\n}', start) + 2
    while source.count('\n#if', start, end) > source.count('\n#endif', start, end):   # an inactive block closes it too
        end = source.index('\n}', end) + 2
    return source[start:end] + '\n'


def read(name):
    return (COMBAT / name).read_text(encoding='latin-1').replace('\r', '')


def build(folder, state_source, header):
    channel = read('animcontrol.cpp')
    channel_header = read('animcontrol.h')
    start = channel_header.index('class	AnimChannelClass {')
    enums = header.index('	typedef enum {\n		// Interruptable states')
    members = '\n'.join(line for line in header.split('\n') if re.search(r'\b(Set_Unseen|Set_Carried|Unseen|FilmClipKept|Carried)\b', line))
    vita = 'Set_Unseen' in state_source
    kept = state_source.index('	if ( FilmClipKept && State != LOITER ) {') if vita else 0
    code = ENGINE % {
        'kept': state_source[kept:state_source.index('\n	}\n', kept) + 3] if vita else '',
        'land': 'if (FilmClipKept) { Set_Unseen(clip); return; }' if vita else '',
        'channel_class': channel_header[start:channel_header.index('\n};', start) + 3],
        'channel': function(channel, 'AnimChannelClass::Set_Animation') + function(channel, 'AnimChannelClass::Set_Mode') + function(channel, 'AnimChannelClass::Update'),
        'clip_name': function(channel, 'HumanAnimControlClass::Build_Skeleton_Anim_Name'),
        'enums': header[enums:header.index('} HumanSubStateType;', enums)] + '} HumanSubStateType;',
        'members': members + '\n	void Set_Loiters(bool allowed) { LoitersAllowed = allowed; }',
        'state': ''.join(function(state_source, 'HumanStateClass::' + name) for name in (
            'Set_State', 'Is_State_Interruptable', 'Is_Sub_State_Adjustable', 'Start_Scripted_Animation',
            'Reset_Loiter_Delay', 'Update_State', 'Post_Think') + (('Set_Unseen', 'Set_Carried') if vita else ()))
            + ('' if vita else 'void HumanStateClass::Set_Unseen(const char *) {}\nvoid HumanStateClass::Set_Carried(bool) {}\n'),
    }
    (folder / 'case.cpp').write_text(code)
    subprocess.run(['g++', '-std=c++17', '-O1', '-w', folder / 'case.cpp', '-o', folder / 'case'], check=True, stderr=subprocess.DEVNULL)
    return folder / 'case'


class FilmLoiterTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.folder = tempfile.TemporaryDirectory()
        folder = Path(cls.folder.name)
        original = ROOT / 'upstream/CnC_Renegade/Code/Combat/humanstate.cpp'
        for name, source in (('ours', read('humanstate.cpp')), ('original', original.read_text(encoding='latin-1').replace('\r', ''))):
            (folder / name).mkdir()
            build(folder / name, source, read('humanstate.h'))

    @classmethod
    def tearDownClass(cls):
        cls.folder.cleanup()

    def play(self, which, run, seed):
        done = subprocess.run([Path(self.folder.name) / which / 'case', run, str(seed)], capture_output=True, text=True, timeout=30)
        self.assertEqual(done.returncode, 0, done.stderr[-1500:])
        states, picture, after, seen = done.stdout.strip().split('\n')
        return states, dict(word.split('=') for word in picture.split()), after, seen

    def test_a_film_goes_on_showing_its_clip_when_an_idle_movement_is_due(self):
        for seed in range(1, 9):
            _, original, _, _ = self.play('original', 'film', seed)
            # The fault this is about; without such a clip for his skeleton he stands at once.
            self.assertRegex(original['other'], '_STAND$' if seed % 2 else '_(BRUSH|STRETCH)$')
            _, ours, after, _ = self.play('ours', 'film', seed)
            self.assertEqual(ours['other'], '-', seed)
            self.assertAlmostEqual(int(ours['frame']), int(ours['due']), delta=2)   # and in the film's time
            self.assertEqual(after, 'S_A_HUMAN.H_A_RUN 1')

    def test_states_and_random_numbers_stay_those_of_the_original(self):
        for run in ('film', 'looping', 'pushed', 'never', 'level', 'dip', 'hit', 'let_go', 'let_go_later'):
            for seed in range(1, 9):
                original, ours = self.play('original', run, seed), self.play('ours', run, seed)
                self.assertEqual(ours[0], original[0], (run, seed))
                self.assertEqual(ours[1]['loiters'], original[1]['loiters'])
                self.assertEqual(ours[1]['loiters'] == '0', run == 'never')

    def test_let_go_by_the_film_he_shows_what_the_original_shows(self):
        for run in ('let_go', 'let_go_later'):
            for seed in range(1, 9):
                original, ours = self.play('original', run, seed), self.play('ours', run, seed)
                self.assertGreater(len(ours[3].split()), 50)
                # Where in its loop the standing clip is does not matter, an idle movement goes on at its place.
                shown = [re.sub(r'(?<=_STAND)@\S+', '', played[3]) for played in (original, ours)]
                self.assertEqual(shown[1], shown[0], (run, seed))

    def test_a_game_saved_during_an_unseen_movement_goes_on(self):
        for seed in range(1, 9):
            _, ours, _, _ = self.play('ours', 'saved', seed)
            self.assertEqual((ours['locked'], ours['state']), ('0', '0'), seed)   # upright again

    def test_a_dip_in_the_ground_leaves_the_clip_and_a_hit_shows(self):
        for seed in range(1, 9):
            self.assertEqual(self.play('ours', 'dip', seed)[1]['other'], '-')
            self.assertRegex(self.play('ours', 'hit', seed)[1]['other'], '_WOUND$')

    def test_a_soldier_on_his_own_feet_still_shows_his_idle_movement(self):
        for seed in range(1, 5):
            self.assertEqual(self.play('ours', 'level', seed), self.play('original', 'level', seed))

    def test_the_soldier_tells_his_state_logic_what_carries_him(self):
        think = function(read('soldier.cpp'), 'SoldierGameObj::Think')
        self.assertLess(think.index('HumanState.Set_Carried( Is_Attached_To_An_Object() );'), think.index('HumanState.Update_State();'))


if __name__ == '__main__':
    unittest.main()
