#include "campaign_pilot.h"

#if RENEGADE_VITA_DEVELOPMENT_CHECKPOINT || defined(RENEGADE_HOST_ABI_TEST)
#include "campaign_pilot_camera.h"
#include "run_recorder.h"

#include "aabox.h"
#include "building.h"
#include "pathfind.h"
#include "pathfindportal.h"
#include "pathfindsector.h"
#include "persistfactory.h"
#include "wwphysids.h"
#include "buildingaggregate.h"
#include "action.h"
#include "campaign.h"
#include "ccamera.h"
#include "chunkio.h"
#include "colmath.h"
#include "combat.h"
#include "combatchunkid.h"
#include "damage.h"
#include "damageablegameobj.h"
#include "definitionmgr.h"
#include "doors.h"
#include "elevator.h"
#include "explosion.h"
#include "gameobjmanager.h"
#include "gameobjobserver.h"
#include "hudinfo.h"
#include "lineseg.h"
#include "messagewindow.h"
#include "objectives.h"
#include "humanphys.h"
#include "movephys.h"
#include "Path.h"
#include "pathmgr.h"
#include "pathsolve.h"
#include "physcoltest.h"
#include "physicalgameobj.h"
#include "playertype.h"
#include "powerup.h"
#include "pscene.h"
#include "ramfile.h"
#include "renegade_vita_input_contract.h"
#include "scriptzone.h"
#include "soldier.h"
#include "spawn.h"
#include "timemgr.h"
#include "transition.h"
#include "vehicle.h"
#include "weaponbag.h"
#include "weaponmanager.h"
#include "weapons.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <functional>
#include <map>
#include <set>
#include <tuple>
#include <vector>

#if defined(__vita__)
#include "vita_runtime_log.h"
#endif

extern DynamicVectorClass<StringClass> CampaignFlowDescriptions;

namespace {

float Flat(const Vector3 &v) { return sqrtf(v.X * v.X + v.Y * v.Y); }
float Wrap(float a) { return atan2f(sinf(a), cosf(a)); }

Vector3 Where(const ScriptableGameObj *object)
{
	Vector3 position(0, 0, 0);
	object->Get_Position(&position);
	return position;
}

// Scenery made for a scene can have its origin far away from what is drawn.
Vector3 Middle(PhysicalGameObj *object)
{
	PhysClass *phys = object->Peek_Physical_Object();
	if (object->As_SmartGameObj() || !phys || !phys->Peek_Model()) {
		Vector3 middle = object->Get_Bullseye_Position();
		// The last boss of M08 has his bullseye between his feet, where any ledge hides it.
		SoldierGameObj *soldier = object->As_SoldierGameObj();
		if (soldier && !soldier->Get_Vehicle() && middle.Z - Where(object).Z < 0.3f) middle.Z += 1.2f;
		return middle;
	}
	return phys->Peek_Model()->Get_Bounding_Box().Center;
}

float Angle(Vector3 a, Vector3 b)
{
	a.Normalize();
	b.Normalize();
	return acosf(WWMath::Clamp(Vector3::Dot_Product(a, b), -1, 1));
}

Vector3 Speed_Of(PhysicalGameObj *object)
{
	Vector3 speed(0, 0, 0);
	MoveablePhysClass *phys = object->Peek_Physical_Object()->As_MoveablePhysClass();
	if (phys) phys->Get_Velocity(&speed);
	return speed;
}

float Vigour(DamageableGameObj *object)
{
	return object->Get_Defense_Object()->Get_Health() + object->Get_Defense_Object()->Get_Shield_Strength();
}

const char *Preset(ScriptableGameObj *object)
{
	const char *name = object->Get_Definition().Get_Name();
	return name ? name : "";
}

struct Goal {
	char verb[24], target[56], note[48];
	float value, limit;	// limit: seconds before it is reported as blocked
	int line;
	bool skip_pickups;
	bool direct;	// stay on this goal instead of detouring for pickups or combat
	float lane;		// signed offset along the long axis of a wide trigger
};
const int MAX_GOALS = 128;

// ------------------------------------------------------------------ route
int Read_Route(const char *text, Goal *goals)
{
	int count = 0;
	for (int line = 1; text && *text; ++line) {
		const char *end = strchr(text, '\n');
		const size_t length = end ? size_t(end - text) : strlen(text);
		char row[192];
		snprintf(row, sizeof(row), "%.*s", int(std::min(length, sizeof(row) - 1)), text);
		text += length + (end ? 1 : 0);
		row[strcspn(row, "\r")] = 0;
		Goal goal = {};
		goal.line = line;
		goal.limit = 120;
		if (char *hash = strchr(row, '#')) {
			*hash = 0;
			snprintf(goal.note, sizeof(goal.note), "%.47s", hash + 1 + strspn(hash + 1, " "));
		}
		char *rest = NULL;
		for (char *word = strtok_r(row, " \t", &rest); word; word = strtok_r(NULL, " \t", &rest)) {
			const size_t used = strlen(goal.target);
			if (!goal.verb[0]) snprintf(goal.verb, sizeof(goal.verb), "%.23s", word);
			else if (!strncmp(word, "limit=", 6)) goal.limit = float(atof(word + 6));
			else if (!strncmp(word, "value=", 6)) goal.value = float(atof(word + 6));
			else if (!strcmp(word, "no-pickups")) goal.skip_pickups = true;
			else if (!strcmp(word, "direct")) goal.direct = true;
			else if (!strncmp(word, "lane=", 5)) goal.lane = float(atof(word + 5));
			else snprintf(goal.target + used, sizeof(goal.target) - used, "%s%s", used ? " " : "", word);
		}
		if (!goal.verb[0]) continue;
		if (count == MAX_GOALS) return 0;
		goals[count++] = goal;
	}
	return count;
}

// ------------------------------------------------------------------ pilot
class Pilot {
public:
	bool Load(const char *text, const char *mission, bool assisted);
	void Finish(const char *reason);
	void Think();
	void Report(const char *reason);
	void Drop_Path();
	bool Out_Of_Goals() const { return Current >= Goal_Count; }
#if defined(RENEGADE_HOST_ABI_TEST)
	bool Completed[MAX_GOALS] = {};
	unsigned Stop_After_Goal = 0;
	bool Continue_From_Checkpoint(unsigned saved, unsigned through)
	{
		if (Blocked || Assisted || Goal_Open || Out_Of_Goals() || saved != Stop_After_Goal ||
			saved != unsigned(Current + 1) || !Completed[Current] ||
			through <= saved || through > unsigned(Goal_Count)) return false;
		Stop_After_Goal = through;
		++Current;
		return true;
	}
	void Observe_Zone(int zone, int player, float x, float y, float z);
	bool Zone_Entered[MAX_GOALS] = {};
	int Zone_Overlap = -1;
	unsigned Zone_Contacts = 0;
#endif
	bool Blocked = false;
	CampaignPilotPad Pad;

private:
	Goal Goals[MAX_GOALS];
	int Goal_Count = 0, Current = 0;
	char Mission[24] = {};
	bool Assisted = false;		// this session may use help
	bool Aided = true;		// the route may switch it off for a while
	bool Armed = false;
	int Keys_Lent = 0, Keys_Not = 0;	// bit N: key N
	float Restored = 0;		// health and armour put back so far
	int Teleports = 0, Skips = 0, Skipped_In_A_Row = 0;
	float Best_Gap = 1e9f, Best_Gap_Time = 0;	// progress towards the goal
	bool Skip_Goal = false;
	int Goal_Object = 0;		// the object a name was resolved to
	int Objectives_Seen[64] = {};
	int Objective_Count = 0;
	WideStringClass Hint;		// what the screen tells the player
	int Messages_Seen = 0;
	float Step = 0.033f;
	float Now = 0, Goal_Start = 0, Last_Status = -100;
	bool Goal_Open = false;
	bool Escort_Unavailable_Logged = false;
	float Next_Use_Report = 0, Arrived = 0;
	bool Climbed = false;
	int Kept_Alive = 0;		// vehicle that cannot be destroyed while aided
	Vector3 Logged_Action = Vector3(0, 0, 0);
	bool Leave_Ride = false;	// the vehicle does not get through here
	float Last_Health = -1, Next_Hurt_Report = 0;

	SoldierGameObj *Star = NULL;
	VehicleGameObj *Ride = NULL;
	float Ride_Health = 0;
	Vector3 Position;
	float Heading = 0, Pitch = 0;

	// camera calibration: radians per second for a full stick
	float Turn_Rate = 2.5f, Last_Response = 0, Last_Heading = 0;
	float Tilt_Sign = 1, Last_Tilt_Command = 0, Last_Pitch = 0;
	int Tilt_Votes = 0;

	// navigation
	PathSolveClass *Solver = NULL;
	PathClass *Path = NULL;
	Vector3 Path_Goal;
	float Path_Time = -100, Path_Used = -100;
	PathSolveClass *Next_Solver = NULL;	// the way from this goal to the next one
	int Next_For = -1;
	Vector3 Next_Goal;
	int Path_Failures = 0;
	Vector3 Still_Position;
	float Still_Time = 0, Unstick_Until = 0;
	int Unstick_Count = 0;
	Vector3 Sidestep;		// round something the path does not know about
	float Sidestep_Until = 0;
	int Goal_Stuck = 0;
	PathClass::ACTION_ID Path_Action = PathClass::ACTION_NONE;
	float Path_Action_Time = 0;
	float Next_Action_Press = 0;
	int Presses = 0;		// of the action button since the last path action began

	int Target_ID = 0, Victim_ID = 0;	// Victim: what the current goal wants killed
	int Barrier_ID = 0;		// something in the way that can be shot to pieces
	float Barrier_Until = 0;
	int Spot_ID = 0;		// scenery target and the part of it that can be hit from here
	int Spot_Part = 0;
	Vector3 Spot;
	float Target_Seen = -100, Hunt_Pause = -100;
	float Next_Weapon_Press = 0;

	// recovery of a goal that ran out of time
	int Attempt = 0;
	Vector3 Goal_Origin, Detour;
	float Detour_Until = -1;

	void Log(const char *format, ...);
	void Read_World();
	void Look_Along(const Vector3 &direction, bool tracking = false);
	bool Move_Crosshair(const Vector3 &direction);
	float Last_Crosshair = 0, Last_Rise = 0, Rise_Sign = 1;
	int Rise_Votes = 0;
	void Look_At(const Vector3 &point, bool tracking = false);
	void Move_Towards(const Vector3 &point, bool look);
	bool Go_To(const Vector3 &goal, float radius);
	bool Request_Path(const Vector3 &goal);
	PathSolveClass *Solve(const Vector3 &from, const Vector3 &to);
	void Plan_Ahead();
	bool Spot_Of(const Goal &goal, Vector3 &spot);
	Vector3 Zone_Floor(ScriptZoneGameObj *zone, float height);
	bool Do_Path_Action();
	Vector3 Escort_Place;
	std::vector<Vector3> Footprints;	// where the companion went
	int Escorted = 0;
	Vector3 Car_Place = Vector3(0, 0, 0);	// where the ride last made headway
	float Car_Still = 0;
	float Escort_Still = 0;
	struct Footstep { Vector3 at; bool jump; };
	std::vector<Footstep> Trail;	// found by looking, where the path grid has a gap
	float Trail_Time = 0, Trail_Wait = 0, Next_Explore = 0;
	std::vector<Vector3> Closed;	// where following such a way has failed
	struct Place { Vector3 at; int from; bool jump; float walked; };
	std::vector<Place> Places;	// of the search under way, spread over several frames
	std::vector<std::pair<float, int>> Next_Places;	// still to be looked at, the most promising on top
	std::set<std::tuple<int, int, int>> Known;
	std::set<PathfindSectorClass *> Good;	// sectors from which the grid leads to the goal
	size_t Looked = 0;
	bool Exploring = false;
	Vector3 Explored_For;
	bool Search_Step(const Vector3 &goal);
	bool Explore(const Vector3 &goal);
	bool Follow_Trail();
	void Watch_Progress();
	void Report_Obstacle();
	PhysClass *Sweep(const Vector3 &from, const Vector3 &along, CastResultStruct &result);
	Vector3 Round[2];		// the way round an obstacle
	int Round_Count = 0;
	void Fight();
	void Hunt(float reach);
	bool Recover();
	void Assist();
	void Make_Mortal(bool player);
	void Lend_Keys();
	bool Teleport_To_Goal();
	void Manage_Weapon(DamageableGameObj *enemy, float distance);
	bool Can_See(PhysicalGameObj *object);
	PhysClass *First_Hit(const Vector3 &to, bool *clear);
	Vector3 Aim_Point(PhysicalGameObj *object) { return object->Get_ID() == Spot_ID ? Spot : Middle(object); }
	DamageableGameObj *Pick_Enemy();
	bool Worth_Shooting(DamageableGameObj *enemy, float distance);
	bool Can_Break_Ride(DamageableGameObj *enemy);
	float Seconds_To_Kill(DamageableGameObj *enemy, float distance);
	float Best_Worth(DamageableGameObj *enemy, float distance, WeaponClass **which = NULL);
	void Log_Threats();
	float Nearest_Friend(const Vector3 &from, const Vector3 &to, float around = 1e9f);
	ScriptableGameObj *Find(const char *name);
	void Report_Objectives();
	void Report_Companions();
	bool Ride_Lift();
	bool Pass_Gate(ElevatorPhysClass *lift);
	bool Line_Up(ElevatorPhysClass *lift, const Vector3 &middle);
	bool Reach_Car(ElevatorPhysClass *lift);
	Vector3 Open_Side(const Vector3 &spot, float reach);
	ElevatorPhysClass *Gate = NULL;
	ElevatorPhysClass *Lining = NULL;	// the gate before which he is lining up
	float Lined = -100, Line_Begin = 0;
	int Gate_Floor = 0;
	float Walk_Off_Until = -100;
	float Gate_Wait = 0, Car_Time = -100;
	ElevatorPhysClass *Car = NULL;
	int Car_Tries = 0;		// for the current goal
	Vector3 Car_Side = Vector3(0, 0, 0);
	std::vector<Vector3> Car_Way;	// last point first
	std::vector<Vector3> Steps;	// where the player has walked
	bool Clear_Way(const Vector3 &from, const Vector3 &to);
	float Left_Car = -100;
	bool Board_Lift(const Vector3 &from, const Vector3 &to);
	ElevatorPhysClass *Leaving = NULL;
	Vector3 Boarded_From;		// last place outside of every car
	Vector3 Way_Out;
	int Side = 0;				// the way out of a car he tries, of the 17 directions
	unsigned Sides_Tried = 0;	// those that let a ray out, but not him
	float Side_Time = 0;
	float Rode_Time = 0, Rode_Height = 0, Lift_Pause = 0;
	std::vector<ElevatorPhysClass *> Lifts;
	bool Lifts_Known = false;
	int Rides = 0;			// for the current goal
	ElevatorPhysClass *Rode = NULL;	// the lift that has just carried the player
	void Report_Texts();
	void Press_Action() {
		if (Now < Next_Action_Press) return;
		Pad.buttons |= PILOT_PAD_TRIANGLE;
		Next_Action_Press = Now + 0.4f;
		++Presses;
	}
	bool Work(const Goal &goal);	// true once achieved
	bool Fighting = false;
	CampaignPilotCamera::Sidestep Sidestep_Window;
	bool Keep_Course() const { return !Assisted && !Out_Of_Goals() && Goals[Current].direct; }
	Vector3 Last_Aim, Enemy_Way = Vector3(0, 0, 0);	// way per frame
	int Aimed_ID = 0;
	struct Spare { Vector3 from, at; float since; };
	std::map<int, Spare> Spares;	// shots at these from here end in something else
	float Spared_Until = -1, Useless = 0, Last_Strength = 0;
	bool Spared(int id);
	bool Floor_Under(const Vector3 &place);
	float Fight_Time = 0, Unseen_Time = 0, Aim_Time = 0, Reload_Time = 0, Fire_Time = 0;
	bool Held_Fire = false;		// a friend is in the way
	bool Attack_Building(BuildingGameObj *building);	// through its control terminal
	Vector3 Terminal;
	int Terminal_Of = 0;		// building whose terminal was found
	bool Find_Vantage(PhysicalGameObj *victim, Vector3 &place);
	Vector3 Vantage;
	float Vantage_Time = -100, Vantage_Reached = -1, Vantage_Pause = -100;
	bool On_Tiberium();
	bool Dodge();
	float Dodge_Time = -100;
	void Evade();			// sidestep around one spot while shooting
	bool Collect();			// true while walking to a useful pickup
	PowerUpGameObj *Pick_Pickup();
	Vector3 Stand;			// where this fight started
	Vector3 Enemy_Position;
	float Stand_Time = 0, Evade_Turn = 0, Stand_Health = 0, Target_Health = 0, Next_Duel_Report = 0;
	float Stood = 0;		// time spent on sidestepping for this goal
	int Evade_Side = 1;
	int Pickup_ID = 0;
	float Pickup_Time = 0, Pickup_Limit = 10;
	Vector3 Pickup_Origin;
	float Pickup_Still = 0;
	int Ignored[32] = {};		// pickups that gave nothing or could not be reached
	int Ignored_Count = 0;
	Vector3 Wanted;
	bool Moving = false;

	// how smoothly it goes: seconds under control, by what the player did
	enum Pace { WALKING, WAIT_PATH, WAIT_GOAL, FIGHT, LADDER, HELD_UP, AT_GOAL, PACE_COUNT };
	float Pace_Time[PACE_COUNT] = {};
	float Pace_Way = 0, Pace_Possible = 0, Pace_Best = 0;
	Vector3 Pace_Position;
	float Road_Slope = 0;
	bool Pace_Known = false, Path_Wait = false;
	Pace Stop_Reason = WALKING;
	float Stop_Start = -1;
	int Stops = 0;
	void Measure_Pace(bool ready);
	void Report_Pace();
};

void Say(const char *format, ...)
{
	char text[720];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof(text), format, args);
	va_end(args);
#if defined(__vita__)
	Vita_Append_A22_Runtime_Breadcrumb("pilot", "A4 campaign pilot: %s", text);
#else
	printf("A4 campaign pilot: %s\n", text);
#endif
}

void Pilot::Log(const char *format, ...)
{
	char text[640];
	va_list args;
	va_start(args, format);
	vsnprintf(text, sizeof(text), format, args);
	va_end(args);
	Say("t=%.2f pos=%.1f,%.1f,%.1f %s", Now, Position.X, Position.Y, Position.Z, text);
	Run_Recorder_Note(text);
}

#if defined(RENEGADE_HOST_ABI_TEST)
void Pilot::Observe_Zone(int zone, int player, float x, float y, float z)
{
	if (Blocked || zone <= 0 || player <= 0) return;
	// M04 removes whole groups of alternate entrances. Record the actual
	// player callback even when a different waypoint is open. This trace
	// never gives the requested waypoint credit for a sibling's event.
	if (!stricmp(Mission, "M04.mix") && Zone_Contacts < 64) {
		switch (zone) {
			case 100425: case 100428: case 100429: case 100431:
			case 101126: case 101129: case 101131: case 101135: case 101137: case 101194:
				++Zone_Contacts;
				Say("t=%.2f pos=%.1f,%.1f,%.1f zone_contact zone=%d player=%d",
					TimeManager::Get_Total_Seconds(), x, y, z, zone, player);
				break;
		}
	}
	char id[16];
	snprintf(id, sizeof(id), "%d", zone);
	// The pilot samples before the engine tick. A geometric arrival can
	// therefore have closed this goal immediately before Entered dispatches.
	int index = Zone_Overlap;
	if (index < 0 || strcmp(Goals[index].target, id)) {
		if (!Goal_Open || Out_Of_Goals() || strcmp(Goals[Current].verb, "goto") ||
			strcmp(Goals[Current].target, id)) return;
		index = Current;
	}
	if (Zone_Entered[index]) return;
	Zone_Entered[index] = true;
	Say("t=%.2f pos=%.1f,%.1f,%.1f zone_enter goal=%d zone=%d player=%d",
		TimeManager::Get_Total_Seconds(), x, y, z, index + 1, zone, player);
}
#endif

void Pilot::Read_World()
{
	Now = TimeManager::Get_Total_Seconds();
	if (TimeManager::Get_Frame_Seconds() > 0.001f) Step = TimeManager::Get_Frame_Seconds();
	Star = CombatManager::Get_The_Star();
	VehicleGameObj *ride = Star ? Star->Get_Vehicle() : NULL;
	if (ride) Ride_Health = Vigour(ride);
	else if (Ride) Log("vehicle_left health=%.0f", Ride_Health);	// 0: shot from under him
	if (ride != Ride) {
		// Paths and queued solves carry the previous body's shape and turn radius.
		Drop_Path();
		if (Next_Solver) PathMgrClass::Return_Path_Object(Next_Solver);
		Next_Solver = NULL;
		Next_For = -1;
		Path_Time = -100;
		Path_Failures = 0;
	}
	Ride = ride;
	if (Star) Star->Get_Position(&Position);
	if (Ride) Ride->Get_Position(&Position);
	CCameraClass *camera = CombatManager::Get_Camera();
	if (!camera) return;
	Vector3 forward = -camera->Get_Transform().Get_Z_Vector();
	Heading = atan2f(forward.Y, forward.X);
	Pitch = atan2f(forward.Z, Flat(forward));
}

// Stick value whose filtered, curved response equals the wanted rate.
unsigned char Stick_For_Response(float response)
{
	const float wanted = std::min(1.0f, fabsf(response));
	if (wanted < 0.002f) return 128;
	const float curved = powf(wanted, 1.0f / RenegadeVitaInput::CAMERA_RESPONSE_EXPONENT);
	const float raw = RenegadeVitaInput::DEVICE_DEAD_ZONE +
		curved * (1.0f - RenegadeVitaInput::DEVICE_DEAD_ZONE);
	return static_cast<unsigned char>(128 + (response < 0 ? -raw * 128 : raw * 127));
}

// In a tank the view follows the hull, and the stick moves the crosshair over
// the picture, up to 0.85 of the way to its edge.
bool Pilot::Move_Crosshair(const Vector3 &direction)
{
	CCameraClass *camera = CombatManager::Get_Camera();
	if (!Ride || !camera->Is_2D_Targeting()) return false;
	Vector3 far_point = direction, wanted;
	far_point.Normalize();
	far_point = camera->Get_Transform().Get_Translation() + far_point * 50.0f;
	const Vector2 now = camera->Get_Camera_Target_2D_Offset();
	const float moved = now.Y - Last_Crosshair;
	if (fabsf(Last_Rise) > 0.2f && fabsf(moved) > 0.001f) {
		Rise_Votes += moved * Last_Rise > 0 ? 1 : -1;
		if (Rise_Votes < -3) { Rise_Sign = -Rise_Sign; Rise_Votes = 0; }
		Rise_Votes = std::min(Rise_Votes, 3);
	}
	Last_Crosshair = now.Y;
	Last_Rise = Last_Response = Last_Tilt_Command = 0;
	if (camera->Project(wanted, far_point) == CameraClass::OUTSIDE_NEAR_CLIP) return true;	// behind
	const float gain = 0.3f / Step;		// the full stick moves it by about 2 a second
	const float right = WWMath::Clamp((WWMath::Clamp(wanted.X, -0.85f, 0.85f) - now.X) * gain, -1, 1);
	const float rise = WWMath::Clamp((WWMath::Clamp(wanted.Y, -0.85f, 0.85f) - now.Y) * gain, -1, 1);
	Pad.rx = Stick_For_Response(right);
	Pad.ry = Stick_For_Response(-rise * Rise_Sign);
	Last_Rise = rise;
	return true;
}

void Pilot::Look_Along(const Vector3 &direction, bool tracking)
{
	if (Move_Crosshair(direction)) return;
	const float yaw = Wrap(atan2f(direction.Y, direction.X) - Heading);
	const float tilt = atan2f(direction.Z, Flat(direction)) - Pitch;
	// Learn the real turn rate and the vertical sense from what happened.
	const float turned = Wrap(Heading - Last_Heading);
	if (fabsf(Last_Response) > 0.3f && fabsf(turned) > 0.002f) {
		const float rate = fabsf(turned) / (Step * fabsf(Last_Response));
		if (rate > 0.3f && rate < 20) Turn_Rate += 0.05f * (rate - Turn_Rate);
	}
	const float tilted = Pitch - Last_Pitch;
	if (fabsf(Last_Tilt_Command) > 0.2f && fabsf(tilted) > 0.002f) {
		Tilt_Votes += tilted * Last_Tilt_Command > 0 ? 1 : -1;
		if (Tilt_Votes < -3) { Tilt_Sign = -Tilt_Sign; Tilt_Votes = 0; }
		Tilt_Votes = std::min(Tilt_Votes, 3);
	}
	const float gain = 0.6f / (Step * Turn_Rate);
	float turn = WWMath::Clamp(yaw * gain, -1, 1);
	float lift = WWMath::Clamp(tilt * gain, -1, 1);
	if (!Assisted) {
		// Ease into waypoint turns. Only the final on-screen correction
		// receives the small tracking gain. Leave the 2D vehicle path alone.
		const bool close = tracking && yaw * yaw + tilt * tilt < 0.01f;
		turn = CampaignPilotCamera::Axis(turn, Last_Response, Step, close);
		lift = CampaignPilotCamera::Axis(lift, Last_Tilt_Command, Step, close);
	}
	Pad.rx = Stick_For_Response(-turn);
	Pad.ry = Stick_For_Response(-lift * Tilt_Sign);
	Last_Response = turn;
	Last_Heading = Heading;
	Last_Tilt_Command = lift;
	Last_Pitch = Pitch;
}

void Pilot::Look_At(const Vector3 &point, bool tracking)
{
	Look_Along(point - CombatManager::Get_Camera()->Get_Transform().Get_Translation(), tracking);
}

void Pilot::Move_Towards(const Vector3 &point, bool look)
{
	Vector3 way = point - Position;
	const float bearing = atan2f(way.Y, way.X);
	Moving = true;
	Wanted = point;
	if (Ride) {
		const Vector3 front = Ride->Get_Transform().Get_X_Vector();
		const float turn = Wrap(bearing - atan2f(front.Y, front.X));
		const float side = WWMath::Clamp(turn * 2.0f, -1, 1);
		float ahead = fabsf(turn) < 0.5f ? 1.0f : fabsf(turn) < 1.2f ? 0.6f : 0.25f;
		Pad.lx = static_cast<unsigned char>(128 - side * 127);
		Pad.ly = static_cast<unsigned char>(128 - ahead * 127);
	} else {
		const float turn = Wrap(bearing - Heading);
		Pad.lx = static_cast<unsigned char>(128 - sinf(turn) * 127);
		Pad.ly = static_cast<unsigned char>(128 - cosf(turn) * 127);
	}
	if (look) {
		const float distance = Flat(way);
		way.Z = !Ride && Keep_Course() ? distance * Road_Slope : 0;
		if (distance > 0.3f) Look_Along(way);
	}
}

// ------------------------------------------------------------- navigation
void Pilot::Drop_Path()
{
	if (Solver) PathMgrClass::Return_Path_Object(Solver);
	Solver = NULL;
	REF_PTR_RELEASE(Path);
	Path_Action = PathClass::ACTION_NONE;
}

// Zone centres and pickups often hang over a pedestal, a pit or a stair, where
// no pathfind sector exists. Take the nearest point that belongs to one.
static bool Nearest_Sector(Vector3 &point)
{
	PathfindClass *find = PathfindClass::Get_Instance();
	static const float heights[] = {0, 1, -1, 2, -2, 3.5f, -3.5f};
	for (float radius = 0; radius <= 9; radius += 1.5f)
		for (float height : heights)
			for (int turn = 0; turn < (radius > 0 ? 8 : 1); ++turn) {
				const Vector3 probe = point + Vector3(radius * cosf(turn * 0.785398f), radius * sinf(turn * 0.785398f), height);
				if (find->Find_Sector(probe, 0.5f)) {
					point = probe;
					return true;
				}
			}
	return false;
}

PathSolveClass *Pilot::Solve(const Vector3 &from, const Vector3 &to)
{
	SmartGameObj *body = Ride ? static_cast<SmartGameObj *>(Ride) : Star;
	MoveablePhysClass *phys = body->Peek_Physical_Object()->As_MoveablePhysClass();
	PathSolveClass *solver = phys ? PathMgrClass::Request_Path_Object() : NULL;
	if (!solver) return NULL;
	PathObjectClass shape;
	shape.Initialize(*phys);
	shape.Set_Max_Speed(body->Get_Max_Speed());
	shape.Set_Turn_Radius(Ride ? Ride->Get_Turn_Radius() : 0);
	shape.Set_Flag(PathObjectClass::IS_VEHICLE, Ride != NULL);
	shape.Set_Key_Ring(Star->Get_Key_Ring());
	solver->Set_Priority(100);
	solver->Set_Path_Object(shape);
	Vector3 start = from, end = to;
	PathSolveClass::STATE_DESC state = solver->Reset(start, end, 2.0f);
	if (state == PathSolveClass::ERROR_INVALID_START_POS && Nearest_Sector(start)) state = solver->Reset(start, end, 2.0f);
	if (state == PathSolveClass::ERROR_INVALID_DEST_POS && Nearest_Sector(end)) solver->Reset(start, end, 2.0f);
	return solver;
}

// The path being walked stays in use until the new one is ready.
bool Pilot::Request_Path(const Vector3 &goal)
{
	if (Solver) PathMgrClass::Return_Path_Object(Solver);
	Solver = Solve(Position, goal);
	Path_Goal = goal;
	Path_Time = Now;
	return Solver != NULL;
}

// Where a goal takes place, if that is known in advance.
bool Pilot::Spot_Of(const Goal &goal, Vector3 &spot)
{
	if (!strcmp(goal.verb, "at")) return sscanf(goal.target, "%f %f %f", &spot.X, &spot.Y, &spot.Z) == 3;
	if ((strcmp(goal.verb, "goto") && strcmp(goal.verb, "use")) || !*goal.target ||
		goal.target[strspn(goal.target, "0123456789")]) return false;
	ScriptableGameObj *object = GameObjManager::Find_ScriptableGameObj(atoi(goal.target));
	if (!object) return false;
	spot = object->As_ScriptZoneGameObj() ? Zone_Floor(object->As_ScriptZoneGameObj(), Position.Z) : Where(object);
	return true;
}

// Close to one goal, already look for the way to the next.
void Pilot::Plan_Ahead()
{
	Vector3 from, to;
	if (Next_Solver || Ride || Current + 1 >= Goal_Count || Now < Detour_Until ||
		Path->Get_Remaining_Path_Length() > 12 || !Spot_Of(Goals[Current], from) || !Spot_Of(Goals[Current + 1], to)) return;
	Next_Solver = Solve(from, to);
	Next_For = Current + 1;
	Next_Goal = to;
}

// The zone in which this end of a ladder can be taken.
static bool Ladder_Entry(const Vector3 &near_to, bool up, OBBoxClass &zone)
{
	DynamicVectorClass<TransitionInstanceClass *> ladders;
	TransitionManager::Build_Ladder_List(ladders);
	float nearest = 3;
	for (int i = 0; i < ladders.Count(); ++i) {
		if (ladders[i]->Get_Type() != (up ? TransitionDataClass::LADDER_ENTER_BOTTOM : TransitionDataClass::LADDER_ENTER_TOP)) continue;
		const float gap = (ladders[i]->Get_Zone().Center - near_to).Length();
		if (gap >= nearest) continue;
		nearest = gap;
		zone = ladders[i]->Get_Zone();
	}
	return nearest < 3;
}

bool Pilot::Do_Path_Action()
{
	if (Path_Action == PathClass::ACTION_NONE) return false;
	Vector3 from = Position, to = Position;
	Path->Get_Action_Entrance(from);
	Path->Get_Action_Destination(to);
	const float held = Now - Path_Action_Time;
	const float left = Flat(to - Position);
	if (Path_Action == PathClass::ACTION_LADDER) {
		if (Star->Is_On_Ladder()) {
			if (!Climbed) Log("ladder_on after=%.2f presses=%d", held, Presses);
			Climbed = true;
			Pad.ly = to.Z > from.Z ? 0 : 255;
			Moving = true;
			Wanted = to;
			return true;
		}
		// Getting on and off is an animation. Off again nearer to the far end
		// means done; the link itself ends a little short of the platform.
		if (Star->Get_Human_State()->Get_State() == HumanStateClass::TRANSITION) return true;
		if (Climbed || (fabsf(to.Z - Position.Z) < 1.0f && held > 1)) {
			const bool there = fabsf(to.Z - Position.Z) < fabsf(from.Z - Position.Z);
			Climbed = false;
			if (there) {
				Log("ladder_done after=%.2f", held);
				Drop_Path();
				Path_Time = -100;
				return false;
			}
		}
		// The game takes the press only from inside the ladder's own entry zone.
		OBBoxClass zone;
		if (Ladder_Entry(from, to.Z > from.Z, zone)) {
			from = zone.Center;
			from.Z = Position.Z;
			if (CollisionMath::Overlap_Test(zone, Position) != CollisionMath::OUTSIDE) Press_Action();
		} else if (Flat(from - Position) < 1.0f) Press_Action();
		if (Flat(from - Position) > 0.15f) Move_Towards(from, !Fighting && Flat(from - Position) > 2);
	} else {
		// Doors open for whoever walks up; lifts carry whoever stands inside.
		if (fabsf(to.Z - Position.Z) >= 1.5f && Board_Lift(from, to)) {
			if (held < 60) return true;
		} else Move_Towards(to, !Fighting);
		if (Path_Action == PathClass::ACTION_JUMP || Path_Action == PathClass::ACTION_LEAP)
			if (fmodf(held, 0.6f) < 0.2f) Pad.buttons |= PILOT_PAD_CROSS;
		if (left < 1.0f && fabsf(to.Z - Position.Z) < 1.5f)
			Path_Action = PathClass::ACTION_NONE;
	}
	if (held > 25) {
		Log("path_action_timeout action=%d to=%.1f,%.1f,%.1f", int(Path_Action), to.X, to.Y, to.Z);
		Path_Time = -100;
		Drop_Path();
	}
	return true;
}

// The level's path grid has gaps: beside lifts, in rooms its designers left to
// the player, and wherever one may drop down but not climb back. A person sees
// the opening. Do the same with the engine's collision: spread out over the
// floor until a place is found from which the grid does lead to the goal.
bool Pilot::Explore(const Vector3 &goal)
{
	Next_Explore = Now + 10;
	Trail.clear();
	Good.clear();
	Known.clear();
	Places.assign(1, Place{Position, -1, false, 0});
	Next_Places.assign(1, std::make_pair(0.0f, 0));
	Looked = 0;
	Exploring = true;
	Explored_For = goal;
	PathfindClass *grid = PathfindClass::Get_Instance();
	Vector3 end = goal;
	// Close by the grid is no help: look for the last steps themselves.
	if ((goal - Position).Length() > 5 && Nearest_Sector(end)) {
		DynamicVectorClass<PathfindSectorClass *> sectors;
		grid->Get_Sector_List(sectors);
		std::map<PathfindSectorClass *, std::vector<PathfindSectorClass *>> back;
		for (int i = 0; i < sectors.Count(); ++i)
			for (int k = 0; sectors[i] && k < sectors[i]->Get_Portal_Count(); ++k) {
				PathfindPortalClass *portal = sectors[i]->Peek_Portal(k);
				PathfindSectorClass *next = portal ? portal->Peek_Dest_Sector(sectors[i]) : NULL;
				if (next) back[next].push_back(sectors[i]);
			}
		std::vector<PathfindSectorClass *> open(1, grid->Find_Sector(end, 0.5f));
		Good.insert(open[0]);
		while (!open.empty()) {
			PathfindSectorClass *sector = open.back();
			open.pop_back();
			for (PathfindSectorClass *from : back[sector]) if (Good.insert(from).second) open.push_back(from);
		}
	}
	Good.erase(grid->Find_Sector(Position, 0.5f));
	Good.erase(NULL);
	return Search_Step(goal);
}

// Looks at some more places; true while the search goes on or once a way is known.
bool Pilot::Search_Step(const Vector3 &goal)
{
	PathfindClass *grid = PathfindClass::Get_Instance();
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	// Doors open for whoever has the key.
	std::vector<PhysClass *> ignored(1, Star->Peek_Physical_Object());
	RefPhysListIterator it = scene->Get_Static_Anim_Object_Iterator();
	for (it.First(); !it.Is_Done(); it.Next()) {
		DoorPhysClass *door = it.Peek_Obj()->As_DoorPhysClass();
		if (door && (door->Get_Lock_Code() == 0 || Star->Has_Key(door->Get_Lock_Code()))) ignored.push_back(door);
		if (ElevatorPhysClass *lift = it.Peek_Obj()->As_ElevatorPhysClass()) ignored.push_back(lift);
	}
	for (PhysClass *object : ignored) object->Inc_Ignore_Counter();
	const Vector3 origin = Places[0].at;
	const float stride = 0.8f;
	const auto cell = [&](const Vector3 &at) {
		return std::make_tuple(int(floorf((at.X - origin.X) / stride + 0.5f)),
			int(floorf((at.Y - origin.Y) / stride + 0.5f)), int(floorf(at.Z / 1.5f)));
	};
	int found = -1;
	const char *why = "none";
#ifdef RENEGADE_HOST_ABI_TEST
	const size_t end = Looked + 500, most = 120000;
#else
	const size_t end = Looked + 3, most = 6000;	// some 16 casts each, up to half a millisecond a cast
#endif
	for (; !Next_Places.empty() && Looked < end && Looked < most && found < 0; ++Looked) {
		// Towards the goal first: spreading out evenly takes ten times as many casts.
		std::pop_heap(Next_Places.begin(), Next_Places.end(), std::greater<std::pair<float, int>>());
		const int place = Next_Places.back().second;
		Next_Places.pop_back();
		const Vector3 here = Places[place].at;
		if (place) {
			if (Flat(goal - here) < (Good.empty() ? 0.6f : 1.0f) && fabsf(goal.Z - here.Z) < 1.5f) { found = place; why = "goal"; break; }
			if (!Good.empty() && Good.count(grid->Find_Sector(here + Vector3(0, 0, 0.3f), 0.1f))) {
				found = place; why = "grid"; break;
			}
		}
		// Hard against a desk or a wall the first step may have to be a short one.
		for (float length = stride; length > 0.2f; length -= 0.25f) {
			for (int turn = 0; turn < 8; ++turn) {
				const Vector3 way(roundf(cosf(turn * 0.785398f)) * length, roundf(sinf(turn * 0.785398f)) * length, 0);
				if (place && Known.count(cell(here + way))) continue;
				for (int jump = 0; jump < 2; ++jump) {
					const float step = jump ? 1.2f : 0.45f;	// highest edge taken like this
					const float wide = place ? 0.3f : 0.3f * length / stride;
					AABoxClass body(here + Vector3(0, 0, step + 0.65f), Vector3(wide, wide, 0.65f));
					CastResultStruct result;
					PhysAABoxCollisionTestClass sweep(body, way, &result, SOLDIER_COLLISION_GROUP);
					scene->Cast_AABox(sweep);
					if (result.StartBad || result.Fraction < 1) continue;
					const Vector3 there = here + way;
					CastResultStruct ground;
					LineSegClass down(there + Vector3(0, 0, step + 0.1f), there - Vector3(0, 0, 7));
					PhysRayCollisionTestClass floor(down, &ground, SOLDIER_COLLISION_GROUP);
					scene->Cast_Ray(floor);
					if (ground.StartBad || ground.Fraction >= 1) break;
					const Vector3 stand(there.X, there.Y, there.Z + step + 0.1f - ground.Fraction * (7.1f + step));
					if (ground.Normal.Z < 0.6f && stand.Z > here.Z - 0.2f) break;	// too steep, except downwards
					bool closed = false;
					for (const Vector3 &place : Closed) closed |= (place - stand).Length() < 0.7f;
					if (closed) break;
					if (Known.insert(cell(stand)).second || !place) {
						const float walked = Places[place].walked + (stand - here).Length();
						Next_Places.push_back(std::make_pair(walked + (goal - stand).Length() * 1.5f, int(Places.size())));
						std::push_heap(Next_Places.begin(), Next_Places.end(), std::greater<std::pair<float, int>>());
						Places.push_back(Place{stand, place, jump != 0, walked});
					}
					break;
				}
			}
			if (place || Places.size() > 1) break;
		}
	}
	for (PhysClass *object : ignored) object->Dec_Ignore_Counter();
	if (found < 0 && !Next_Places.empty() && Looked < most) { Moving = false; return true; }
	Exploring = false;
	if (found < 0) {	// at least get closer
		float best = (goal - Position).Length() - 4;
		for (size_t i = 1; i < Places.size(); ++i) {
			const float left = (goal - Places[i].at).Length();
			if (left < best) { best = left; found = int(i); why = "closer"; }
		}
	}
	Log("explore looked=%d places=%d grid=%d found=%s to=%.1f,%.1f,%.1f", int(Looked), int(Places.size()), int(Good.size()), why,
		found < 0 ? 0 : Places[found].at.X, found < 0 ? 0 : Places[found].at.Y, found < 0 ? 0 : Places[found].at.Z);
	for (int i = found; i > 0; i = Places[i].from) Trail.insert(Trail.begin(), Footstep{Places[i].at, Places[i].jump});
	Trail_Time = Now;
	Trail_Wait = 0;
	Next_Explore = Now + (found < 0 ? 30 : 10);
	return !Trail.empty();
}

bool Pilot::Follow_Trail()
{
	if (Trail.empty()) return false;
	const Vector3 gap = Trail.front().at - Position;
	Trail_Wait += Step;
	if (Flat(gap) < 0.5f && fabsf(gap.Z) < 1.3f) {
		Trail.erase(Trail.begin());
		Trail_Time = Now;
		Trail_Wait = 0;
		if (Trail.empty()) { Path_Time = -100; Path_Failures = 0; return false; }
	}
	if (Fighting) Trail_Time += Step;	// a side step does not mean the way is closed
	if (Now - Trail_Time > 5 || Trail_Wait > 15 || gap.Length() > 9) {
		Log("trail_lost at=%.1f,%.1f,%.1f left=%d", Trail.front().at.X, Trail.front().at.Y, Trail.front().at.Z, int(Trail.size()));
		if (gap.Length() < 3 && Closed.size() < 64) Closed.push_back(Trail.front().at);
		Trail.clear();
		return false;
	}
	Move_Towards(Trail.front().at, !Fighting);
	if (Trail.front().jump && fmodf(Now - Trail_Time, 0.8f) < 0.2f) Pad.buttons |= PILOT_PAD_CROSS;
	return true;
}

bool Pilot::Go_To(const Vector3 &goal, float radius)
{
	const Vector3 gap = goal - Position;
	if (Flat(gap) < radius && fabsf(gap.Z) < 3.0f) { Trail.clear(); return true; }
	if (Exploring && (Ride || (goal - Explored_For).Length() > 3 || (Position - Places[0].at).Length() > 3)) Exploring = false;
	if (Exploring && Search_Step(goal)) { Best_Gap_Time = Now; return false; }
	if (!Ride && Follow_Trail()) { Best_Gap_Time = Now; return false; }
	if (Flat(gap) < Best_Gap - 1 || Now < Detour_Until || Fighting) {
		Best_Gap = std::min(Best_Gap, Flat(gap));
		Best_Gap_Time = Now;
	}
	if (Now < Sidestep_Until) {
		if (Flat(Sidestep - Position) < (Ride ? 2.5f : 0.8f)) {
			Sidestep_Until = 0;
			if (Round_Count == 2) {		// beside it; now past it
				Round_Count = 1;
				Sidestep = Round[1];
				Sidestep_Until = Now + (Ride ? 4 : 2);
			}
		}
		else Move_Towards(Sidestep, !Fighting);
		Path_Used = Now;
		return false;
	}
	// The sector nearest to a thing that lies in none can be behind a wall.
	// What is close, with nothing in between, is walked to directly.
	if (!Ride && !Unstick_Count && Path_Action == PathClass::ACTION_NONE && Flat(gap) < 6 && fabsf(gap.Z) < 1.5f &&
		!PathfindClass::Get_Instance()->Find_Sector(goal, 0.5f)) {
		CastResultStruct result;
		Vector3 way(gap.X, gap.Y, std::max(gap.Z, 0.0f));	// level: the thing may hang below the floor
		way *= std::max(Flat(gap) - 0.7f, 0.1f) / std::max(Flat(gap), 0.1f);
		if (!Sweep(Position, way, result)) {
			Drop_Path();
			Move_Towards(goal, !Fighting);
			return false;
		}
	}
	if (Path && Path_Action == PathClass::ACTION_NONE && Now - Path_Used > 0.5f) Drop_Path();	// did something else since
	const bool moved_goal = (goal - Path_Goal).Length() > (Flat(gap) > 20 ? 4.0f : 1.5f);
	if ((!Path && !Solver && Now - Path_Time > (Path_Failures ? 1.0f : 0.1f)) ||
		(moved_goal && Path_Action == PathClass::ACTION_NONE && Now - Path_Time > 0.5f)) {
		if (!Request_Path(goal)) return false;
	}
	if (Solver) {
		const PathSolveClass::STATE_DESC state = Solver->Get_State();
		if (state == PathSolveClass::THINKING) {
			if (Now - Path_Time > 5) Log("path_slow");
			if (!Path && Now - Path_Time <= 5) { Path_Wait = true; return false; }
		} else if (state == PathSolveClass::SOLVED_PATH) {
			PathObjectClass shape;
			Solver->Get_Path_Object(shape);
			REF_PTR_RELEASE(Path);
			Path_Action = PathClass::ACTION_NONE;
			Path = new PathClass;
			Path->Set_Path_Object(shape);
			Path->Set_Movement_Radius(Ride ? 2.5f : 0.5f);
			Path->Initialize(*Solver);
			PathMgrClass::Return_Path_Object(Solver);
			Solver = NULL;
			Path_Failures = 0;
		} else {
			if (Path_Failures++ % 10 == 0)
				Log("path_failed state=%d goal=%.1f,%.1f,%.1f tries=%d", int(state),
					goal.X, goal.Y, goal.Z, Path_Failures);
			Drop_Path();
			// The grid can end at a lift call zone. Match both landings before
			// spending hundreds of frames exploring the floor we need to leave.
			if (!Ride && Keep_Course() && Now >= Lift_Pause && fabsf(gap.Z) > 3 &&
				Flat(gap) < 5 && Board_Lift(Position, goal)) return false;
			if (!Ride && Path_Failures >= 2 && Now >= Next_Explore && Explore(goal)) return false;
		}
	}
	if (Do_Path_Action()) return false;
	if (!Path) {
		// No route yet: head straight for it, as somebody exploring would.
		if (Path_Failures > 1) Move_Towards(goal, !Fighting);
		else Path_Wait = true;
		return false;
	}
	Path->Set_Movement_Directions(PathClass::MOVE_X | PathClass::MOVE_Y);
	Vector3 next = goal;
	Path_Used = Now;
	if (!Path->Evaluate_Next_Point(Position, next)) {
		if (!Solver) Drop_Path();
		Path_Wait = true;
		return false;
	}
	// A vehicle circles round a point inside its turning circle. Look further along.
	for (int i = 0; Ride && i < 20 && Path->Get_State() == PathClass::STATE_TRAVERSING_PATH &&
		Flat(next - Position) < 7; ++i) {
		const Vector3 reached = next;
		if (!Path->Evaluate_Next_Point(reached, next)) next = reached;
	}
	if (Solver) {		// the old path, until the new one is there
		if (Path->Get_State() == PathClass::STATE_TRAVERSING_PATH) Move_Towards(next, !Fighting);
		else Path_Wait = true;
		return false;
	}
	Plan_Ahead();
	if (Path->Get_State() == PathClass::STATE_ACTION_REQUIRED) {
		Path_Action = Path->Get_Action_Type();
		Path_Action_Time = Now;
		Presses = 0;
		Climbed = false;
		Vector3 from = Position, to = Position;
		Path->Get_Action_Entrance(from);
		Path->Get_Action_Destination(to);
		if (Path_Action != PathClass::ACTION_MECHANISM && (from - Logged_Action).Length() > 1) {
			Logged_Action = from;
			Log("path_action type=%d from=%.1f,%.1f,%.1f to=%.1f,%.1f,%.1f", int(Path_Action),
				from.X, from.Y, from.Z, to.X, to.Y, to.Z);
		}
	} else if (Path->Get_State() == PathClass::STATE_PATH_COMPLETE && Flat(next - Position) < 1.0f) {
		// The solver stops at the nearest reachable point. Walk the rest.
		Move_Towards(goal, !Fighting);
		if (Now - Path_Time > 4) Drop_Path();
		return false;
	}
	Move_Towards(next, !Fighting);
	return false;
}

// The player's or the vehicle's own box, moved along a line. Raised a little,
// so that the ground is not an obstacle.
PhysClass *Pilot::Sweep(const Vector3 &from, const Vector3 &along, CastResultStruct &result)
{
	PhysicalGameObj *body = Ride ? static_cast<PhysicalGameObj *>(Ride) : Star;
	PhysClass *phys = body->Peek_Physical_Object();
	if (!phys || !phys->Peek_Model()) return NULL;
	AABoxClass shape;
	phys->Peek_Model()->Get_Obj_Space_Bounding_Box(shape);
	shape.Center.Z += shape.Extent.Z * 0.3f;
	shape.Extent = Vector3(shape.Extent.X * 0.9f, shape.Extent.Y * 0.9f, shape.Extent.Z * 0.6f);
	OBBoxClass box(shape.Center, shape.Extent);
	Matrix3D place = body->Get_Transform();
	place.Set_Translation(from);
	OBBoxClass::Transform(place, box, &box);
	phys->Inc_Ignore_Counter();
	if (Ride) Star->Peek_Physical_Object()->Inc_Ignore_Counter();
	PhysOBBoxCollisionTestClass test(box, along, &result, phys->Get_Collision_Group());
	PhysicsSceneClass::Get_Instance()->Cast_OBBox(test);
	if (Ride) Star->Peek_Physical_Object()->Dec_Ignore_Counter();
	phys->Dec_Ignore_Counter();
	return test.CollidedPhysObj;
}

// What the engine's own collision test finds in the way.
void Pilot::Report_Obstacle()
{
	PhysicalGameObj *body = Ride ? static_cast<PhysicalGameObj *>(Ride) : Star;
	PhysClass *phys = body->Peek_Physical_Object();
	if (!phys || !phys->Peek_Model()) return;
	DynamicVectorClass<TransitionInstanceClass *> ladders;
	TransitionManager::Build_Ladder_List(ladders);
	for (int i = 0; i < ladders.Count(); ++i) {
		const Vector3 at = ladders[i]->Get_Zone().Center;
		if ((at - Position).Length() < 6)
			Log("ladder_near type=%d at=%.1f,%.1f,%.1f", int(ladders[i]->Get_Type()), at.X, at.Y, at.Z);
	}
	Vector3 way = Wanted - Position;
	way.Z = 0;
	Round_Count = 0;
	if (way.Length() < 0.1f) return;
	way.Normalize();
	CastResultStruct result;
	PhysClass *hit = Sweep(Position, way * 3, result);
	if (!hit) { Log("obstacle none"); return; }
	if (ElevatorPhysClass *lift = hit->As_ElevatorPhysClass()) {
		for (int zone = 0; zone < ZONE_MAX; ++zone) {
			OBBoxClass box;
			OBBoxClass::Transform(lift->Get_Transform(), lift->Get_ElevatorPhysDef()->Get_Zone(ELEVATOR_ZONE(zone)), &box);
			Log("lift_zone %d floor=%d moving=%d frame=%.1f at=%.1f,%.1f,%.1f size=%.1f,%.1f,%.1f inside=%d", zone, lift->Get_Floor(),
				int(lift->Is_Moving()), lift->Get_Animation_Manager().Get_Current_Frame(), box.Center.X, box.Center.Y, box.Center.Z,
				box.Extent.X, box.Extent.Y, box.Extent.Z, int(CollisionMath::Overlap_Test(box, Position) == CollisionMath::INSIDE));
		}
	}
	PhysicalGameObj *object = hit->Get_Observer() ?
		static_cast<CombatPhysObserverClass *>(hit->Get_Observer())->As_PhysicalGameObj() : NULL;
	Log("obstacle model=%s id=%d preset=%s inside=%d after=%.2f normal=%.2f,%.2f,%.2f",
		hit->Peek_Model() ? hit->Peek_Model()->Get_Name() : "-", object ? object->Get_ID() : 0,
		object ? Preset(object) : "-", int(result.StartBad), result.Fraction * 3,
		result.Normal.X, result.Normal.Y, result.Normal.Z);
	// Wrecks and parked vehicles are unknown to the path. Go round on the freer side.
	if (object && hit->Peek_Model()) {
		const AABoxClass body_box = hit->Peek_Model()->Get_Bounding_Box();
		const Vector3 side(-way.Y, way.X, 0);
		const float clear = std::max(body_box.Extent.X, body_box.Extent.Y) + (Ride ? 3.2f : 1.0f);
		Vector3 middle = body_box.Center;
		middle.Z = Position.Z;
		float best = 0.2f;
		for (int i = 0; i < 2; ++i) {
			const Vector3 beside = middle + side * (i ? -clear : clear), beyond = beside + way * clear;
			CastResultStruct there, past;
			Sweep(Position - way * (Ride ? 3.0f : 0.5f), beside - Position + way * (Ride ? 3.0f : 0.5f), there);
			Sweep(beside, beyond - beside, past);
			const float open = (there.StartBad ? 0.0f : there.Fraction) + (past.StartBad ? 0.0f : past.Fraction);
			if (open <= best) continue;
			best = open;
			Round[0] = beside;
			Round[1] = beyond;
			Round_Count = 2;
		}
		if (!Round_Count) {	// touching it, or on a slope: nothing tests free. Take turns.
			Round[0] = middle + side * (Unstick_Count % 2 ? clear : -clear);
			Round[1] = Round[0] + way * clear;
			Round_Count = 2;
			best = 0;
		}
		Log("go_round id=%d by=%.1f,%.1f open=%.2f", object->Get_ID(), Round[0].X, Round[0].Y, best);
	}
	if (object && !object->As_SmartGameObj() && object->Get_ID() != Goal_Object &&
		object->Get_Player_Type() != Star->Get_Player_Type() &&
		object->Get_Defense_Object()->Get_Health() > 0) {
		Barrier_ID = object->Get_ID();
		Barrier_Until = Now + 8;
	}
}

void Pilot::Watch_Progress()
{
	if (!Moving || (Position - Still_Position).Length() > (Ride ? 1.5f : 0.8f)) {
		Still_Position = Position;
		Still_Time = Now;
		if (Now > Unstick_Until + 5) Unstick_Count = 0;
	}
	if (Moving && Now - Still_Time > 1.5f && Now > Unstick_Until) {
		++Unstick_Count;
		Unstick_Until = Now + 0.6f + 0.2f * std::min(Unstick_Count, 5);
		Still_Time = Now;
		++Goal_Stuck;
		if (Ride || Unstick_Count % 3 != 1) {
			const Vector3 way = Wanted - Position;
			const float length = std::max(Flat(way), 0.1f);
			const float aside = (Unstick_Count % 2 ? 1 : -1) * (Ride ? 6 : 2) * (1 + Unstick_Count / 3);
			const float ahead = Ride ? 6 : 2;
			Sidestep = Position + Vector3((way.X * ahead - way.Y * aside) / length,
				(way.Y * ahead + way.X * aside) / length, 0);
			Sidestep_Until = Unstick_Until + (Ride ? 3 : 1.2f);
		}
		if (Unstick_Count <= 3 || Unstick_Count % 10 == 0)
			Log("stuck count=%d wanted=%.1f,%.1f,%.1f path=%d action=%d state=%d", Unstick_Count,
				Wanted.X, Wanted.Y, Wanted.Z, Path != NULL, int(Path_Action), int(Star->Get_Human_State()->Get_State()));
		if (Unstick_Count <= 6 || Unstick_Count % 10 == 0) Report_Obstacle();
		else Round_Count = 0;
		if (Round_Count) {
			Sidestep = Round[0];
			Sidestep_Until = Unstick_Until + (Ride ? 5 : 2.5f);
			Drop_Path();
		}
		if (Ride && Goal_Stuck == 5) {
			Leave_Ride = true;
			Log("leave_vehicle");
		}
	}
	if (Now >= Unstick_Until) return;
	if (!Ride && Unstick_Count % 3 == 1) {
		Pad.buttons |= PILOT_PAD_CROSS;	// a step or a low wall
	} else {
		Pad.lx = 128;
		Pad.ly = 255;	// back off, then go round
	}
	if (Unstick_Until - Now < Step * 1.5f) Drop_Path();
}

// ----------------------------------------------------------------- combat
// What a shot from the camera to this point meets first.
PhysClass *Pilot::First_Hit(const Vector3 &to, bool *clear)
{
	const Vector3 eye = CombatManager::Get_Camera()->Get_Transform().Get_Translation();
	PhysClass *own = Star->Peek_Physical_Object();
	PhysClass *ride = Ride ? Ride->Peek_Physical_Object() : NULL;
	own->Inc_Ignore_Counter();
	if (ride) ride->Inc_Ignore_Counter();
	CastResultStruct result;
	LineSegClass ray(eye, to);
	PhysRayCollisionTestClass test(ray, &result, BULLET_COLLISION_GROUP);
	PhysicsSceneClass::Get_Instance()->Cast_Ray(test);
	if (ride) ride->Dec_Ignore_Counter();
	own->Dec_Ignore_Counter();
	*clear = !result.StartBad && result.Fraction >= 0.999f;
	return result.StartBad ? NULL : test.CollidedPhysObj;
}

bool Pilot::Can_See(PhysicalGameObj *object)
{
	bool clear = false;
	PhysClass *phys = object->Peek_Physical_Object();
	if (object->As_SmartGameObj() || !phys->Peek_Model())
		return First_Hit(Middle(object), &clear) == phys || clear;
	// Scenery: find a part of it that a shot really hits.
	const Vector3 eye = CombatManager::Get_Camera()->Get_Transform().Get_Translation();
	if (object->Get_ID() == Spot_ID && First_Hit(eye + (Spot - eye) * 1.3f, &clear) == phys) return true;
	const AABoxClass box = phys->Peek_Model()->Get_Bounding_Box();
	Spot_ID = 0;
#if defined(__vita__)
	const int rays = 4;		// up to half a millisecond each
#else
	const int rays = 16;
#endif
	for (int i = 0; i < rays; ++i) {		// a few a frame, the middle first
		const int part = (Spot_Part++ + 62) % 125;
		const Vector3 at = box.Center + Vector3((part % 5 - 2) * 0.45f * box.Extent.X,
			(part / 5 % 5 - 2) * 0.45f * box.Extent.Y, (part / 25 - 2) * 0.45f * box.Extent.Z);
		if (First_Hit(eye + (at - eye) * 1.3f, &clear) != phys) continue;
		Spot_ID = object->Get_ID();
		Spot = at;
		return true;
	}
	return false;
}

// Damage per second against this target's armour, from the original tables.
float Weapon_Worth(WeaponClass *weapon, DamageableGameObj *enemy, float distance, float friends)
{
	struct Terminal : BuildingGameObjDef {
		static ArmorType Skin(const BuildingGameObjDef &building) { return building.*(&Terminal::MCTSkin); }
	};
	const AmmoDefinitionClass *ammo = WeaponManager::Find_Ammo_Definition(weapon->Get_Definition()->PrimaryAmmoDefID);
	if (!ammo || weapon->Get_Range() < distance) return 0;
	DefenseObjectClass *defense = enemy->Get_Defense_Object();
	const ArmorType armor = enemy->As_BuildingGameObj() ?
		Terminal::Skin(enemy->As_BuildingGameObj()->Get_Definition()) : defense->Get_Shield_Strength() > 0 ?
		ArmorType(defense->Get_Shield_Type()) : defense->Get_Skin();
	float damage = float(ammo->Damage) * std::max(1, int(ammo->SprayCount)) *
		ArmorWarheadManager::Get_Damage_Multiplier(armor, int(ammo->Warhead));
	// Beacons name a list to draw an explosion from, not an explosion: that one does not count here.
	const DefinitionClass *named = ammo->ExplosionDefID ?
		DefinitionMgrClass::Find_Definition(ammo->ExplosionDefID, false) : NULL;
	const ExplosionDefinitionClass *blast = named && named->Get_Class_ID() == CLASSID_DEF_EXPLOSION ?
		static_cast<const ExplosionDefinitionClass *>(named) : NULL;
	if (blast && blast->DamageStrength > 0) {
		if (distance < blast->DamageRadius + 3 || friends < blast->DamageRadius + 1) return 0;
		damage += blast->DamageStrength * ArmorWarheadManager::Get_Damage_Multiplier(armor, blast->DamageWarhead);
	}
	if (damage <= 0) return 0;
	if (float(ammo->Gravity) > 0 && float(ammo->Velocity) < 100) damage *= 0.2f;	// lobbed, and this aim is straight
	// Damage per second, reloading included. What a heavy shot does beyond the
	// enemy's health is lost, which keeps the heavy ammunition for whatever needs it.
	const float health = std::max(defense->Get_Health() + defense->Get_Shield_Strength(), 1.0f);
	const float shots = ceilf(health / damage);
	const WeaponDefinitionClass *def = weapon->Get_Definition();
	float seconds = shots / std::max(ammo->RateOfFire, 0.1f);
	const int clip = def->ClipSize;
	if (clip > 0) seconds += shots / clip * float(def->ReloadTime);
	// Scripts repair some buildings after every hit: only heavy hits outrun that.
	return health / seconds * (enemy->As_BuildingGameObj() ? std::min(damage / 100, 1.0f) : 1.0f);
}

// Damage per second of the best weapon carried, whichever is in hand.
float Pilot::Best_Worth(DamageableGameObj *enemy, float distance, WeaponClass **which)
{
	WeaponBagClass *bag = Star->Get_Weapon_Bag();
	float best = 0;
	for (int i = 1; bag && i < bag->Get_Count(); ++i) {
		WeaponClass *weapon = bag->Peek_Weapon(i);
		if (!weapon || !weapon->Does_Weapon_Exist() || weapon->Get_Total_Rounds() == 0) continue;
		const float worth = Weapon_Worth(weapon, enemy, distance, 1e9f);
		if (worth <= best) continue;
		best = worth;
		if (which) *which = weapon;
	}
	return best;
}

// How far the enemy's own weapon carries.
float Reach_Of(DamageableGameObj *enemy)
{
	SmartGameObj *smart = enemy->As_SmartGameObj();
	WeaponClass *weapon = smart ? smart->Get_Weapon() : NULL;
	return weapon ? weapon->Get_Range() : 0;
}

// Anti-aircraft sites never fire at a man, and what flies past is soon gone.
bool Menaces_Ground(DamageableGameObj *enemy)
{
	VehicleGameObj *vehicle = enemy->As_PhysicalGameObj() ? enemy->As_PhysicalGameObj()->As_VehicleGameObj() : NULL;
	return Reach_Of(enemy) > 0 && !strstr(Preset(enemy), "SAM_Site") &&
		!(vehicle && vehicle->Is_Aircraft());
}

// A rifle against a tank only wastes time and ammunition. Walk on. A gun that
// shoots back is worth more patience: passing it costs more than silencing it.
bool Pilot::Worth_Shooting(DamageableGameObj *enemy, float distance)
{
	return Seconds_To_Kill(enemy, distance) < (Menaces_Ground(enemy) ? 60 : 12);
}

// Rifles only scratch a tank; its gun is for tanks, launchers and fixed guns.
bool Pilot::Can_Break_Ride(DamageableGameObj *enemy)
{
	SmartGameObj *smart = enemy->As_SmartGameObj();
	WeaponClass *weapon = smart ? smart->Get_Weapon() : NULL;
	return Ride && weapon && Menaces_Ground(enemy) && Weapon_Worth(weapon, Ride, 20, 1e9f) > 5;
}

float Pilot::Seconds_To_Kill(DamageableGameObj *enemy, float distance)
{
	return Vigour(enemy) / std::max(Best_Worth(enemy, distance), 0.01f);
}

// Who is near when it hurts, and why nobody shoots back at him.
void Pilot::Log_Threats()
{
	for (SLNode<SmartGameObj> *node = GameObjManager::Get_Smart_Game_Obj_List()->Head();
			node; node = node->Next()) {
		SmartGameObj *object = node->Data();
		if (!object || object == Star || object == Ride || object->Is_Delete_Pending()) continue;
		const float distance = (Where(object) - Position).Length();
		const float health = object->Get_Defense_Object()->Get_Health();
		if (distance > 80 || health <= 0 || object->Get_Player_Type() == Star->Get_Player_Type()) continue;
		const bool seen = Can_See(object);
		if (!seen && distance > 30) continue;
		WeaponClass *weapon = NULL;
		const float worth = Best_Worth(object, distance, &weapon);
		Log("threat id=%d preset=%s distance=%.1f health=%.0f enemy=%d targetable=%d stealth=%d seen=%d reach=%.0f worth=%.1f with=%s speed=%.1f",
			object->Get_ID(), Preset(object), distance, health, object->Is_Enemy(Star), object->Is_Targetable(),
			object->Is_Stealthed(), seen, Reach_Of(object), worth, weapon ? weapon->Get_Name() : "-", Speed_Of(object).Length());
	}
}

DamageableGameObj *Pilot::Pick_Enemy()
{
	// The camera moves with the aim, so cover hides one target, then the other.
	// Stay with one for a moment instead of turning to and fro between them.
	const bool moving_on = Keep_Course() && !Ride;
	if (Target_ID && !moving_on && Now - Target_Seen < 0.7f) {
		PhysicalGameObj *kept = GameObjManager::Find_PhysicalGameObj(Target_ID);
		SmartGameObj *enemy = kept ? kept->As_SmartGameObj() : NULL;
		if (enemy && !Spared(Target_ID) && (!Ride || Can_Break_Ride(enemy)) && !enemy->Is_Delete_Pending() &&
			enemy->Get_Defense_Object()->Get_Health() > 0 &&
			enemy->Is_Enemy(Star) && !enemy->Is_Stealthed()) return enemy;
	}
	DamageableGameObj *best = NULL;
	float best_score = 1e9f;
	for (SLNode<SmartGameObj> *node = GameObjManager::Get_Smart_Game_Obj_List()->Head();
			node; node = node->Next()) {
		SmartGameObj *object = node->Data();
		if (!object || object == Star || object == Ride || object->Is_Delete_Pending()) continue;
		if (Spared(object->Get_ID())) continue;
		if (!object->Is_Enemy(Star) || object->Is_Stealthed() || !object->Is_Targetable()) continue;
		if (object->Get_Defense_Object()->Get_Health() <= 0) continue;
		SoldierGameObj *soldier = object->As_SoldierGameObj();
		if (soldier && (soldier->Is_Dead() || soldier->Is_Destroyed() || soldier->Is_In_Vehicle())) continue;
		VehicleGameObj *vehicle = object->As_VehicleGameObj();
		const float distance = (Where(object) - Position).Length();
		// Distant enemies beyond the bend should not steer the view away
		// from the route. Keep the ordinary line-of-sight check below.
		if (moving_on && object->Get_ID() != Victim_ID) {
			const Vector3 delta = Where(object) - Position;
			if (distance > 36.0f || (distance > 9.0f &&
				fabsf(Wrap(atan2f(delta.Y, delta.X) - Heading)) > 1.25f)) continue;
		}
		const float reach = Ride ? 120.0f : vehicle ? 50.0f : 70.0f;
		if (distance > reach) continue;
		const bool dangerous = Can_Break_Ride(object);
		if (Ride && !dangerous) {
			// The gun only covers what lies ahead; nobody turns the tank for a rifleman.
			const Vector3 front = Ride->Get_Transform().Get_X_Vector(), line = Where(object) - Position;
			if (fabsf(Wrap(atan2f(line.Y, line.X) - atan2f(front.Y, front.X))) > 0.6f) continue;
		}
		// On foot men first; in a tank whatever can break it. Whoever threatens a
		// companion comes before both.
		const float threat = Nearest_Friend(Where(object), Where(object), 30);
		float score = std::min(distance, threat) + (vehicle && !Ride ? 25 : Ride && !dangerous ? 40 : 0) - (object->Get_ID() == Target_ID ? 8 : 0);
		if (!soldier && !vehicle) score += 15;	// cameras and fixed guns
		if (score >= best_score || !Can_See(object)) continue;
		if (vehicle && !Ride && object->Get_ID() != Victim_ID && !Worth_Shooting(object, distance)) continue;
		best = object;
		best_score = score;
	}
	// The goal's own target, once nobody closer needs attention first.
	const int wanted_id = Now < Barrier_Until ? Barrier_ID : Victim_ID;
	ScriptableGameObj *wanted = wanted_id ? GameObjManager::Find_ScriptableGameObj(wanted_id) : NULL;
	DamageableGameObj *victim = wanted ? wanted->As_DamageableGameObj() : NULL;
	if (victim && victim->As_PhysicalGameObj() && best_score > 25 && !Spared(wanted_id) &&
		victim->Get_Defense_Object()->Get_Health() > 0 && Can_See(victim->As_PhysicalGameObj()))
		return victim;
	return best;
}

void Pilot::Manage_Weapon(DamageableGameObj *enemy, float distance)
{
	if (Ride) return;
	WeaponBagClass *bag = Star->Get_Weapon_Bag();
	WeaponClass *held = Star->Get_Weapon();
	if (!bag || Now < Next_Weapon_Press) return;
	int best = 0;
	float best_worth = 0;
	PhysicalGameObj *body = enemy ? enemy->As_PhysicalGameObj() : NULL;
	const Vector3 blast_at = body ? Aim_Point(body) : Position;
	const float friends = body ? Nearest_Friend(blast_at, blast_at) : 1e9f;
	for (int i = 1; enemy && i < bag->Get_Count(); ++i) {
		WeaponClass *weapon = bag->Peek_Weapon(i);
		if (!weapon || !weapon->Does_Weapon_Exist() || weapon->Get_Total_Rounds() == 0) continue;
		const int style = weapon->Get_Style();
		if (style == WEAPON_HOLD_STYLE_C4 || style == WEAPON_HOLD_STYLE_BEACON) continue;
		const float worth = Weapon_Worth(weapon, enemy, distance, friends) * (weapon == held ? 1.5f : 1);
		if (worth > best_worth) { best_worth = worth; best = i; }
	}
	if (best && bag->Get_Index() != best) {
		Pad.buttons |= bag->Get_Index() < best ? PILOT_PAD_RIGHT : PILOT_PAD_LEFT;
		Next_Weapon_Press = Now + 0.5f;
		return;
	}
	if (!held || held->Is_Reloading() || !held->Is_Reload_OK()) return;
	const int clip = held->Get_Definition()->ClipSize;
	if (held->Get_Clip_Rounds() == 0 || (!Fighting && held->Get_Clip_Rounds() * 2 < clip)) {
		Pad.buttons |= PILOT_PAD_SQUARE;
		Next_Weapon_Press = Now + 0.5f;
	}
}

void Pilot::Fight()
{
	DamageableGameObj *enemy = Pick_Enemy();
	Fighting = enemy != NULL;
	if (!enemy) {
		if (Target_ID && Now - Target_Seen > 2) Target_ID = 0;
		Manage_Weapon(NULL, 0);
		return;
	}
	PhysicalGameObj *body = enemy->As_PhysicalGameObj();
	if (enemy->Get_ID() != Target_ID) {
		Log("engage id=%d preset=%s distance=%.1f health=%.0f", enemy->Get_ID(), Preset(enemy),
			(Where(enemy) - Position).Length(), enemy->Get_Defense_Object()->Get_Health());
		Target_ID = enemy->Get_ID();
		Stand = Position;
		Stand_Time = Now;
		Stand_Health = Last_Health;
		Target_Health = Vigour(enemy);
		Useless = 0;
	}
	const bool visible = Can_See(body);
	if (visible) Target_Seen = Now;
	if (Vigour(enemy) < Target_Health) {	// it works: give it more time
		Target_Health = Vigour(enemy);
		if (Last_Health > Stand_Health - 40) Stand_Time = Now;
	}
	Enemy_Position = Where(enemy);
	const Vector3 aim = Aim_Point(body);
	const float distance = (aim - Position).Length();
	// The view follows two frames behind; aim where the enemy will be by then.
	const Vector3 went = aim - Last_Aim;
	if (Aimed_ID == Target_ID && went.Length() < 15 * Step) Enemy_Way += (went - Enemy_Way) * 0.4f;
	else Enemy_Way = Vector3(0, 0, 0);
	Last_Aim = aim;
	Aimed_ID = Target_ID;
	Look_At(aim + Enemy_Way * 2.0f, visible);
	Manage_Weapon(enemy, distance);
	const Vector3 eye = CombatManager::Get_Camera()->Get_Transform().Get_Translation();
	const Vector3 line = aim - eye;
	float off = std::max(fabsf(Wrap(atan2f(line.Y, line.X) - Heading)) * cosf(Pitch),
		fabsf(atan2f(line.Z, Flat(line)) - Pitch));
	if (Ride && CombatManager::Get_Camera()->Is_2D_Targeting()) {
		// Both the crosshair and the barrel, which follows it slowly, must point there.
		Vector3 crosshair;
		CombatManager::Get_Camera()->Un_Project(crosshair, CombatManager::Get_Camera()->Get_Camera_Target_2D_Offset());
		const Matrix3D &muzzle = Ride->Get_Muzzle(0);
		off = std::max(Angle(crosshair - eye, line), Angle(muzzle.Get_X_Vector(), aim - muzzle.Get_Translation()) - 0.03f);
	}
	const float size = enemy->As_VehicleGameObj() ? 1.5f : 0.45f;
	const float limit = std::max(0.01f, size / std::max(line.Length(), 1.0f));
	const bool on_target = off < limit;
	WeaponClass *weapon = Ride ? Ride->Get_Weapon() : Star->Get_Weapon();
	Fight_Time += Step;
	(!visible ? Unseen_Time : !on_target ? Aim_Time : !weapon || weapon->Get_Clip_Rounds() == 0 ? Reload_Time : Fire_Time) += Step;
	// Friendly fire counts in the campaign, and a miss flies on behind the target.
	Vector3 far_end = line;
	far_end.Normalize();
	const float friends = Nearest_Friend(eye, eye + far_end * (line.Length() + 6));
	if (Now - Stand_Time > 4 && Now >= Next_Duel_Report) {		// no effect yet: why?
		Log("duel id=%d distance=%.1f health=%.0f seen=%d off=%.3f limit=%.3f friend=%.1f weapon=%s clip=%d rounds=%d worth=%.1f rx=%d ry=%d heading=%.2f turn_rate=%.2f",
			Target_ID, distance, Vigour(enemy), visible, off, limit, friends, weapon ? weapon->Get_Name() : "-",
			weapon ? weapon->Get_Clip_Rounds() : 0, weapon ? weapon->Get_Total_Rounds() : 0,
			weapon ? Weapon_Worth(weapon, enemy, distance, friends) : 0, Pad.rx, Pad.ry, Heading, Turn_Rate);
		Next_Duel_Report = Now + 2;
	}
	if (!visible || !on_target) return;
	Held_Fire = friends < 0.8f;
	if (Held_Fire) return;
	Pad.buttons |= PILOT_PAD_RTRIGGER;
	// The view may be free while the muzzle is behind an edge: fire without any
	// effect means another place, as a player would try.
	const float strength = enemy->Get_Defense_Object()->Get_Health() + enemy->Get_Defense_Object()->Get_Shield_Strength();
	if (strength != Last_Strength) Useless = 0;
	Last_Strength = strength;
	if (weapon && (Ride || weapon->Get_Clip_Rounds() != 0)) Useless += Step;
	if (Useless < 5) return;
	Log("no_effect id=%d distance=%.1f", Target_ID, distance);
	Spares[Target_ID] = {Position, Where(enemy), Now};
	Spared_Until = Now + 3;
	Target_ID = 0;
	Useless = 0;
}

// The same two places give the same result: try again once one of them has changed.
bool Pilot::Spared(int id)
{
	const auto spare = Spares.find(id);
	if (spare == Spares.end()) return false;
	const float waited = Now - spare->second.since;
	if (waited < 3) return true;
	PhysicalGameObj *object = GameObjManager::Find_PhysicalGameObj(id);
	if (object && waited < 30 && (Position - spare->second.from).Length() < 1 &&
		(Where(object) - spare->second.at).Length() < 1) return true;
	Spares.erase(spare);
	return false;
}

// How close the line passes to somebody who must not be hit.
float Pilot::Nearest_Friend(const Vector3 &from, const Vector3 &to, float around)
{
	float nearest = 1e9f;
	const Vector3 line = to - from;
	const float square = std::max(line.Length2(), 0.01f);
	for (SLNode<SmartGameObj> *node = GameObjManager::Get_Smart_Game_Obj_List()->Head(); node; node = node->Next()) {
		SmartGameObj *object = node->Data();
		if (!object || object == Star || object == Ride || object->Is_Delete_Pending() || object->Is_Enemy(Star) ||
			object->Get_Player_Type() != Star->Get_Player_Type() || object->Get_Defense_Object()->Get_Health() <= 0) continue;
		const Vector3 at = object->Get_Bullseye_Position();
		if ((at - Position).Length() > around) continue;
		const float along = Vector3::Dot_Product(at - from, line) / square;
		nearest = std::min(nearest, (from + line * std::min(std::max(along, 0.0f), 1.0f) - at).Length());
	}
	return nearest;
}

// Waiting for something: join the fight instead of standing at its edge.
void Pilot::Hunt(float reach)
{
	if (Fighting || Now - Target_Seen < 2 || Now < Hunt_Pause) return;
	if (Path_Failures > 2) {	// it is somewhere nobody can walk to
		Hunt_Pause = Now + 15;
		Path_Failures = 0;
		Drop_Path();
		return;
	}
	SmartGameObj *prey = NULL;
	float nearest = reach;
	for (SLNode<SmartGameObj> *node = GameObjManager::Get_Smart_Game_Obj_List()->Head();
			node; node = node->Next()) {
		SmartGameObj *object = node->Data();
		if (!object || object->Is_Delete_Pending() || !object->Is_Enemy(Star) || object->Is_Stealthed()) continue;
		SoldierGameObj *soldier = object->As_SoldierGameObj();
		if (!soldier || soldier->Is_Dead() || soldier->Is_Destroyed() || soldier->Is_In_Vehicle()) continue;
		const float distance = (Where(object) - Position).Length();
		if (distance < nearest) { nearest = distance; prey = object; }
	}
	if (prey) Go_To(Where(prey), 3);
}

// The game ignores a key card its owner already has, and scripts wait for the
// pickup. Near such a card the player goes without the key, so it can be taken.
void Pilot::Lend_Keys()
{
	struct Card : PowerUpGameObjDef {
		static int Key(const PowerUpGameObjDef &card) { return card.*(&Card::GrantKey); }
	};
	int near_by = 0;
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		PhysicalGameObj *object = node->Data()->As_PhysicalGameObj();
		PowerUpGameObj *card = object ? object->As_PowerUpGameObj() : NULL;
		if (!card || card->Is_Delete_Pending()) continue;
		const int key = Card::Key(card->Get_Definition());
		if (key > 0 && key < 31 && (Where(card) - Position).Length() < 5) near_by |= 1 << key;
	}
	for (int key = 1; key < 31; ++key) {
		const int bit = 1 << key;
		// A route-excluded key was never lent. Walking away cannot grant it.
		if (Keys_Not & bit) continue;
		if ((near_by & bit) && !(Keys_Lent & bit)) {
			Keys_Lent |= bit;
			if (!Star->Has_Key(key)) continue;
			Star->Remove_Key(key);
			Log("assist key %d withheld for pickup", key);
		} else if (!(near_by & bit) && (Keys_Lent & bit)) {
			Keys_Lent &= ~bit;
			if (Star->Has_Key(key)) continue;
			Star->Give_Key(key);
			Log("assist key %d returned", key);
		}
	}
}

// Give back what assisted play switched off.
void Pilot::Make_Mortal(bool player)
{
	SoldierGameObj *star = CombatManager::Get_The_Star();
	if (player && star) star->Get_Defense_Object()->Set_Can_Object_Die(true);
	PhysicalGameObj *object = Kept_Alive ? GameObjManager::Find_PhysicalGameObj(Kept_Alive) : NULL;
	if (object) object->Get_Defense_Object()->Set_Can_Object_Die(true);
	Kept_Alive = 0;
}

// Help for assisted runs. Damage dealt stays the game's own.
void Pilot::Assist()
{
	if (!Armed) {
		Armed = true;
		Keys_Lent = 0;
		Star->Give_All_Weapons();
		// A developers' weapon no player can find; it would prove nothing.
		if (WeaponBagClass *all = Star->Get_Weapon_Bag())
			for (int i = all->Get_Count() - 1; i > 0; --i)
				if (all->Peek_Weapon(i) && !strcmp(all->Peek_Weapon(i)->Get_Definition()->Get_Name(), "Weapon_UltimateWeapon"))
					all->Remove_Weapon(i);
		Log("assist all_weapons");
		Log("assist unlimited_ammunition");
		Log("assist cannot_die player");
		for (int key = 1; key <= 15; ++key) {
			if (Star->Has_Key(key)) continue;
			if (Keys_Not & (1 << key)) { Log("assist key %d left_out", key); continue; }
			Star->Give_Key(key);
			Log("assist key %d", key);
		}
	}
	Lend_Keys();
	if (!Ride && Kept_Alive) Make_Mortal(false);
	WeaponBagClass *bag = Star->Get_Weapon_Bag();
	for (int i = 1; bag && i < bag->Get_Count(); ++i) {
		WeaponClass *weapon = bag->Peek_Weapon(i);
		if (weapon && weapon->Does_Weapon_Exist() && weapon->Get_Inventory_Rounds() >= 0)
			weapon->Set_Inventory_Rounds(-1);
	}
	if (Ride && Ride->Get_ID() != Kept_Alive) {
		Make_Mortal(false);
		Kept_Alive = Ride->Get_ID();
		Log("assist cannot_die vehicle=%d", Kept_Alive);
	}
	DefenseObjectClass *bodies[] = {Star->Get_Defense_Object(), Ride ? Ride->Get_Defense_Object() : NULL};
	for (DefenseObjectClass *body : bodies) {
		if (!body || body->Get_Health() <= 0) continue;
		body->Set_Can_Object_Die(false);	// still feels and reports every hit
		const float missing = body->Get_Health_Max() - body->Get_Health();
		const float armour = body->Get_Shield_Strength_Max() - body->Get_Shield_Strength();
		if (missing > 0) body->Set_Health(body->Get_Health_Max());
		if (armour > 0) body->Set_Shield_Strength(body->Get_Shield_Strength_Max());
		Restored += std::max(missing, 0.0f) + std::max(armour, 0.0f);
	}
}

// Next to the goal's target, on ground the engine itself accepts.
bool Pilot::Teleport_To_Goal()
{
	const Goal &goal = Goals[Current];
	Vector3 to;
	if (!strcmp(goal.verb, "at")) {
		if (sscanf(goal.target, "%f %f %f", &to.X, &to.Y, &to.Z) != 3) return false;
	} else {
		if (!strncmp(goal.verb, "until-", 6) || !strcmp(goal.verb, "wait") || !strcmp(goal.verb, "ride") ||
			!strcmp(goal.verb, "exit")) return false;
		ScriptableGameObj *object = Goal_Object ? GameObjManager::Find_ScriptableGameObj(Goal_Object) : Find(goal.target);
		if (!object) return false;
		to = Where(object);
		if (object->As_BuildingGameObj() && Terminal_Of == object->Get_ID()) to = Terminal;
		if (ScriptZoneGameObj *zone = object->As_ScriptZoneGameObj()) {
			const OBBoxClass &box = zone->Get_Bounding_Box();
			to = box.Center;
			to.Z -= box.Extent.Z * 0.5f;
		}
	}
	PhysicalGameObj *body = Ride ? static_cast<PhysicalGameObj *>(Ride) : Star;
	MoveablePhysClass *phys = body->Peek_Physical_Object()->As_MoveablePhysClass();
	if (!phys) return false;
	const Vector3 from = Position;
	for (int i = 0; i < 80; ++i) {
		// First within reach and on the target's own floor, then anywhere near.
		const bool close = i < 40 && !Ride;
		const float angle = i * 2.4f;
		const float away = close ? 0.5f + i * 0.035f : (i % 40) * (Ride ? 0.5f : 0.15f);
		Matrix3D place = body->Get_Transform();
		place.Set_Translation(to + Vector3(cosf(angle) * away, sinf(angle) * away, (i % 4) * (close ? 0.25f : 0.75f)));
		Matrix3D stand = place;
		if (Ride ? !phys->Can_Teleport(place) : !phys->Can_Teleport_And_Stand(place, &stand)) continue;
		if (!Ride && place.Get_Translation().Z - stand.Get_Translation().Z > 4.9f) continue;	// no ground found
		if (close && fabsf(stand.Get_Translation().Z - to.Z) > 1.0f) continue;
		CastResultStruct ground;	// never into a hole in the level
		LineSegClass down(stand.Get_Translation() + Vector3(0, 0, 0.5f), stand.Get_Translation() - Vector3(0, 0, 4));
		PhysRayCollisionTestClass floor(down, &ground, TERRAIN_ONLY_COLLISION_GROUP);
		PhysicsSceneClass::Get_Instance()->Cast_Ray(floor);
		if (ground.Fraction >= 1) continue;
		body->Set_Transform(stand);
		const Vector3 now = stand.Get_Translation();
		++Teleports;
		Log("assist teleport from %.1f,%.1f,%.1f to %.1f,%.1f,%.1f goal=%d reason=%s", from.X, from.Y, from.Z,
			now.X, now.Y, now.Z, Current + 1, Path_Failures ? "no_path" : Goal_Stuck ? "stuck" : "time");
		Position = Still_Position = now;
		return true;
	}
	Log("assist teleport_refused to %.1f,%.1f,%.1f goal=%d", to.X, to.Y, to.Z, Current + 1);
	return false;
}

// Something else each time: back off and come again, clear the area, then a
// different approach. False once nothing is left to try.
bool Pilot::Recover()
{
	Report("goal_blocked");
	++Attempt;
	Best_Gap = 1e9f;
	Best_Gap_Time = Now;
	if (Assisted && Aided && Attempt == 2) {
		if (Teleport_To_Goal()) {
			Drop_Path();
			Path_Failures = Goal_Stuck = 0;
			Goal_Start = Now;
			return true;
		}
		Attempt = 3;
	}
	if (Assisted && Aided && Attempt >= 3) {
		++Skips;
		Log("assist skip goal=%d %s %s", Current + 1, Goals[Current].verb, Goals[Current].target);
		Skip_Goal = true;
		return ++Skipped_In_A_Row < 4;
	}
	if (Attempt > 4) return false;
	Drop_Path();
	Path_Failures = 0;
	Goal_Start = Now;
	Detour = Goal_Origin;
	if (Attempt >= 3) {
		const float angle = Attempt * 2.4f + Heading;
		Detour = Position + Vector3(cosf(angle) * 15, sinf(angle) * 15, 0);
	}
	Detour_Until = Now + 20;
	Log("recover attempt=%d detour=%.1f,%.1f,%.1f", Attempt, Detour.X, Detour.Y, Detour.Z);
	return true;
}

// A building falls through its master control terminal, as in the original.
bool Pilot::Attack_Building(BuildingGameObj *building)
{
	PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
	if (Terminal_Of != building->Get_ID()) {
		Terminal_Of = building->Get_ID();
		building->Get_Position(&Terminal);
		const char *name = "";
		RefPhysListIterator it = scene->Get_Static_Object_Iterator();
		for (it.First(); !it.Is_Done(); it.Next()) {
			StaticPhysClass *part = it.Peek_Obj()->As_StaticPhysClass();
			if (!part || part->Get_Factory().Chunk_ID() != PHYSICS_CHUNKID_BUILDINGAGGREGATE ||
				!static_cast<BuildingAggregateClass *>(part)->Is_MCT()) continue;
			CombatPhysObserverClass *owner = static_cast<CombatPhysObserverClass *>(part->Get_Observer());
			if (!owner || owner->As_BuildingGameObj() != building) continue;
			Terminal = part->Peek_Model()->Get_Bounding_Box().Center;
			name = part->Peek_Model()->Get_Name();
		}
		Log("terminal building=%d mesh=%s at=%.1f,%.1f,%.1f health=%.0f", Terminal_Of, *name ? name : "none",
			Terminal.X, Terminal.Y, Terminal.Z, building->Get_Defense_Object()->Get_Health());
	}
	const Vector3 eye = CombatManager::Get_Camera()->Get_Transform().Get_Translation();
	const float distance = (Terminal - Position).Length();
	CastResultStruct result;
	LineSegClass ray(eye, Terminal);
	PhysRayCollisionTestClass test(ray, &result, BULLET_COLLISION_GROUP);
	PhysClass *own = Star->Peek_Physical_Object();
	own->Inc_Ignore_Counter();
	scene->Cast_Ray(test);
	own->Dec_Ignore_Counter();
	const bool clear = !result.StartBad && result.Fraction * (Terminal - eye).Length() > (Terminal - eye).Length() - 1;
	if (Now >= Next_Use_Report) {
		Next_Use_Report = Now + 10;
		PhysClass *before = test.CollidedPhysObj;
		Log("terminal building=%d distance=%.1f clear=%d fighting=%d health=%.0f before=%s gap=%.2f", Terminal_Of, distance,
			int(clear), int(Fighting), building->Get_Defense_Object()->Get_Health(),
			before && before->Peek_Model() ? before->Peek_Model()->Get_Name() : "-", (1 - result.Fraction) * (Terminal - eye).Length());
	}
	if (!clear || distance > 8) {
		Go_To(Terminal, 2);
		return false;
	}
	// Some buildings send guards without end: alternate.
	if (Fighting && fmodf(Now - Goal_Start, 12) < 5) return false;
	Pad.buttons &= ~PILOT_PAD_RTRIGGER;
	Look_At(Terminal);
	Manage_Weapon(building, distance);
	const Vector3 line = Terminal - eye;
	if (fabsf(Wrap(atan2f(line.Y, line.X) - Heading)) < 0.06f && fabsf(atan2f(line.Z, Flat(line)) - Pitch) < 0.06f)
		Pad.buttons |= PILOT_PAD_RTRIGGER;
	return false;
}

// A spot on the player's own level from which a target on another level is in
// the open. Keeps one for a few seconds, targets like to walk along.
bool Pilot::Find_Vantage(PhysicalGameObj *victim, Vector3 &place)
{
	const Vector3 target = Middle(victim);
	if (fabsf(Where(victim).Z - Position.Z) < 2.5f || Flat(target - Position) > 25) return false;
	// The way to the target comes first, and a spot that shows nothing is no use.
	if (Now < Vantage_Pause || Now - Goal_Start < 20) return false;
	if (Now - Vantage_Time < 4 || Vantage_Reached >= 0) {
		if (Flat(Vantage - Position) > 1.2f) Vantage_Reached = -1;
		else if (Vantage_Reached < 0) Vantage_Reached = Now;
		else if (Now - Vantage_Reached > 1.5f && !Can_See(victim)) {
			Log("vantage_blind");
			Vantage_Reached = -1;
			Vantage_Pause = Now + 30;
			Drop_Path();
			return false;
		}
		place = Vantage;
		return true;
	}
	const Vector3 eye = CombatManager::Get_Camera()->Get_Transform().Get_Translation();
	const float height = eye.Z - Position.Z;
	PhysClass *own = Star->Peek_Physical_Object(), *body = victim->Peek_Physical_Object();
	float best = 1e9f;
	own->Inc_Ignore_Counter();
	for (int i = 0; i < 48; ++i) {
		const float angle = i * 0.785f, away = 8.0f + (i / 8) * 3.0f;
		const Vector3 spot(target.X + cosf(angle) * away, target.Y + sinf(angle) * away, Position.Z);
		const float walk = Flat(spot - Position);
		if (walk >= best) continue;
		// It must have a floor at this level, and nothing between it and the target.
		CastResultStruct floor;
		LineSegClass down(spot + Vector3(0, 0, 1), spot - Vector3(0, 0, 1.5f));
		PhysRayCollisionTestClass ground(down, &floor, SOLDIER_COLLISION_GROUP);
		PhysicsSceneClass::Get_Instance()->Cast_Ray(ground);
		if (floor.StartBad || floor.Fraction >= 1) continue;
		// Past the edge of a balcony one line may just pass where the next shot does not.
		bool open = true;
		for (float up : {0.0f, 0.5f, -0.4f}) {
			CastResultStruct sight;
			LineSegClass line(spot + Vector3(0, 0, height), target + Vector3(0, 0, up));
			PhysRayCollisionTestClass view(line, &sight, BULLET_COLLISION_GROUP);
			PhysicsSceneClass::Get_Instance()->Cast_Ray(view);
			open = open && !sight.StartBad && (sight.Fraction >= 0.999f || view.CollidedPhysObj == body);
		}
		if (!open) continue;
		best = walk;
		Vantage = spot;
	}
	own->Dec_Ignore_Counter();
	if (best > 1e8f) return false;
	Vantage_Time = Now;
	Log("vantage at=%.1f,%.1f,%.1f target=%.1f,%.1f,%.1f", Vantage.X, Vantage.Y, Vantage.Z, target.X, target.Y, target.Z);
	place = Vantage;
	return true;
}

// Tiberium burns whoever stands on it, some 15 points a second. Only walk through.
bool Pilot::On_Tiberium()
{
	if (Ride || !Star->Peek_Human_Phys()) return false;
	const int surface = Star->Peek_Human_Phys()->Get_Contact_Surface_Type();
	return surface == SURFACE_TYPE_TIBERIUM_FIELD || surface == SURFACE_TYPE_TIBERIUM_WATER ||
		surface == SURFACE_TYPE_TIBERIUM_WATER_PERMEABLE;
}

// An enemy vehicle that touches a man at speed kills him at once. Step out of
// its way, across its course, before it is there.
bool Pilot::Dodge()
{
	if (Ride || Path_Action != PathClass::ACTION_NONE || Star->Is_On_Ladder()) return false;
	for (SLNode<SmartGameObj> *node = GameObjManager::Get_Smart_Game_Obj_List()->Head(); node; node = node->Next()) {
		VehicleGameObj *vehicle = node->Data() ? node->Data()->As_VehicleGameObj() : NULL;
		if (!vehicle || vehicle->Is_Delete_Pending() || vehicle->Is_Aircraft() || !vehicle->Is_Enemy(Star)) continue;
		Vector3 gap = Position - Where(vehicle), course = Speed_Of(vehicle);
		if (fabsf(gap.Z) > 4 || gap.Length() > 25) continue;
		gap.Z = course.Z = 0;
		const float speed = course.Length();
		if (speed < 1.5f) continue;
		course /= speed;
		const float ahead = Vector3::Dot_Product(gap, course);	// how far it still has to come
		if (ahead < 0 || ahead > 6 + speed * 1.5f) continue;
		Vector3 aside = gap - course * ahead;
		if (aside.Length() > 4.5f) continue;
		if (aside.Length() < 0.3f) aside = Vector3(-course.Y, course.X, 0);
		aside.Normalize();
		if (Now - Dodge_Time > 2) Log("dodge id=%d preset=%s speed=%.1f ahead=%.1f", vehicle->Get_ID(), Preset(vehicle), speed, ahead);
		Dodge_Time = Now;
		Move_Towards(Position + aside * 4.0f, false);
		Moving = false;
		return true;
	}
	return false;
}

// Stand and fight for a while instead of walking on under fire. Keep moving
// from side to side, and away from flames.
void Pilot::Evade()
{
	WeaponClass *weapon = Star->Get_Weapon();
	const char *verb = Out_Of_Goals() ? "" : Goals[Current].verb;
	if (Keep_Course() || (Assisted && Aided)) return;
	if (Ride) {
		// Stop for whatever can hurt a tank and shoot it down before driving on.
		ScriptableGameObj *object = Fighting && Target_ID ? GameObjManager::Find_ScriptableGameObj(Target_ID) : NULL;
		DamageableGameObj *enemy = object ? object->As_DamageableGameObj() : NULL;
		if (!enemy || !Ride->Get_Weapon() || !Can_Break_Ride(enemy) ||
			Now - Target_Seen > 1 || Now - Stand_Time > 10) return;	// the barrel lies lower than the eye
		const Vector3 front = Ride->Get_Transform().Get_X_Vector(), line = Enemy_Position - Position;
		const float turn = Wrap(atan2f(line.Y, line.X) - atan2f(front.Y, front.X));
		Pad.lx = fabsf(turn) < 0.3f ? 128 : static_cast<unsigned char>(128 - WWMath::Clamp(turn * 2.0f, -1, 1) * 127);
		Pad.ly = 128;
		Moving = false;
		return;
	}
	if (!Fighting || On_Tiberium() || !weapon || Path_Action != PathClass::ACTION_NONE || Star->Is_On_Ladder() ||
		!strcmp(verb, "ride") || !strcmp(verb, "board") || (!strcmp(verb, "escort") && !Held_Fire) ||
		Now - Stand_Time > 12) return;
	// Reinforcements may never end; a fixed gun does.
	SmartGameObj *gun = Target_ID ? GameObjManager::Find_SmartGameObj(Target_ID) : NULL;
	if (Stood > 40 && !(gun && gun->As_VehicleGameObj())) return;
	Vector3 away = Position - Enemy_Position;
	const float distance = away.Length();
	if (distance > weapon->Get_Range()) return;
	if (!Assisted && !Sidestep_Window.Active(Now)) return;
	away.Z = 0;
	away.Normalize();
	const Vector3 side(-away.Y, away.X, 0);
	const float offset = Vector3::Dot_Product(Position - Stand, side);
	if (Now > Evade_Turn || offset * Evade_Side > 2.0f) {
		if (offset * Evade_Side > 0 || Now > Evade_Turn) Evade_Side = -Evade_Side;
		Evade_Turn = Now + 0.7f;
	}
	Vector3 step = side * float(Evade_Side);
	// Give ground, unless somebody is left behind by it.
	if (distance < 14 && Flat(Position - Stand) < 6 && Nearest_Friend(Position, Position) > 30) step += away;
	// Not over an edge.
	const bool floor = Floor_Under(Position + step * 1.5f);
	Stood += Step;
	Moving = false;
	if (!floor) {
		Evade_Side = -Evade_Side;
		Pad.lx = Pad.ly = 128;
		return;
	}
	Move_Towards(Position + step * 2.0f, false);
	Moving = false;		// not travelling: standing still here is no obstacle
}

// Something to stand on, at most a step lower.
bool Pilot::Floor_Under(const Vector3 &place)
{
	CastResultStruct floor;
	LineSegClass down(place + Vector3(0, 0, 1), place - Vector3(0, 0, 1.2f));
	PhysRayCollisionTestClass ground(down, &floor, SOLDIER_COLLISION_GROUP);
	Star->Peek_Physical_Object()->Inc_Ignore_Counter();
	PhysicsSceneClass::Get_Instance()->Cast_Ray(ground);
	Star->Peek_Physical_Object()->Dec_Ignore_Counter();
	return floor.StartBad || floor.Fraction < 1;
}

PowerUpGameObj *Pilot::Pick_Pickup()
{
	DefenseObjectClass *own = Star->Get_Defense_Object();
	const bool weak = own->Get_Health() < own->Get_Health_Max() * 0.6f;
	PowerUpGameObj *best = NULL;
	int rounds = 0;		// for anything better than the sidearm, which never runs out
	WeaponBagClass *bag = Star->Get_Weapon_Bag();
	for (int i = 1; bag && i < bag->Get_Count(); ++i) {
		WeaponClass *weapon = bag->Peek_Weapon(i);
		if (weapon && weapon->Does_Weapon_Exist()) rounds += std::max(0, weapon->Get_Total_Rounds());
	}
	const bool dry = rounds < 60;
	float nearest = weak || dry ? 45.0f : 15.0f;
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		PhysicalGameObj *body = node->Data()->As_PhysicalGameObj();
		PowerUpGameObj *pickup = body ? body->As_PowerUpGameObj() : NULL;
		if (!pickup || pickup->Is_Delete_Pending()) continue;
		const Vector3 gap = Where(pickup) - Position;
		const bool big = weak && pickup->Get_Definition().Get_Grant_Weapon_ID() == 0;	// worth a climb
		if (gap.Length() >= nearest || fabsf(gap.Z) > (big ? 9.0f : 2.5f)) continue;
		bool ignored = false;
		for (int i = 0; i < std::min(Ignored_Count, 32); ++i) ignored |= Ignored[i] == pickup->Get_ID();
		if (ignored) continue;
		StringClass name(Preset(pickup));
		strlwr(name.Peek_Buffer());
		const int weapon = pickup->Get_Definition().Get_Grant_Weapon_ID();
		if (strstr(name, "health") || strstr(name, "medical")) {
			if (!strstr(name, "upgrade") && (own->Get_Health() >= own->Get_Health_Max() || (!weak && gap.Length() >= 15))) continue;
		} else if (gap.Length() >= (dry && weapon ? 45 : 15)) {
			continue;
		} else if (strstr(name, "armor")) {
			if (!strstr(name, "upgrade") && own->Get_Shield_Strength() >= own->Get_Shield_Strength_Max()) continue;
		} else if (weapon && Star->Get_Weapon_Bag()->Is_Weapon_Owned(weapon) &&
			Star->Get_Weapon_Bag()->Is_Ammo_Full(weapon)) {
			continue;
		}
		best = pickup;
		nearest = gap.Length();
	}
	return best;
}

bool Pilot::Collect()
{
	if (!Out_Of_Goals() && (Goals[Current].direct || Goals[Current].skip_pickups)) {
		// Combat can advance a goal with an earlier pickup still queued.
		if (Pickup_ID) {
			Log("pickup_deferred id=%d", Pickup_ID);
			Pickup_ID = 0;
			Drop_Path();
			Path_Time = -100;
			Path_Failures = 0;
		}
		return false;
	}
	const char *verb = Out_Of_Goals() ? "" : Goals[Current].verb;
	if (Fighting) Pickup_Time += Step;	// not walking towards it
	// Finish a directed jump before steering toward an optional pickup.
	if (Fighting || Ride || On_Tiberium() || Path_Action != PathClass::ACTION_NONE || Star->Is_On_Ladder() ||
		!strcmp(verb, "jump") || !strcmp(verb, "ride") || !strcmp(verb, "board") ||
		!strcmp(verb, "escort") || !strcmp(verb, "with") || Now - Target_Seen < 1) return false;
	ScriptableGameObj *object = Pickup_ID ? GameObjManager::Find_ScriptableGameObj(Pickup_ID) : NULL;
	if (Pickup_ID && !object) {
		Log("pickup_taken id=%d", Pickup_ID);
		Pickup_ID = 0;
		Drop_Path();
	}
	if (!object) {
		PowerUpGameObj *pickup = Pick_Pickup();
		if (!pickup) return false;
		object = pickup;
		Pickup_ID = pickup->Get_ID();
		Pickup_Time = Now;
		Pickup_Origin = Position;
		Pickup_Still = 0;
		Pickup_Limit = 10 + (Where(pickup) - Position).Length() * 0.5f;
		Log("pickup id=%d preset=%s distance=%.1f", Pickup_ID, Preset(pickup), (Where(pickup) - Position).Length());
		Drop_Path();
		Path_Time = -100;
		Path_Failures = 0;
	} else if ((Position - Pickup_Origin).Length2() >= 0.6f * 0.6f) {
		// A climb or a walk around a corner can lead away from the pickup.
		Pickup_Origin = Position;
		Pickup_Still = 0;
	} else {
		// The path can end against a wall. Only count active collection
		// time and never let one slow frame exhaust the entire allowance.
		Pickup_Still += std::min(Step, 0.1f);
	}
	const bool blocked = !Assisted && Pickup_Still >= 2.5f;
	if (!blocked) Go_To(Where(object), 0.1f);
	if (blocked || Now - Pickup_Time > Pickup_Limit) {
		Log("pickup_ignored id=%d blocked=%d", Pickup_ID, int(blocked));
		Ignored[Ignored_Count++ % 32] = Pickup_ID;
		Pickup_ID = 0;
		Drop_Path();
		if (blocked) {
			Exploring = false;
			Trail.clear();
			Sidestep_Until = Unstick_Until = 0;
			Path_Time = -100;
			Path_Failures = Unstick_Count = 0;
		}
	}
	return !blocked;
}

// ------------------------------------------------------------------ goals
ScriptableGameObj *Pilot::Find(const char *name)
{
	if (*name && !name[strspn(name, "0123456789")])
		return GameObjManager::Find_ScriptableGameObj(atoi(name));
	ScriptableGameObj *best = NULL;
	float nearest = 1e9f;
	for (SLNode<BaseGameObj> *node = GameObjManager::Get_Game_Obj_List()->Head(); node; node = node->Next()) {
		ScriptableGameObj *object = node->Data()->As_ScriptableGameObj();
		if (!object || object->Is_Delete_Pending()) continue;
		bool match = !stricmp(Preset(object), name);
		const GameObjObserverList &observers = object->Get_Observers();
		for (int i = 0; !match && i < observers.Count(); ++i) {
			const char *script = observers[i]->Get_Name();
			match = script && !stricmp(script, name);
		}
		const float distance = match ? (Where(object) - Position).Length() : 0;
		if (match && distance < nearest) { nearest = distance; best = object; }
	}
	return best;
}

// Zone centres can float above ground. Aim for the floor of the box.
Vector3 Pilot::Zone_Floor(ScriptZoneGameObj *zone, float height)
{
	const OBBoxClass &box = zone->Get_Bounding_Box();
	Vector3 floor = box.Center;
	floor.Z = std::max(box.Center.Z - box.Extent.Z, std::min(height, box.Center.Z));
	return floor;
}

// A car can arrive at the boarding floor just as the player steps inside.
// Lift steering then walks out on that same floor. Only retry a nearby,
// explicit boarding point, never a previous escort or an intermediate floor.
static bool Retry_Boarding(const Goal &previous, const Vector3 &position, Vector3 &point)
{
	if (strcmp(previous.verb, "jump") ||
		sscanf(previous.target, "%f %f %f", &point.X, &point.Y, &point.Z) != 3) return false;
	const Vector3 gap = point - position;
	const float distance = Flat(gap);
	return fabsf(gap.Z) < 1 && distance > (previous.value > 0 ? previous.value : 1.0f) && distance < 6;
}

// The original script can finish an objective while a recovery path is
// active. This query observes that transition without issuing another input.
static bool Objective_Goal_Met(const Goal &goal, int *secondary_status = nullptr)
{
	const auto is = [&goal](const char *verb) { return !strcmp(goal.verb, verb); };
	const bool present = is("until-objective");
	const bool pending = is("until-objective-pending");
	const bool secondary = is("until-secondary-final");
	const bool entrance = is("enter-for");
	const bool by_value = is("disable") || entrance;
	if (!present && !pending && !secondary && !by_value && !is("until-objective-done")) return false;
	const int id = by_value ? 0 : atoi(goal.target);
	for (int i = 0; i < ObjectiveManager::Get_Objective_Count(); ++i) {
		const Objective *objective = ObjectiveManager::Get_Objective(i);
		if (!objective) continue;
		if (by_value ? (goal.value <= 0 || objective->ID != goal.value) : objective->ID != id) continue;
		if (entrance) return objective->Status == ObjectiveManager::STATUS_IS_PENDING ||
			objective->Status == ObjectiveManager::STATUS_ACCOMPLISHED;
		// An optional objective can fail while the original mission continues.
		// Only a route explicitly waiting for its final status accepts that branch.
		if (secondary) {
			if (objective->Type != ObjectiveManager::TYPE_SECONDARY ||
				(objective->Status != ObjectiveManager::STATUS_ACCOMPLISHED &&
				 objective->Status != ObjectiveManager::STATUS_FAILED)) return false;
			if (secondary_status) *secondary_status = objective->Status;
			return true;
		}
		if (pending) return objective->Status == ObjectiveManager::STATUS_IS_PENDING;
		return present || objective->Status == ObjectiveManager::STATUS_ACCOMPLISHED;
	}
	return false;
}

bool Pilot::Work(const Goal &goal)
{
	const auto is = [&goal](const char *verb) { return !strcmp(goal.verb, verb); };
	// During a directed wait, watch the previous waypoint. Running after
	// the nearest unseen soldier can take the player right out of the scene.
	if (is("wait") || !strncmp(goal.verb, "until-", 6)) {
		if (!Keep_Course()) Hunt(60);
		else if (!Ride && !Fighting && Current > 0 && is("until-present") &&
			!strcmp(Goals[Current - 1].verb, "goto")) {
			ScriptableGameObj *focus = Find(Goals[Current - 1].target);
			if (focus && Flat(Where(focus) - Position) > 2.0f)
				Look_At(Where(focus) + Vector3(0, 0, 1));
		}
	}
	if (is("wait")) return Now - Goal_Start >= goal.value;
	if (is("until-secondary-final")) {
		int status = -1;
		if (!Objective_Goal_Met(goal, &status)) return false;
		Log("secondary_final id=%s status=%d", goal.target, status);
		return true;
	}
	if (is("until-objective") || is("until-objective-done") || is("until-objective-pending"))
		return Objective_Goal_Met(goal);
	// Stand still until the floor has carried the player to this height.
	if (is("ride")) {
		if (fabsf(Position.Z - float(atof(goal.target))) < 1.0f) return true;
		Vector3 boarding;
		if (Current > 0 && Retry_Boarding(Goals[Current - 1], Position, boarding)) {
			Move_Towards(boarding, true);
			return false;
		}
		if (fabsf(Position.Z - Car_Place.Z) > 0.3f) { Car_Place = Position; Car_Still = Now; }
		// A passenger caught at the wall of the shaft stops the lift until he steps aside.
		if (Now - Car_Still > 4 && fabsf(Position.Z - Goal_Origin.Z) > 2) {
			const float side = int((Now - Car_Still) / 1.5f) * 1.5708f;
			const Vector3 way(cosf(side), sinf(side), 0);
			if (Floor_Under(Position + way * 0.6f) && Floor_Under(Car_Place + way * 1.5f)) Move_Towards(Car_Place + way * 1.2f, false);
		}
		return false;
	}
	if (is("unaided")) {
		Aided = false;
		if (Assisted) Make_Mortal(true);
		return true;
	}
	if (is("grant-key")) {
		const int key = atoi(goal.target);
		if (!Assisted || key < 1 || key > 30 || Star->Has_Key(key)) return true;
		Star->Give_Key(key);
		Log("assist key %d granted_by_route", key);
		return true;
	}
	if (is("aided")) { Aided = true; Armed = false; return true; }
	if (is("exit")) {
		if (!Ride) return true;
		Press_Action();
		return false;
	}
	if (is("at")) {
		Vector3 point;
		if (sscanf(goal.target, "%f %f %f", &point.X, &point.Y, &point.Z) != 3) return true;
		return Go_To(point, goal.value > 0 ? goal.value : 1.5f);
	}
	// Run at the point and jump, as from one crate to the next.
	if (is("jump")) {
		Vector3 point;
		if (sscanf(goal.target, "%f %f %f", &point.X, &point.Y, &point.Z) != 3) return true;
		const Vector3 way = point - Position;
		if (Flat(way) < (goal.value > 0 ? goal.value : 1.0f) && fabsf(way.Z) < 1.0f) return true;
		Move_Towards(point, true);
		if (fabsf(Wrap(atan2f(way.Y, way.X) - Heading)) > 0.2f) Arrived = Now;
		else if (Now - Arrived > 0.15f && Now - Arrived < 0.5f) Pad.buttons |= PILOT_PAD_CROSS;
		return false;
	}
	// A name means the nearest match; stay with that one while it exists.
	ScriptableGameObj *object = Goal_Object ? GameObjManager::Find_ScriptableGameObj(Goal_Object) : NULL;
	if (!object) object = Find(goal.target);
	if (is("until-gone")) return object == NULL;
	if (is("until-present")) return object != NULL;
	if (is("enter-for")) {
		// A sibling entrance may already have activated the objective and
		// removed the entire group. An absent marker alone proves nothing.
		if (!object || object->Is_Delete_Pending()) {
			if (Now - Goal_Start < 1 || !Objective_Goal_Met(goal)) return false;
			Log("entrance_retired target=%s objective=%.0f", goal.target, goal.value);
			return true;
		}
		ScriptZoneGameObj *zone = object->As_ScriptZoneGameObj();
		if (zone) Go_To(Zone_Floor(zone, Position.Z), 0.3f);
		return false;
	}
	if (is("take-key")) {
		// The card may already have been collected, or disappeared without a grant.
		if (!(goal.value >= 1 && goal.value <= 30) || int(goal.value) != goal.value) return false;
		if (Star->Has_Key(int(goal.value))) return true;
		if (!object || object->Is_Delete_Pending()) return false;
	}
	if (object) Goal_Object = object->Get_ID();
	if (is("disable")) {
		// A scripted terminal can remain present after it is disabled.
		// Use the level's objective as the sole completion signal.
		Victim_ID = 0;
		for (int i = 0; i < ObjectiveManager::Get_Objective_Count(); ++i) {
			Objective *objective = ObjectiveManager::Get_Objective(i);
			if (!objective || goal.value <= 0 || objective->ID != goal.value) continue;
			if (objective->Status == ObjectiveManager::STATUS_ACCOMPLISHED) return true;
			if (objective->Status == ObjectiveManager::STATUS_IS_PENDING &&
				object && !object->Is_Delete_Pending()) Victim_ID = object->Get_ID();
			break;
		}
		return false;
	}
	if (is("kill")) {
		if (!object) return true;
		DamageableGameObj *victim = object->As_DamageableGameObj();
		if (!victim || victim->Get_Defense_Object()->Get_Health() <= 0) return true;
		if (BuildingGameObj *building = object->As_BuildingGameObj()) return Attack_Building(building);
		Victim_ID = object->Get_ID();
		if (Fighting) Best_Gap_Time = Now;	// shooting at the victim is progress
		if (!victim->As_PhysicalGameObj() || Spared(Victim_ID) || !Can_See(victim->As_PhysicalGameObj()) ||
			(Aim_Point(victim->As_PhysicalGameObj()) - Position).Length() > (goal.value > 0 ? goal.value : 40.0f)) {
			Vector3 place = victim->As_PhysicalGameObj() ? Middle(victim->As_PhysicalGameObj()) : Where(object);
			// Right below or above a balcony nothing can be hit. Step back to where it can.
			if (Find_Vantage(victim->As_PhysicalGameObj(), place)) Go_To(place, 1);
			else {
				// Straight below somebody waiting is waiting too: walk off, so that he shows himself or comes after.
				if (fabsf(place.Z - Position.Z) > 2.5f && Flat(place - Position) < 6 && Flat(Goal_Origin - place) > 9 &&
					Now > Walk_Off_Until) {
					Walk_Off_Until = Now + 10;
					Log("walk_off to=%.1f,%.1f,%.1f", Goal_Origin.X, Goal_Origin.Y, Goal_Origin.Z);
				}
				if (Now < Walk_Off_Until) Go_To(Goal_Origin, 2);
				else Go_To(place, 3);
			}
		}
		return false;
	}
	if (is("take") && !object && Goal_Object) return true;
	if ((is("escort") || is("rally")) && (!object || object->Is_Delete_Pending() ||
		(object->As_DamageableGameObj() &&
		 object->As_DamageableGameObj()->Get_Defense_Object()->Get_Health() <= 0))) {
		if (!Escort_Unavailable_Logged) Log("escort_target_unavailable target=%s", goal.target);
		Escort_Unavailable_Logged = true;
		return false; // The original mission script owns casualty/failure handling.
	}
	if (!object) {
		if (Now - Goal_Start < 1) return false;
		Log("goal_target_absent target=%s", goal.target);
		return true;
	}
	// Wait for a companion; after a while go back for them.
	if (is("escort")) {
		// Stay beside somebody until a zone that waits for both has done its work.
		ScriptableGameObj *place = GameObjManager::Find_ScriptableGameObj(int(goal.value));
		if (!place) return true;
		const Vector3 at = Where(object);
		// Somebody else, or the same person after a restart of the mission.
		if (Escorted != object->Get_ID() || (at - Escort_Place).Length() > 5) Footprints.clear();
		Escorted = object->Get_ID();
		if ((at - Escort_Place).Length() > 0.3f) { Escort_Place = at; Escort_Still = Now; }
		if (Footprints.empty() || (Footprints.back() - at).Length() > 0.8f) Footprints.push_back(at);
		const float apart = (at - Position).Length();
		const Vector3 left = Where(place) - at;
		// While she waits unhurt, finish off whoever comes before leading her on.
		const DefenseObjectClass *hers = object->As_PhysicalGameObj() ? object->As_PhysicalGameObj()->Get_Defense_Object() : NULL;
		const bool busy = Now - Target_Seen < 5 && Now - Goal_Start < 60 && Now - Spared_Until > 10 && hers &&
			hers->Get_Shield_Strength() > 0.9f * hers->Get_Shield_Strength_Max();
		if (Now - Escort_Still > 1.5f && busy && apart < 14) return false;
		if (Now - Escort_Still > 1.5f && Flat(left) < 6 && fabsf(left.Z) < 2) {
			// Its middle may lie beside the lift that starts once both are in it.
			ScriptZoneGameObj *zone = place->As_ScriptZoneGameObj();
			if (!zone || CollisionMath::Overlap_Test(zone->Get_Bounding_Box(), Position) == CollisionMath::OUTSIDE)
				Go_To(Where(place), 0.3f);
		}
		else if (apart < 6 && fabsf(at.Z - Position.Z) < 2 && Now - Escort_Still > 4) {
			// She waits for the player to come close: walk round her, once from every side.
			const float side = int((Now - Escort_Still) / 4) * 1.5708f;
			Go_To(at + Vector3(cosf(side), sinf(side), 0) * 1.2f, 0.4f);
		} else if (apart > 3) {
			// In her footsteps: the shortest way round may be another corridor.
			size_t next = 0, near_by = 0;
			float nearest = 1e9f;
			for (size_t i = 0; i < Footprints.size(); ++i) {
				const Vector3 gap = Footprints[i] - Position;
				if (Flat(gap) < 2 && fabsf(gap.Z) < 1.5f) next = i + 1;
				if (gap.Length() <= nearest) { nearest = gap.Length(); near_by = i; }
			}
			if (next && next < Footprints.size() && Unstick_Count < 3) {
				Drop_Path();
				Move_Towards(Footprints[next], !Fighting);
			} else {
				Go_To(nearest < 12 && Unstick_Count < 3 ? Footprints[near_by] : at, 0.5f);
			}
		}
		return false;
	}
	if (is("rally")) {
		// The companion follows its own script. Walking back towards it
		// can clear the player's flag before the companion enters.
		if (!(goal.value >= 1 && goal.value <= 16777215) || int(goal.value) != goal.value ||
			!object->As_DamageableGameObj()) return false;
		ScriptableGameObj *place = GameObjManager::Find_ScriptableGameObj(int(goal.value));
		ScriptZoneGameObj *zone = place && !place->Is_Delete_Pending() ? place->As_ScriptZoneGameObj() : NULL;
		if (!zone) return false;
		const OBBoxClass &box = zone->Get_Bounding_Box();
		Vector3 body;
		Star->Get_Position(&body);
		if (CollisionMath::Overlap_Test(box, body) != CollisionMath::INSIDE) {
			Go_To(Zone_Floor(zone, Position.Z), 0.3f);
			return false;
		}
		if (CollisionMath::Overlap_Test(box, Where(object)) != CollisionMath::INSIDE) return false;
		Log("rally_overlap zone=%d player=%d companion=%d", place->Get_ID(), Star->Get_ID(), object->Get_ID());
		return true;
	}
	if (is("with")) {
		const float reach = goal.value > 0 ? goal.value : 8.0f;
		if ((Where(object) - Position).Length() <= reach) return true;
		if (Now - Goal_Start > 10) Go_To(Where(object), reach * 0.7f);
		return false;
	}
	// Walk onto a pickup until it has been granted.
	if (is("take") || is("take-key")) {
		const Vector3 gap = Where(object) - Position;
		const bool near_it = Flat(gap) < 5 && fabsf(gap.Z) < 2.5f;
		if (near_it && Now - Goal_Start > 10 && !Exploring && Trail.empty() && Now >= Next_Explore) Explore(Where(object));
		if ((Exploring || !Trail.empty()) && near_it) {
			Go_To(Where(object), 0.1f);
			return false;
		}
		if (Flat(gap) < 3.5f && fabsf(gap.Z) < 2.5f && fmodf(Now - Goal_Start, 16) < 10) {
			Move_Towards(Where(object), !Fighting);		// it may lie on a bed or a table
			if (Flat(gap) < 2.5f && fmodf(Now, 1.5f) < 0.2f) Pad.buttons |= PILOT_PAD_CROSS;
			Moving = false;
			return false;
		}
		Go_To(Where(object), 0.1f);
		return false;
	}
	if (is("goto")) {
		ScriptZoneGameObj *zone = object->As_ScriptZoneGameObj();
		if (!zone) return Go_To(Where(object), goal.value > 0 ? goal.value : 2.0f);
		const OBBoxClass &box = zone->Get_Bounding_Box();
		// The game asks for the soldier, who sits off the middle of a vehicle.
		// Some zones are thinner than that, and most report only once.
		Vector3 body = Position;
		Star->Get_Position(&body);
		if (CollisionMath::Overlap_Test(box, body) == CollisionMath::INSIDE) {
#if defined(RENEGADE_HOST_ABI_TEST)
			Zone_Overlap = Current;
#endif
			return true;
		}
		Vector3 floor = Zone_Floor(zone, Position.Z);
		if (Ride && goal.lane != 0.0f) {
			const int axis = box.Extent.X > box.Extent.Y ? 0 : 1;
			if (fabsf(goal.lane) < box.Extent[axis] - 1.0f)
				floor += (axis ? box.Basis.Get_Y_Vector() : box.Basis.Get_X_Vector()) * goal.lane;
		}
		if (Ride) floor += Vector3(Position.X - body.X, Position.Y - body.Y, 0);
		// If its centre cannot be reached, any other part of the zone will do.
		if (const int tries = (Goal_Stuck + Path_Failures / 4) / 2) {
			const int axis = box.Extent.X > box.Extent.Y ? 0 : 1;
			const float along = std::min(tries * 5.0f, box.Extent[axis] - 1) * (tries % 2 ? 1 : -1);
			if (box.Extent[axis] > 3) floor += (axis ? box.Basis.Get_Y_Vector() : box.Basis.Get_X_Vector()) * along;
		}
		// Some zones are only a few hands deep: stop inside, not in front.
		Go_To(floor, std::max(0.05f, std::min(0.3f, std::min(box.Extent.X, box.Extent.Y) * 0.5f)));
		return false;
	}
	if (is("use")) {
		Vector3 spot = Where(object);
		PhysicalGameObj *body = object->As_PhysicalGameObj();
		const bool in_reach = body && (spot - Position).Length() < 1.95f && Can_See(body);
		if ((spot - Position).Length() > 2.5f) Arrived = Now;
		// From a bad angle the target stays hidden: try the other sides.
		const int side = int((Now - Arrived) / 8);
		if (side) {
			spot += Vector3(cosf(side * 2.0f), sinf(side * 2.0f), 0) * 1.3f;
			if (fmodf(Now - Arrived, 8) < 3) { Go_To(spot, 0.3f); return false; }
		} else if (!in_reach && !Go_To(spot, 1.2f)) return false;
		// An enemy at hand comes first, but not for ever: some cannot be hit.
		if (Fighting && !(Assisted && Aided) && fmodf(Now - Goal_Start, 8) < 5) return false;
		if (body) Look_At(body->Get_Bullseye_Position());
		if (Now >= Next_Use_Report) {
			Next_Use_Report = Now + 10;
			DamageableGameObj *seen = HUDInfo::Get_Info_Object();
			Log("use target=%.1f,%.1f,%.1f distance=%.2f looking_at=%d", Where(object).X, Where(object).Y,
				Where(object).Z, (Where(object) - Position).Length(), seen ? seen->Get_ID() : 0);
		}
		if (HUDInfo::Get_Info_Object() == object->As_DamageableGameObj() && (Where(object) - Position).Length() <= 2) {
			Press_Action();
			return (Pad.buttons & PILOT_PAD_TRIANGLE) != 0;
		}
		return false;
	}
	if (is("board")) {
		if (Ride) return true;
		VehicleGameObj *vehicle = object->As_PhysicalGameObj() ?
			object->As_PhysicalGameObj()->As_VehicleGameObj() : NULL;
		if (!vehicle) return true;
		const TRANSITION_DATA_LIST &doors = vehicle->Get_Definition().Get_Transition_List();
		Vector3 door = Where(object);
		float nearest = 1e9f;
		bool inside = false;
		for (int i = 0; i < doors.Count(); ++i) {
			if (doors[i]->Get_Type() != TransitionDataClass::VEHICLE_ENTER) continue;
			OBBoxClass zone;
			OBBoxClass::Transform(vehicle->Get_Transform(), doors[i]->Get_Zone(), &zone);
			if (CollisionMath::Overlap_Test(zone, Position) != CollisionMath::OUTSIDE) inside = true;
			const float distance = (zone.Center - Position).Length();
			if (distance < nearest) { nearest = distance; door = zone.Center; }
		}
		if (inside) Press_Action();
		else Go_To(door, 0.2f);
		return false;
	}
	Log("unknown_verb %s", goal.verb);
	Blocked = true;
	return false;
}

void Pilot::Report(const char *reason)
{
	if (Star) {
		DefenseObjectClass *defense = Star->Get_Defense_Object();
		WeaponClass *weapon = Star->Get_Weapon();
		const char *verb = Out_Of_Goals() ? "none" : Goals[Current].verb;
		const char *target = Out_Of_Goals() ? "" : Goals[Current].target;
		Log("%s goal=%d/%d %s %s health=%.0f/%.0f state=%d vehicle=%s:%.0f control=%d cinematic=%d "
			"weapon=%s clip=%d rounds=%d turn_rate=%.2f", reason, Current + 1, Goal_Count,
			verb, target, defense->Get_Health(), defense->Get_Shield_Strength(), int(Star->Get_Human_State()->Get_State()),
			Ride ? Preset(Ride) : "-", Ride ? Ride_Health : 0, Star->Is_Control_Enabled(),
			CombatManager::Get_Camera()->Is_In_Cinematic(), weapon ? weapon->Get_Name() : "-",
			weapon ? weapon->Get_Clip_Rounds() : 0, weapon ? weapon->Get_Total_Rounds() : 0, Turn_Rate);
	} else {
		Log("%s star=absent", reason);
	}
}

// Call the lift that joins the two floors, wait at its door and step in.
bool Pilot::Board_Lift(const Vector3 &from, const Vector3 &to)
{
	const bool up = to.Z > from.Z;
	ElevatorPhysClass *best = NULL;
	float nearest = 5;
	OBBoxClass call, inside;
	for (ElevatorPhysClass *lift : Lifts) {
		const ElevatorPhysDefClass *def = lift->Get_ElevatorPhysDef();
		OBBoxClass low, high;
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_LOWER_CALL), &low);
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_UPPER_CALL), &high);
		const float gap = std::max(((up ? low : high).Center - from).Length(), ((up ? high : low).Center - to).Length());
		if (gap >= nearest) continue;
		nearest = gap;
		best = lift;
		call = up ? low : high;
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(up ? ZONE_LOWER_INSIDE : ZONE_UPPER_INSIDE), &inside);
	}
	if (!best) return false;
	const bool here = best->Get_Floor() == (up ? 0 : 1);
	const Vector3 spot = here ? inside.Center : call.Center;
	if (Flat(spot - Position) > (here ? 0.5f : 0.7f)) Move_Towards(spot, !Fighting);
	else Moving = false;	// waiting is no obstacle
	return true;
}

// The widest open direction around a spot on the floor, seen at chest height:
// a point near the end of the view, or the spot itself while everything is shut.
Vector3 Pilot::Open_Side(const Vector3 &spot, float reach)
{
	const int rays = 24;
	float clear[rays];
	PhysClass *own = Star->Peek_Physical_Object();
	own->Inc_Ignore_Counter();
	for (int i = 0; i < rays; ++i) {
		CastResultStruct result;
		const float angle = i * 6.2832f / rays;
		const Vector3 from = spot + Vector3(0, 0, 1);
		LineSegClass ray(from, from + Vector3(cosf(angle), sinf(angle), 0) * reach);
		PhysRayCollisionTestClass test(ray, &result, SOLDIER_COLLISION_GROUP);
		PhysicsSceneClass::Get_Instance()->Cast_Ray(test);
		clear[i] = result.StartBad ? 0 : result.Fraction * reach;
	}
	own->Dec_Ignore_Counter();
	int best = 0;
	float most = 0;
	for (int i = 0; i < rays; ++i) {
		float room = 0;	// neighbours count too: the middle of an opening, not its edge
		for (int k = -4; k <= 4; ++k) room += clear[(i + k + rays) % rays] * (5 - std::abs(k));
		if (room > most) { most = room; best = i; }
	}
	if (clear[best] < reach * 0.8f) return spot;
	const float angle = best * 6.2832f / rays;
	return spot + Vector3(cosf(angle), sinf(angle), 0) * (reach - 1);
}

// The jambs of a revolving door leave room only for somebody who comes straight in.
bool Pilot::Line_Up(ElevatorPhysClass *lift, const Vector3 &middle)
{
	if (Path_Action != PathClass::ACTION_MECHANISM || fabsf(middle.Z - Position.Z) > 2 || Flat(middle - Position) > 3.5f) return false;
	const ElevatorPhysDefClass *def = lift->Get_ElevatorPhysDef();
	OBBoxClass one, two;
	OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_LOWER_CALL), &one);
	OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_UPPER_CALL), &two);
	const bool first = Flat(one.Center - Position) < Flat(two.Center - Position);
	if (Flat(Wanted - (first ? two : one).Center) > 1.5f) return false;	// not through it
	Vector3 out = (first ? one : two).Center - middle;
	out.Z = 0;
	if (Flat(out) < 0.5f) return false;
	out.Normalize();
	const Vector3 me = Position - middle;
	const float beside = fabsf(me.X * out.Y - me.Y * out.X);
	const Vector3 goal = Wanted;
	if (Lining != lift || Now - Lined > 1) {
		if (beside < 0.15f) return false;
		Log("gate_line_up model=%s beside=%.2f", lift->Peek_Model() ? lift->Peek_Model()->Get_Name() : "-", beside);
		Lining = lift;
		Line_Begin = Now;
	}
	if (Now - Line_Begin > 6) return false;
	Lined = Now;
	const Vector3 before = middle + out * 2.7f;
	const bool straight = beside < 0.12f;
	Move_Towards(straight ? middle : before, !Fighting);
	Wanted = goal;		// still on the way through
	return true;
}

// A revolving door is a lift that stays on its level. It turns only while
// somebody stands in its middle; whoever pushes on against the wall waits forever.
bool Pilot::Pass_Gate(ElevatorPhysClass *lift)
{
	const ElevatorPhysDefClass *def = lift->Get_ElevatorPhysDef();
	OBBoxClass low, one, two;
	OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_LOWER_INSIDE), &low);
	if (Flat(low.Center - Position) > 1.6f || fabsf(low.Center.Z - Position.Z) > 2) {
		if (Gate == lift) Gate = NULL;
		return Line_Up(lift, low.Center);
	}
	if (Gate != lift) {
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_LOWER_CALL), &one);
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_UPPER_CALL), &two);
		Gate = lift;
		Gate_Floor = Flat(one.Center - Position) < Flat(two.Center - Position) ? 1 : 0;	// the far side
		Gate_Wait = 0;
		Log("gate model=%s floor=%d wanted=%d", lift->Peek_Model() ? lift->Peek_Model()->Get_Name() : "-",
			lift->Get_Floor(), Gate_Floor);
	}
	if (lift->Get_Floor() == Gate_Floor || (Gate_Wait += Step) > 15) return false;
	if (Flat(low.Center - Position) > 0.2f) Move_Towards(low.Center, !Fighting);
	return true;
}

// Room for a walker on the straight line between two spots.
bool Pilot::Clear_Way(const Vector3 &from, const Vector3 &to)
{
	Vector3 way = to - from;
	way.Normalize();
	bool clear = true;
	PhysClass *own = Star->Peek_Physical_Object();
	own->Inc_Ignore_Counter();
	for (float height : {0.4f, 1.2f}) for (float side : {-0.4f, 0.4f}) {
		const Vector3 shift(-way.Y * side, way.X * side, height);
		CastResultStruct result;
		LineSegClass ray(from + shift, to + shift);
		PhysRayCollisionTestClass test(ray, &result, SOLDIER_COLLISION_GROUP);
		PhysicsSceneClass::Get_Instance()->Cast_Ray(test);
		clear = clear && !result.StartBad && result.Fraction >= 1;
	}
	own->Dec_Ignore_Counter();
	return clear;
}

// The path grid does not know on which side a waiting car is open.
bool Pilot::Reach_Car(ElevatorPhysClass *lift)
{
	const ElevatorPhysDefClass *def = lift->Get_ElevatorPhysDef();
	OBBoxClass low, high;
	OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_LOWER_INSIDE), &low);
	OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_UPPER_INSIDE), &high);
	const bool top = fabsf(Position.Z - high.Center.Z) < fabsf(Position.Z - low.Center.Z);
	const OBBoxClass &car = top ? high : low;
	Vector3 middle = car.Center;
	middle.Z = Position.Z;
	const float edge = std::max(car.Extent.X, car.Extent.Y);
	OBBoxClass inner = car;		// the zone itself reaches out to the corners of the shaft
	inner.Extent.X = std::max(inner.Extent.X - 0.8f, 0.3f);
	inner.Extent.Y = std::max(inner.Extent.Y - 0.8f, 0.3f);
	if (lift == Rode || lift->Is_Moving() || lift->Get_Floor() != (top ? 1 : 0) || Now - Left_Car < 5 ||
		fabsf(car.Center.Z - Position.Z) > 3 || Flat(middle - Position) > (Car == lift ? 25 : edge + 4) ||
		(Car != lift && CollisionMath::Overlap_Test(inner, Vector3(Position.X, Position.Y, car.Center.Z)) != CollisionMath::OUTSIDE)) {
		if (Car == lift) Car = NULL;
		return false;
	}
	if (Car != lift) {
		// The way to another floor may name the place before the door, straight below this one.
		OBBoxClass call;
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(top ? ZONE_UPPER_CALL : ZONE_LOWER_CALL), &call);
		const bool waiting = fabsf(Wanted.Z - Position.Z) > 3 && Flat(Wanted - call.Center) < 1 &&
			CollisionMath::Overlap_Test(call, Vector3(Position.X, Position.Y, call.Center.Z)) != CollisionMath::OUTSIDE;
		if ((Flat(Wanted - middle) > edge && !waiting) || Now - Car_Time < 10 || Car_Tries > 3) return false;
		++Car_Tries;
		Car_Side = Open_Side(middle, edge + 4);
		const Vector3 out = Car_Side - middle, me = Position - middle;
		if (Flat(out) < 1) return false;
		// Close to the car: further out may lie behind a rail that the view passes over.
		for (float gap : {1.2f, 2.0f, 2.8f}) {
			const Vector3 spot = middle + out * ((edge + gap) / Flat(out));
			if (!Clear_Way(spot, middle)) continue;
			Car_Side = spot;
			break;
		}
		Car = lift;
		Car_Time = Now;
		// Back in one's own steps to where the open side is in plain view, then in.
		Car_Way.clear();
		Car_Way.push_back(middle);
		Car_Way.push_back(Car_Side);
		size_t back = Steps.size();
		if (fabsf(Wrap(atan2f(out.Y, out.X) - atan2f(me.Y, me.X))) < 0.35f) Car_Way.pop_back();
		else while (back && !Clear_Way(back < Steps.size() ? Steps[back] : Position, Car_Side)) --back;
		if (!back) back = Steps.size();	// never seen: straight on
		for (size_t i = back; i < Steps.size(); ++i) Car_Way.push_back(Steps[i]);
		Log("lift_open_side model=%s at=%.1f,%.1f back=%d", lift->Peek_Model() ? lift->Peek_Model()->Get_Name() : "-",
			Car_Side.X, Car_Side.Y, int(Steps.size() - back));
	}
	if (Now - Car_Time > 15) { Car = NULL; Car_Time = Now; return false; }
	while (Car_Way.size() > 1 && Flat(Car_Way.back() - Position) < 0.6f) Car_Way.pop_back();
	// It starts once somebody stands in its middle, not at the door.
	if (Car_Way.size() > 1 || Flat(middle - Position) > 0.3f) Move_Towards(Car_Way.back(), !Fighting);
	return true;
}

// A lift goes back after a second if somebody still stands in it. So keep still
// while it moves, then step out through its door before planning anything else.
bool Pilot::Ride_Lift()
{
	if (Ride || Now < Lift_Pause) return false;
	if (!Lifts_Known) {
		Lifts_Known = true;
		PhysicsSceneClass *scene = PhysicsSceneClass::Get_Instance();
		RefPhysListIterator it = scene->Get_Static_Anim_Object_Iterator();
		for (it.First(); !it.Is_Done(); it.Next())
			if (ElevatorPhysClass *lift = it.Peek_Obj()->As_ElevatorPhysClass()) Lifts.push_back(lift);
		Log("lifts %d", int(Lifts.size()));
	}
	if (Steps.empty() || (Steps.back() - Position).Length() > 0.6f) {
		if (Steps.size() > 200 || (!Steps.empty() && (Steps.back() - Position).Length() > 3)) Steps.clear();
		Steps.push_back(Position);
	}
	bool aboard = false;
	for (ElevatorPhysClass *lift : Lifts) {
		const ElevatorPhysDefClass *def = lift->Get_ElevatorPhysDef();
		for (ELEVATOR_ZONE zone : {ZONE_LOWER_INSIDE, ZONE_UPPER_INSIDE}) {
			OBBoxClass box;
			OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(zone), &box);
			if (CollisionMath::Overlap_Test(box, Vector3(Position.X, Position.Y, box.Center.Z)) != CollisionMath::OUTSIDE &&
				fabsf(Position.Z - box.Center.Z) < box.Extent.Z + 1.5f) aboard = true;
		}
	}
	if (!aboard) Boarded_From = Position;
	for (ElevatorPhysClass *lift : Lifts) {
		const ElevatorPhysDefClass *def = lift->Get_ElevatorPhysDef();
		OBBoxClass low, high, door;
		if (fabsf(def->Get_Zone(ZONE_LOWER_INSIDE).Center.Z - def->Get_Zone(ZONE_UPPER_INSIDE).Center.Z) < 1) {
			if (Pass_Gate(lift)) return true;
		} else if (Reach_Car(lift)) return true;
		if (lift != Rode && !lift->Is_Moving()) continue;
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_LOWER_INSIDE), &low);
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_UPPER_INSIDE), &high);
		const Vector3 foot = Position;
		Vector3 at_low(foot.X, foot.Y, low.Center.Z), at_high(foot.X, foot.Y, high.Center.Z);
		// The small lift of the power plant in M10 has its lower zones on the roof.
		const bool inside = foot.Z > std::min(low.Center.Z, high.Center.Z) - low.Extent.Z - 1.5f &&
			foot.Z < std::max(low.Center.Z, high.Center.Z) + high.Extent.Z + 1.5f &&
			(CollisionMath::Overlap_Test(low, at_low) != CollisionMath::OUTSIDE ||
			CollisionMath::Overlap_Test(high, at_high) != CollisionMath::OUTSIDE);
		if (!inside) {
			if (lift != Rode) continue;
			if (Leaving == lift && Flat(Way_Out - foot) > 0.7f && Now - Left_Car < 2) {
				Move_Towards(Way_Out, !Fighting);
				return true;
			}
			Rode = NULL; Leaving = NULL; Sides_Tried = 0; Drop_Path(); Path_Time = -100; Path_Failures = 0; Log("lift_left");
			continue;
		}
		if (lift->Is_Moving()) {
			if (lift != Rode || fabsf(foot.Z - Rode_Height) > 0.3f) {
				if (lift != Rode) Log("lift_moves model=%s ride=%d", lift->Peek_Model() ? lift->Peek_Model()->Get_Name() : "-", ++Rides);
				Rode_Time = Now;
				Rode_Height = foot.Z;
			}
			Rode = lift;
			Leaving = NULL;
			Sides_Tried = 0;
			if (Now - Rode_Time > 12) {	// under the car or caught in its door, not on it
				Log("lift_carries_nobody");
				Lift_Pause = Now + 15;
				Rode = NULL;
				return false;
			}
			// The frame of the shaft stops the lift when somebody stands on its edge.
			if (Flat(low.Center - foot) > 0.8f) Move_Towards(low.Center, !Fighting);
			return true;
		}
		bool above = fabsf(foot.Z - high.Center.Z) < fabsf(foot.Z - low.Center.Z);
		if (fabsf(high.Center.Z - low.Center.Z) < 1) {	// a lock on one level: leave by the other side
			OBBoxClass other;
			OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_UPPER_CALL), &other);
			OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(ZONE_LOWER_CALL), &door);
			above = Flat(other.Center - Boarded_From) > Flat(door.Center - Boarded_From);
		}
		OBBoxClass::Transform(lift->Get_Transform(), def->Get_Zone(above ? ZONE_UPPER_CALL : ZONE_LOWER_CALL), &door);
		// Not every car opens towards its call zone. Take the open side at once:
		// whoever lingers is carried back.
		if (Leaving == lift && Now - Side_Time > 4) {	// a ray fits where he does not
			Sides_Tried |= 1U << Side;
			Leaving = NULL;
		}
		if (Leaving != lift) {
			Leaving = lift;
			Way_Out = door.Center;
			Side = 0;
			Side_Time = Now;
			PhysClass *own = Star->Peek_Physical_Object();
			own->Inc_Ignore_Counter();
			float best = 0;
			// A large car is open only where the view goes well past its walls.
			const float corner = std::max(low.Extent.X, low.Extent.Y) * 1.42f;
			const float reach = std::max(5.0f, corner + 2), enough = std::max(3.5f, corner + 0.8f);
			for (int i = 0; i < 17; ++i) {
				if (Sides_Tried >> i & 1U) continue;
				const float straight = atan2f(door.Center.Y - foot.Y, door.Center.X - foot.X);
				const float turn = (i + 1) / 2 * (i % 2 ? 0.3927f : -0.3927f);
				const Vector3 way(cosf(straight + turn), sinf(straight + turn), 0);
				float open = reach;
				for (float height : {0.4f, 1.2f}) for (float side : {-0.4f, 0.4f}) {
					const Vector3 begin = foot + Vector3(-way.Y * side, way.X * side, height);
					CastResultStruct result;
					LineSegClass ray(begin, begin + way * reach);
					PhysRayCollisionTestClass test(ray, &result, SOLDIER_COLLISION_GROUP);
					PhysicsSceneClass::Get_Instance()->Cast_Ray(test);
					open = std::min(open, result.StartBad ? 0 : result.Fraction * reach);
				}
				if (open <= best + 0.5f) continue;
				best = open;
				Side = i;
				Way_Out = foot + way * std::max(open - 0.5f, 0.5f);
				if (open >= enough) break;	// the closest to the door that is really open
			}
			own->Dec_Ignore_Counter();
			if (best <= 0) Sides_Tried = 0;	// all tried: once more from the start
			Log("lift_exit to=%.1f,%.1f open=%.1f side=%d", Way_Out.X, Way_Out.Y, best, Side);
		}
		Left_Car = Now;
		Move_Towards(Way_Out, !Fighting);
		return true;
	}
	return false;
}

// Escorts decide many missions: where they are, how they fare, whether they walk.
void Pilot::Report_Companions()
{
	if (!Star) return;
	int shown = 0;
	for (SLNode<SmartGameObj> *node = GameObjManager::Get_Smart_Game_Obj_List()->Head(); node && shown < 8; node = node->Next()) {
		SmartGameObj *object = node->Data();
		if (!object || object == Star || object->Is_Delete_Pending() || object->Get_Player_Type() != Star->Get_Player_Type()) continue;
		SoldierGameObj *soldier = object->As_SoldierGameObj();
		if (!soldier || soldier->Get_Defense_Object()->Get_Health() <= 0) continue;
		const Vector3 at = Where(soldier);
		Log("companion id=%d preset=%s at=%.1f,%.1f,%.1f health=%.2f/%.0f state=%d acting=%d", soldier->Get_ID(), Preset(soldier),
			at.X, at.Y, at.Z, soldier->Get_Defense_Object()->Get_Health(), soldier->Get_Defense_Object()->Get_Shield_Strength(),
			int(soldier->Get_Human_State()->Get_State()), int(soldier->Get_Action()->Is_Active()));
		++shown;
	}
}

void Pilot::Report_Objectives()
{
	for (int i = 0; i < ObjectiveManager::Get_Objective_Count(); ++i) {
		const Objective *objective = ObjectiveManager::Get_Objective(i);
		if (!objective) continue;
		const int key = objective->ID * 8 + objective->Status;
		int seen = 0;
		while (seen < Objective_Count && Objectives_Seen[seen] != key) ++seen;
		if (seen < Objective_Count || Objective_Count == 64) continue;
		Objectives_Seen[Objective_Count++] = key;
		Log("objective id=%d type=%d status=%d", objective->ID, objective->Type, objective->Status);
	}
}

// Every help text and message, so that a log shows what a player could read.
void Pilot::Report_Texts()
{
	if (Hint != HUDInfo::Get_HUD_Help_Text()) {
		Hint = HUDInfo::Get_HUD_Help_Text();
		StringClass text;
		Hint.Convert_To(text);
		if (!Hint.Is_Empty()) Log("hint \"%s\"", text.Peek_Buffer());
	}
	MessageWindowClass *window = CombatManager::Get_Message_Window();
	if (!window) return;
	const int count = window->Get_Log_Count();
	for (Messages_Seen = std::min(Messages_Seen, count); Messages_Seen < count; ++Messages_Seen) {
		StringClass text;
		WideStringClass(window->Get_Log_Entry(Messages_Seen)).Convert_To(text);
		Log("message \"%s\"", text.Peek_Buffer());
	}
}

// Steering into a lift takes priority over ordinary movement. Still observe
// the boarding point while standing on it, before the car changes floors.
static bool At_Boarding_Point(const Goal &goal, const Goal &next, const Vector3 &position)
{
	if (strcmp(next.verb, "ride")) return false;
	const bool jump = !strcmp(goal.verb, "jump");
	if (!jump && strcmp(goal.verb, "at")) return false;
	Vector3 point;
	if (sscanf(goal.target, "%f %f %f", &point.X, &point.Y, &point.Z) != 3) return false;
	const Vector3 gap = point - position;
	const float radius = goal.value > 0 ? goal.value : (jump ? 1.0f : 1.5f);
	return Flat(gap) < radius && fabsf(gap.Z) < (jump ? 1.0f : 3.0f);
}

void Pilot::Think()
{
#if defined(RENEGADE_HOST_ABI_TEST)
	Zone_Overlap = -1;
#endif
	Pad = CampaignPilotPad();
	Moving = Path_Wait = false;
	Read_World();
	Report_Objectives();
	Report_Texts();
	if (Now - Last_Status >= 10) {
		Last_Status = Now;
		Report("status");
		Report_Companions();
	}
	const bool ready = Star && CombatManager::Get_Camera() && Star->Is_Control_Enabled() &&
		!CombatManager::Get_Camera()->Is_In_Cinematic() && !Star->Is_Dead() && !Star->Is_Destroyed();
	if (!ready) {
		if (Star && Last_Health > 0 && Star->Get_Defense_Object()->Get_Health() <= 0 && CombatManager::Get_Camera()) {
			Log("killed was=%.0f", Last_Health);
			Log_Threats();
			Last_Health = -1;
		}
		Drop_Path();
		Still_Time = Now;
		Pickup_Still = 0;
		Last_Response = Last_Tilt_Command = 0;
		Goal_Start = Goal_Open ? Goal_Start + Step : Now;	// scenes do not count
		Best_Gap_Time = Now;
	} else {
		const float health = Star->Get_Defense_Object()->Get_Health() +
			Star->Get_Defense_Object()->Get_Shield_Strength();
		if (health < Last_Health && Now >= Next_Hurt_Report) {
			Log("hurt health=%.0f was=%.0f", health, Last_Health);
			Next_Hurt_Report = Now + 1;
			Last_Health = health;
		} else if (health > Last_Health) {
			Last_Health = health;
		}
		if (Assisted && Aided) Assist();
		Fight();
		const bool riding = Ride_Lift();
		if (riding) { Still_Time = Now; Sidestep_Until = 0; }
		if (riding && Rides <= 3) { Goal_Start += Step; Best_Gap_Time = Now; }	// up and down again leads nowhere
		const bool collecting = riding || Collect();
		if (riding || !collecting) Pickup_Still = 0;
		if (collecting && !riding) { Goal_Start += Step; Best_Gap_Time = Now; }
		while (Current < Goal_Count) {
			const Goal &goal = Goals[Current];
			const bool boarded = riding && Goal_Open && Current + 1 < Goal_Count &&
				At_Boarding_Point(goal, Goals[Current + 1], Position);
			if (collecting && !boarded) break;
			if (!Goal_Open) {
				Goal_Open = true;
				Escort_Unavailable_Logged = false;
				Goal_Object = Victim_ID = Goal_Stuck = Rides = Car_Tries = 0;
				Arrived = Now;
				Sidestep_Until = 0;
				Goal_Start = Now;
				Goal_Origin = Position;
				Stood = 0;
				Best_Gap = 1e9f;
				Best_Gap_Time = Now;
				Attempt = 0;
				Detour_Until = -1;
				if (Solver) PathMgrClass::Return_Path_Object(Solver);
				Solver = Next_For == Current ? Next_Solver : NULL;
				if (Next_Solver && !Solver) PathMgrClass::Return_Path_Object(Next_Solver);
				Path_Time = Solver ? Now : -100;
				if (Solver) Path_Goal = Next_Goal;
				Next_Solver = NULL;
				Next_For = -1;
				Path_Failures = 0;
				Log("goal_begin %d line=%d %s %s #%s", Current + 1, goal.line,
					goal.verb, goal.target, goal.note);
			}
			if (Now < Detour_Until && Objective_Goal_Met(goal)) {
				// Release the old path. Work still checks the live goal below.
				Drop_Path();
				Detour_Until = -1;
			}
			if (!boarded && Now < Detour_Until) {
				if (Attempt == 2 && !Fighting) Hunt(80);
				if (!Moving && Go_To(Detour, 2)) Detour_Until = -1;
				Goal_Start = Now;
				break;
			}
			if (Leave_Ride) {
				Drop_Path();
				if (Ride) { Press_Action(); break; }
				Leave_Ride = false;
			}
#if defined(RENEGADE_HOST_ABI_TEST)
			// A verified entry survives the object's normal one-shot removal.
			const bool done = Zone_Entered[Current] || boarded || Work(goal);
#else
			const bool done = boarded || Work(goal);
#endif
			if (!done && !Skip_Goal) {
				const bool waits = !strncmp(goal.verb, "until-", 6) || !strcmp(goal.verb, "wait");
				const bool no_progress = !waits && Moving && !Fighting && Now - Best_Gap_Time > 40;
				if (goal.limit > 0 && (Now - Goal_Start > goal.limit || no_progress) && !Recover()) Blocked = true;
				if (!Skip_Goal) break;
			}
			if (done) Skipped_In_A_Row = 0;
#if defined(RENEGADE_HOST_ABI_TEST)
			Completed[Current] = done;
#endif
			Skip_Goal = false;
			if (done) Log("goal_done %d %s %s seconds=%.1f", Current + 1, goal.verb,
				goal.target, Now - Goal_Start);
			Goal_Open = false;
#if defined(RENEGADE_HOST_ABI_TEST)
			// The host writes after the simulation consumes this pad sample.
			// Keep the completed goal for the final report and leave the
			// following action (for example exit) out of this sample.
			if (static_cast<unsigned>(Current + 1) == Stop_After_Goal) {
				if (!done) Blocked = true;
				break;
			}
#endif
			++Current;
		}
		if (!Dodge()) Evade();
		Watch_Progress();
	}
	Measure_Pace(ready);
}

void Pilot::Measure_Pace(bool ready)
{
	static const char *const reasons[] = {"-", "path", "wait", "fight", "ladder", "held_up", "goal"};
	const Vector3 walked = ready && Pace_Known ? Position - Pace_Position : Vector3(0, 0, 0);
	const float way = walked.Length();
	const bool usable = ready && Pace_Known && way < 5;	// not across a teleport
	// On foot, a level camera can fill the view with the next steep ramp.
	// Follow actual terrain only during directed walks. Targeting owns its pitch.
	if (usable && !Ride && Keep_Course() && Path_Action == PathClass::ACTION_NONE &&
		Star->Peek_Human_Phys() && Star->Peek_Human_Phys()->Is_In_Contact()) {
		Road_Slope = CampaignPilotCamera::Road_Slope(Road_Slope, Flat(walked), walked.Z, Step);
	} else Road_Slope = 0;
	Pace_Position = Position;
	Pace_Known = ready;
	if (!usable) { Stop_Start = -1; return; }
	const float most = Ride ? Ride->Get_Max_Speed() : Star->Get_Max_Speed();
	const char *verb = Out_Of_Goals() ? "wait" : Goals[Current].verb;
	const int state = Star->Get_Human_State()->Get_State();
	Pace now = WALKING;
	if (way < 0.2f * most * Step) {
		now = Star->Is_On_Ladder() || state == HumanStateClass::TRANSITION ? LADDER :
			Moving ? HELD_UP : Path_Wait ? WAIT_PATH :
			!strcmp(verb, "wait") || !strncmp(verb, "until-", 6) ? WAIT_GOAL : Fighting ? FIGHT : AT_GOAL;
	}
	Pace_Time[now] += Step;
	Pace_Way += way;
	Pace_Possible += most * Step;
	Pace_Best = std::max(Pace_Best, way / Step);
	if (now != WALKING) {
		if (Stop_Start < 0) { Stop_Start = Now; Stop_Reason = now; }
	} else if (Stop_Start >= 0) {
		if (Now - Stop_Start > 0.2f) {
			++Stops;
			Log("stop seconds=%.2f reason=%s goal=%d", Now - Stop_Start, reasons[Stop_Reason], Current + 1);
		}
		Stop_Start = -1;
	}
}

void Pilot::Report_Pace()
{
	float all = 0;
	for (float time : Pace_Time) all += time;
	if (all < 1) return;
	Say("pace seconds=%.1f walking=%.1f path=%.1f wait=%.1f fight=%.1f ladder=%.1f held_up=%.1f goal=%.1f "
		"stops=%d metres=%.0f mean=%.2f of=%.2f best=%.2f", all, Pace_Time[WALKING], Pace_Time[WAIT_PATH],
		Pace_Time[WAIT_GOAL], Pace_Time[FIGHT], Pace_Time[LADDER], Pace_Time[HELD_UP], Pace_Time[AT_GOAL],
		Stops, Pace_Way, Pace_Way / all, Pace_Possible / all, Pace_Best);
	Say("fight seconds=%.1f unseen=%.1f aiming=%.1f empty=%.1f firing=%.1f", Fight_Time, Unseen_Time, Aim_Time,
		Reload_Time, Fire_Time);
}

bool Pilot::Load(const char *text, const char *mission, bool assisted)
{
	snprintf(Mission, sizeof(Mission), "%.23s", mission && *mission ? mission : "-");
	Assisted = assisted;
	const int lines = Read_Route(text, Goals);
	for (int i = 0; i < lines; ++i) {
		if (strcmp(Goals[i].verb, "keys-not")) { Goals[Goal_Count++] = Goals[i]; continue; }
		for (const char *at = Goals[i].target; *at; at += strcspn(at, " "), at += strspn(at, " "))
			Keys_Not |= 1 << (atoi(at) & 31);
	}
	Say("begin mission=%s goals=%d class=%s", Mission, Goal_Count, Assisted ? "ASSISTED" : "UNASSISTED");
	return Goal_Count > 0;
}

void Pilot::Finish(const char *reason)
{
	Report(reason);
	Report_Pace();
	Drop_Path();
	if (Next_Solver) PathMgrClass::Return_Path_Object(Next_Solver);
	Next_Solver = NULL;
	if (Assisted) Make_Mortal(true);
	if (Assisted) Say("assist total teleports=%d skipped_goals=%d restored=%.0f", Teleports, Skips, Restored);
	if (strcmp(reason, "mission_won") && strcmp(reason, "restart"))
		Say("end reason=%s mission=%s goal=%d/%d", reason, Mission, std::min(Current + 1, Goal_Count), Goal_Count);
}

Pilot *g_pilot = NULL;

bool Current_Pad(CampaignPilotPad &pad)
{
	if (g_pilot) pad = g_pilot->Pad;
	return g_pilot != NULL;
}

} // namespace

bool Campaign_Pilot_Enter_Level(const char *archive, bool easy)
{
	int level = -1;
	for (int i = 0; i < CampaignFlowDescriptions.Count(); ++i) {
		const char *entry = CampaignFlowDescriptions[i];
		if (strncmp(entry, "Level ", 6) || stricmp(entry + 6, archive)) continue;
		if (level != -1) return false;
		level = i;
	}
	if (level < 0) return false;
	if (level == 0) {
		CampaignManager::Start_Campaign(easy ? 0 : 1);
		return CampaignManager::Current_Level_Matches_Archive(archive);
	}
	// The flow position is private; the save format is its original way in.
	if (strncmp(CampaignFlowDescriptions[level - 1], "Movie ", 6)) return false;
	unsigned char seed[64] = {};
	RAMFileClass file(seed, sizeof(seed));
	if (!file.Open(FileClass::WRITE)) return false;
	ChunkSaveClass save(&file);
	const int previous = level - 1, backdrop = 0;
	save.Begin_Chunk(906011356);
	WRITE_MICRO_CHUNK(save, 1, previous);
	WRITE_MICRO_CHUNK(save, 2, backdrop);
	save.End_Chunk();
	const int length = file.Size();
	file.Close();
	if (save.Has_Error() || length <= 0 || length > int(sizeof(seed))) return false;
	RAMFileClass input(seed, length);
	if (!input.Open(FileClass::READ)) return false;
	ChunkLoadClass reader(&input);
	const bool loaded = CampaignManager::Load(reader);
	input.Close();
	if (!loaded || CampaignManager::Current_Level_Matches_Archive(archive)) return false;
	// Match the original difficulty selection before an isolated level start.
	if (easy) CombatManager::Set_Difficulty_Level(0);
	CampaignManager::Continue();
	return CampaignManager::Current_Level_Matches_Archive(archive);
}

bool Campaign_Pilot_Start(const char *route_text, const char *mission, bool assisted)
{
	Campaign_Pilot_Stop("restart");
	g_pilot = new Pilot;
	if (g_pilot->Load(route_text, mission, assisted)) {
		Renegade_Set_Pad_Source(Current_Pad);
		return true;
	}
	delete g_pilot;
	g_pilot = NULL;
	return false;
}

CampaignPilotState Campaign_Pilot_Frame()
{
	if (!g_pilot) return PILOT_IDLE;
	if (g_pilot->Blocked) return PILOT_BLOCKED;
	g_pilot->Think();
	if (g_pilot->Blocked) {
		g_pilot->Drop_Path();
		g_pilot->Pad = CampaignPilotPad();
		return PILOT_BLOCKED;
	}
	return g_pilot->Out_Of_Goals() ? PILOT_ROUTE_DONE : PILOT_PLAYING;
}

#if defined(RENEGADE_HOST_ABI_TEST)
void Campaign_Pilot_Stop_After_Goal(unsigned number)
{
	if (g_pilot) g_pilot->Stop_After_Goal = number;
}

bool Campaign_Pilot_Continue_From_Checkpoint(unsigned saved, unsigned through)
{
	return g_pilot && g_pilot->Continue_From_Checkpoint(saved, through);
}

void Campaign_Pilot_Zone_Entered(int zone, int player, float x, float y, float z)
{
	if (g_pilot) g_pilot->Observe_Zone(zone, player, x, y, z);
}

bool Campaign_Pilot_Completed_Goal(unsigned number)
{
	return g_pilot && number && number <= MAX_GOALS && g_pilot->Completed[number - 1];
}
#endif

void Campaign_Pilot_Stop(const char *reason)
{
	if (!g_pilot) return;
	Renegade_Set_Pad_Source(NULL);
	g_pilot->Finish(reason);
	delete g_pilot;
	g_pilot = NULL;
}

#endif

// Renegade Vita, the PS Vita and PlayStation TV port. Copyright (C) 2026 TheGh0stShip and contributors.
// GNU GPL version 3 with EA's additional terms, see LICENSE-NOTICE.md. https://github.com/TheGh0stShip/RenegadeVita
