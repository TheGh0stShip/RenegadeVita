// Engine action callbacks and mission scripts are pulled from staging by
// test_m05_resistance_replies.py. Timers, movement and dialogue are simulated.
#include <cassert>
#include <cstdio>
#include <string>
#include <vector>
#include "prio.inc"
#define RUN 1.0f
#define DECLARE_SCRIPT(n, p) struct n : Script
#define REGISTER_VARIABLES() void Reg()
#define SAVE_VARIABLE(v, i) (void)v
#define STAR (&star)
enum { M05_CUSTOM_ACTIVATE = 5001, M05_CACHE_CIV_KILLED = 5021 };
enum ActionCompleteReason { ACTION_COMPLETE_NORMAL, ACTION_COMPLETE_LOW_PRIORITY, ACTION_COMPLETE_PATH_BAD_START,
	ACTION_COMPLETE_PATH_BAD_DEST, ACTION_COMPLETE_MOVE_NO_PROGRESS_MADE, ACTION_COMPLETE_ATTACK_OUT_OF_RANGE,
	ACTION_COMPLETE_CONVERSATION_ENDED = 10, ACTION_COMPLETE_CONVERSATION_INTERRUPTED, ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT };
struct Vector3 { float X, Y, Z; Vector3(float a=0,float b=0,float c=0):X(a),Y(b),Z(c){} };
struct GameObject; struct Script;
struct ActionParamsStruct { float Priority=0; int ObserverID=0, ActionID=0;
	void Set_Basic(Script*, float p, int id) { Priority=p; ObserverID=1; ActionID=id; }
	template<class T> void Set_Movement(T, float, float) {} };
struct Script { int Get_ID() { return 1; }
	virtual void Created(GameObject*) {} virtual void Poked(GameObject*,GameObject*) {} virtual void Killed(GameObject*,GameObject*) {}
	virtual void Custom(GameObject*,int,int,GameObject*) {} virtual void Timer_Expired(GameObject*,int) {}
	virtual void Action_Complete(GameObject*,int,ActionCompleteReason) {} };
// Real engine names over a minimal observer list.
struct GameObjObserverList { std::vector<Script*> v; int Count() const { return v.size(); } Script* operator[](int i) const { return v[i]; } };
struct GameObject { GameObjObserverList o; const GameObjObserverList& Get_Observers() { return o; } };
using SmartGameObj = GameObject;
struct ActionCodeClass {};
struct ActionClass { ActionCodeClass* ActionCode=nullptr; ActionParamsStruct Parameters; SmartGameObj* Obj;
	SmartGameObj* Get_Action_Obj() { return Obj; } void Set_Action_Code(ActionCodeClass* c) { delete ActionCode; ActionCode=c; }
	void Done(int); bool Reset(float); void Notify_Completed(int,int,int); bool Request_Action(ActionCodeClass*, const ActionParamsStruct&); };
#include "action.inc"
static GameObject star, civ, other;
static ActionClass action;
struct Timer { float t; int id; };
static std::vector<Timer> timers; static float now;
static bool key; struct Conv { int id=0, act=0; bool live=false; GameObject* mon=nullptr; } conv; static int lines;
static std::string last_line;
static Script* script;
static void Finish(ActionCompleteReason r) { if(!conv.live) return; conv.live=false; if(conv.mon) script->Action_Complete(conv.mon, conv.act, r); }
struct Cmd {
	bool Is_A_Star(GameObject* o) { return o==&star; } GameObject* Find_Object(int id) { return id==100033?&civ:&other; }
	void Enable_HUD_Pokable_Indicator(GameObject*,bool){} void Set_Innate_Is_Stationary(GameObject*,bool){} void Innate_Disable(GameObject*){} void Innate_Enable(GameObject*){}
	void Send_Custom_Event(GameObject*, GameObject* to, int t, int p, float) { if(to==&civ) script->Custom(to,t,p,nullptr); }
	GameObject* Create_Object(const char*, Vector3) { return &other; } void Set_Facing(GameObject*,float){} void Attach_Script(GameObject*,const char*,const char*){}
	void Enable_Spawner(int,bool){} void Set_Innate_Soldier_Home_Location(GameObject*,Vector3,float){} Vector3 Get_Position(GameObject*) { return {}; }
	int Get_Action_ID(GameObject*) { return action.Parameters.ActionID; } bool Is_Performing_Pathfind_Action(GameObject*) { return false; }
	void Start_Timer(GameObject*, Script*, float d, int id) { timers.push_back({now+d,id}); }
	void Action_Reset(GameObject*, float p) { action.Reset(p); }
	void Action_Goto(GameObject*, const ActionParamsStruct& p) { action.Request_Action(new ActionCodeClass, p); }
	int Create_Conversation(const char* line, int=0, float=0, bool=true) { last_line=line; conv=Conv{conv.id+1}; conv.live=true; ++lines; return conv.id; }
	void Join_Conversation(GameObject*,int,bool=true,bool=true){}
	void Stop_Conversation(int) { Finish(ACTION_COMPLETE_CONVERSATION_INTERRUPTED); }
	// Engine: a finished conversation is no longer found, a refused one ends inside Start.
	void Start_Conversation(int, int a=0) { conv.act=a; if(key) Finish(ACTION_COMPLETE_CONVERSATION_INTERRUPTED); }
	void Monitor_Conversation(GameObject* o, int) { if(conv.live) conv.mon=o; }
} cmds, *Commands=&cmds;
#include "scripts.inc"
static void Run(float sec) { float end=now+sec;
	for(;;) { int b=-1; for(int i=0;i<(int)timers.size();++i) if(timers[i].t<=end && (b<0||timers[i].t<timers[b].t)) b=i;
		if(b<0) break; Timer t=timers[b]; timers.erase(timers.begin()+b); now=t.t; script->Timer_Expired(&civ,t.id); } now=end; }
static void Setup(Script* s) { script=s; civ.o.v={s}; action.Set_Action_Code(nullptr); action=ActionClass{}; action.Obj=&civ; timers.clear(); now=0; key=false; conv=Conv{}; lines=0; s->Created(&civ); }
static bool Walking(int id) { return action.ActionCode && action.Parameters.ActionID==id; }
static void Arrive() { action.Done(ACTION_COMPLETE_NORMAL); }
static int bad; static void Check(const char* n, bool ok) { printf("%s %s\n", ok?"PASS":"FAIL", n); bad+=!ok; }
static void Poke() { script->Poked(&civ,&star); }
static void CheckRadio() {
	M03_Beach_Radio radio;
	Setup(&radio);
	key = true;
	Poke();
	key = false;
	assert(lines == 1 && last_line == "M03CON044");
	for (const char *line : {"M03CON044", "M03CON045", "M03CON046"}) {
		const int n = lines;
		Poke();
		Poke(); // No overlap while speaking.
		assert(lines == n + 1 && last_line == line);
		Finish(ACTION_COMPLETE_CONVERSATION_INTERRUPTED);
		Poke();
		assert(lines == n + 2 && last_line == line);
		Finish(ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT);
		Poke();
		assert(lines == n + 3 && last_line == line);
		Finish(ACTION_COMPLETE_CONVERSATION_ENDED);
	}
	const int n = lines;
	Poke();
	assert(lines == n);
}
int main() {
	CheckRadio();
	const auto END=ACTION_COMPLETE_CONVERSATION_ENDED, CUT=ACTION_COMPLETE_CONVERSATION_INTERRUPTED;
	{ M05_Civ_Lead s; Setup(&s); Poke(); Finish(END); Check("guide walks after first line", Walking(1));
	  Run(3); Poke(); Finish(END); Arrive(); Run(12); Check("guide holds", !Walking(1));
	  Poke(); Finish(END); Run(2); Check("guide: hold at 3 s, then move again", Walking(1)); }
	{ M05_Civ_Lead s; Setup(&s); Poke(); Finish(END); Run(8); Poke(); Finish(END); Arrive(); Run(12);
	  Check("guide: hold order still accepted at 8 s", !Walking(1)); Poke(); Finish(END); Run(2); Check("guide: 8 s hold released", Walking(1)); }
	{ M05_Civ_Lead s; Setup(&s); Poke(); Finish(END); Run(3); Arrive(); int n=lines; Poke(); Check("guide: not pokable after arrival", lines==n); }
	{ M05_Civ_Lead s; Setup(&s); key=true; Poke(); Check("guide: first line refused by key radio, still leads", Walking(1)); }
	{ M05_Cache_Escort s; Setup(&s); Poke(); Finish(END); Check("escort walks after first line", Walking(0));
	  Run(2); Poke(); Finish(END); Arrive(); Run(9); Poke(); Finish(END); Check("escort: normal hold and release", Walking(0)); }
	{ M05_Cache_Escort s; Setup(&s); Poke(); Finish(END); Run(2); key=true; Poke(); Arrive(); Run(9); key=false;
	  Check("escort holds (line refused)", !Walking(0)); Poke(); Finish(END); Check("escort: hold line refused by key radio, then released", Walking(0)); }
	{ M05_Cache_Escort s; Setup(&s); Poke(); Finish(END); Run(2); Poke(); Finish(CUT); Arrive(); Run(9);
	  Poke(); Finish(END); Check("escort: hold line cut off by key radio, then released", Walking(0)); }
	action.Set_Action_Code(nullptr);
	printf("%d failed\n", bad); return bad!=0;
}
