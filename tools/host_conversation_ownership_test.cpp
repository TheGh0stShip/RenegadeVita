// Compile the staged dialogue manager and participant transitions with recording actors.
#include <cassert>
#include <cstdio>
#include <functional>
#include <vector>
#include <cstdint>
#include <strings.h>

#define strcmpi strcasecmp

#define WWASSERT assert
#define WWASSERT_PRINT(expr, ...) assert(expr)
#define REF_PTR_RELEASE(p) do { if (p) (p)->Release_Ref(); (p) = nullptr; } while (0)
#define A35_Campaign_Flight_Conversation_Transition(...) ((void)0)
#define SCRIPT_TRACE(...) ((void)0)
struct TimeManager { static float Get_Frame_Seconds() { return 0.033f; } };

enum ActionCompleteReason {
    ACTION_COMPLETE_CONVERSATION_INTERRUPTED,
    ACTION_COMPLETE_CONVERSATION_ENDED,
    ACTION_COMPLETE_CONVERSATION_UNABLE_TO_INIT
};
enum { CUSTOM_EVENT_CONVERSATION_REMARK_STARTED = 1, CUSTOM_EVENT_CONVERSATION_REMARK_ENDED };

template<class T> struct List {
    std::vector<T *> items;
    int Count() const { return int(items.size()); }
    void Add(T *p) { items.push_back(p); }
    T *operator[](int i) const { return items.at(i); }
    void Delete(int i) { items.erase(items.begin()+i); }
    void Delete_All() { items.clear(); }
};

struct ActiveConversationClass;
struct Vector3 {};
struct ActionParamsStruct {
    int Priority, ActionID, ObserverID;
    void Join_Conversation(int) {}
};
struct PathfindClass {
    int queries = 0;
    static PathfindClass *Get_Instance() { static PathfindClass path; return &path; }
    bool Find_Random_Spot(Vector3, int, Vector3 *) { ++queries; return true; }
};
struct SoldierObserverClass {
    int resets = 0;
    void Reset_Conversation_Timer() { ++resets; }
};
struct SoldierGameObj {
    SoldierObserverClass ai;
    int stops = 0, moves = 0, cancel = 0, lines = 0;
    bool loiters = true;
    SoldierGameObj *As_SoldierGameObj() { return this; }
    SoldierObserverClass *Get_Innate_Controller() { return &ai; }
    void Set_Loiters_Allowed(bool value) { loiters = value; }
    void Stop_Current_Speech() { ++stops; }
    void Cancel_Look_At() { ++cancel; }
    bool Is_Human_Controlled() { return false; }
    bool Is_Dead() { return false; }
    bool Is_Destroyed() { return false; }
    SoldierGameObj *Get_Action() { return this; }
    void Have_Conversation(ActionParamsStruct) { ++moves; }
    static float Say_Dynamic_Dialogue(int, SoldierGameObj *s, SoldierGameObj ** = nullptr) {
        if (s) ++s->lines;
        return 3.0f;
    }
    void Release_Ref() { assert(false); }
};
struct PhysicalGameObj : SoldierGameObj {
    ActiveConversationClass *ActiveConversation = nullptr;
#include "conversation_owner.inc"
    void Set_Conversation(ActiveConversationClass *owner);
    void Get_Position(Vector3 *) {}
    SoldierGameObj *As_SmartGameObj() { return this; }
    void Set_Animation(const char *, bool) { assert(false); }
};
struct OratorClass {
    enum { FLAG_DONT_MOVE, FLAG_TEMP_DONT_FACE, FLAG_DONT_FACE, FLAG_DONT_TURN_HEAD };
    bool flags[4]{};
    PhysicalGameObj *actor = nullptr;
    void Initialize(PhysicalGameObj *p) { actor = p; }
    void Set_ID(int) {}
    void Set_Flag(int i, bool v) { flags[i] = v; }
    bool Get_Flag(int i) const { return flags[i]; }
    PhysicalGameObj *Get_Game_Obj() { return actor; }
    void Set_Position(const Vector3 &) {}
};
struct ConversationRemarkClass {
    int Get_Orator_ID() { return 0; }
    int Get_Text_ID() { return 42; }
    struct Name { int Get_Length() const { return 0; } operator const char *() const { return ""; } };
    Name Get_Animation_Name() { return {}; }
};
struct ConversationClass {
    bool key;
    const char *name = "";
    int id = 0;
    int refs = 1;
    int Get_ID() const { return id; }
    const char *Get_Name() const { return name; }
    void Add_Ref() { assert(refs >= 1); ++refs; }
    void Release_Ref() { assert(refs >= 2); --refs; }
    bool Is_Key() { return key; }
    int Get_Remark_Count() { return 3; }
    void Get_Remark_Info(int, ConversationRemarkClass &) {}
};
struct ConversationMgrClass {
    enum { CATEGORY_GLOBAL, CATEGORY_LEVEL, CATEGORY_MAX };
    static inline List<ConversationClass> ConversationList[CATEGORY_MAX];
    static ConversationClass *Find_Conversation(const char *);
    static ConversationClass *Find_Conversation(int);
    static inline List<ActiveConversationClass> ActiveConversationList;
    static bool Is_Key_Conversation_Playing();
    static ActiveConversationClass *Find_Active_Conversation(int);
    static void Think();
};
struct ActiveConversationClass {
    enum { STATE_INITIALIZING, STATE_WAITING_FOR_AUDIENCE, STATE_TALKING, STATE_FINISHED };
    int State = STATE_INITIALIZING, CurrentRemark = -1, OratorSpokenBitmask = 0;
    int ActionID = 0, ID = 0, Priority = 0, refs = 1, notifications = 0, ticks = 0;
    int endReason = -1;
    float InitializingTimeLeft = 5;
    int Get_ID() { return ID; }
    bool interruptible = true;
    Vector3 CentralPos;
    List<OratorClass> OratorList;
    SoldierGameObj *CurrentSound = nullptr;
    float NextRemarkTimer = 0;
    ConversationClass *Conversation;
    std::function<void()> onEnd;
    std::vector<int> notices;
    int stopOn = 0;
    explicit ActiveConversationClass(ConversationClass &definition) : Conversation(&definition) {
        ConversationMgrClass::ActiveConversationList.Add(this);
    }
    ~ActiveConversationClass() { assert(!refs && !OratorList.Count()); }
    void Add_Ref() { assert(refs > 0); ++refs; }
    void Release_Ref() { assert(refs > 0); --refs; }
    ConversationClass *Peek_Conversation() { return Conversation; }
    bool Is_Finished() { return State == STATE_FINISHED; }
    void Set_Is_Interruptable(bool on) { interruptible = on; }
    void Notify_Monitors_On_End(ActionCompleteReason reason) {
        assert(++notifications == 1);
        endReason = reason;
        if (onEnd) onEnd();
    }
    void Notify_Monitors(int kind, int) {
        notices.push_back(kind);
        if (kind == stopOn) Stop_Conversation(ACTION_COMPLETE_CONVERSATION_INTERRUPTED);
    }
    void Stop_Current_Sound() {}
    void Control_Orator(SoldierGameObj *) {}
    void Check_For_Audience() { ++ticks; }
    bool Is_Audience_In_Place() { return true; }
    void Think();
    void Start_Conversation();
    void Stop_Conversation(ActionCompleteReason reason = ACTION_COMPLETE_CONVERSATION_ENDED);
    void Free_Orator_List();
    OratorClass *Add_Orator(PhysicalGameObj *);
    void Say_Next_Remark();
};
void PhysicalGameObj::Set_Conversation(ActiveConversationClass *owner)
{
    if (owner) owner->Add_Ref();
    if (ActiveConversation) ActiveConversation->Release_Ref();
    ActiveConversation = owner;
}
#include "conversation_methods.inc"

static void Check_Definition_Ownership()
{
    using Manager = ConversationMgrClass;
    auto &globals = Manager::ConversationList[Manager::CATEGORY_GLOBAL];
    auto &level = Manager::ConversationList[Manager::CATEGORY_LEVEL];
    ConversationClass global{false, "M10CON004", 101510};
    ConversationClass local{true, "M10CON004", 5};
    ConversationClass duplicate{false, "m10con004", 5};
    ConversationClass same_id{false, "Other", 101510};
    auto check = [&](auto key, ConversationClass *expected) {
        auto *result = Manager::Find_Conversation(key);
        assert(result == expected);
        for (auto *item : {&global, &local, &duplicate, &same_id})
            assert(item->refs == 1 + (item == expected));
        REF_PTR_RELEASE(result);
        assert(global.refs == 1 && local.refs == 1 && duplicate.refs == 1 && same_id.refs == 1);
    };
    globals.Add(nullptr);
    globals.Add(&global);
    check("M10CON004", &global);
    check(5, nullptr);
    for (int i = 0; i < 64; ++i) {
        level.Add(nullptr);
        level.Add(&local);
        level.Add(&duplicate);
        check("m10Con004", &local);
        check(5, &local);
        check(101510, &global);
        level.Add(&same_id);
        check(101510, &same_id);
        check("other", &same_id);
        check("absent", nullptr);
        check(-1, nullptr);
        level.Delete_All();
        check("M10CON004", &global);
        check(101510, &global);
    }
    globals.Delete_All();
    check("M10CON004", nullptr);
}

int main()
{
    Check_Definition_Ownership();
    using Manager = ConversationMgrClass;
    ConversationClass key{true}, ordinary{false};
    PhysicalGameObj actor;
    {
        ActiveConversationClass primary(key);
        primary.Add_Orator(&actor);
        primary.Start_Conversation();
        primary.Say_Next_Remark();
        assert(actor.lines == 1 && !actor.loiters && !primary.interruptible);
        const int queries = PathfindClass::Get_Instance()->queries;
        ActiveConversationClass refused(ordinary);
        refused.Add_Orator(&actor);
        refused.Add_Orator(nullptr);
        refused.Add_Orator(nullptr);
        refused.Start_Conversation();
        assert(refused.Is_Finished() && refused.notifications == 1);
        assert(refused.endReason == ACTION_COMPLETE_CONVERSATION_INTERRUPTED);
        assert(actor.Owns_Conversation(&primary) && !actor.stops && !actor.cancel);
        assert(!actor.loiters && !actor.moves && !actor.ai.resets);
        assert(PathfindClass::Get_Instance()->queries == queries);
        Manager::Think();
        assert(!refused.refs && primary.refs == 2 && primary.ticks == 1);

        // An end callback can immediately start an ordinary successor.
        ActiveConversationClass next(ordinary);
        next.Add_Orator(&actor);
        primary.onEnd = [&] {
            assert(!Manager::Is_Key_Conversation_Playing());
            next.Start_Conversation();
        };
        primary.Stop_Conversation(ACTION_COMPLETE_CONVERSATION_ENDED);
        Manager::Think();
        assert(!primary.refs && actor.Owns_Conversation(&next) && !next.Is_Finished());
        next.Stop_Conversation();
        Manager::Think();
        assert(actor.loiters && !actor.ActiveConversation);
    }
    {
        // A stopped newer key may still be linked when the manager runs.
        ActiveConversationClass older(key), newer(key);
        older.Add_Orator(&actor);
        older.Start_Conversation();
        newer.Add_Orator(&actor);
        newer.Start_Conversation();
        newer.Stop_Conversation();
        Manager::Think();
        assert(!older.Is_Finished() && older.ticks == 1 && !newer.refs);
        assert(actor.Owns_Conversation(&older) && !actor.loiters);
        older.Stop_Conversation();
        Manager::Think();
    }
    {
        // Two real keys compete. Only the latest one retains the shared actor.
        ActiveConversationClass first(key), last(key);
        first.Add_Orator(&actor);
        first.Start_Conversation();
        first.Say_Next_Remark();
        last.Add_Orator(&actor);
        last.Start_Conversation();
        // A key may begin with a different speaker. The previous remark
        // must already be silent before the replacement has spoken.
        int stops = actor.stops;
        Manager::Think();
        assert(!first.refs && last.refs == 2 && actor.Owns_Conversation(&last));
        assert(first.endReason == ACTION_COMPLETE_CONVERSATION_ENDED);
        assert(actor.stops > stops && !actor.loiters);
        last.Say_Next_Remark();
        stops = actor.stops;
        Manager::Think();
        assert(actor.stops == stops && !actor.loiters);
        last.Stop_Conversation();
        Manager::Think();
    }
    {
        ActiveConversationClass early(ordinary), late(ordinary);
        early.Add_Orator(&actor);
        late.Add_Orator(&actor);
        late.Start_Conversation();
        late.Say_Next_Remark();
        const int stops = actor.stops;
        early.Start_Conversation();
        assert(actor.Owns_Conversation(&late));
        early.Stop_Conversation();
        assert(actor.stops == stops && !actor.loiters);
        late.Stop_Conversation();
        Manager::Think();
    }
    {
        ActiveConversationClass first(key), next(ordinary);
        first.ID = 37;
        first.Add_Orator(&actor);
        first.Start_Conversation();
        first.onEnd = [&] {
            assert(first.refs == 2);
            next.Add_Orator(&actor);
            next.Start_Conversation();
            Stop_Conversation(37);
        };
        Stop_Conversation(37);
        assert(first.refs == 1 && first.endReason == ACTION_COMPLETE_CONVERSATION_INTERRUPTED);
        Manager::Think();
        assert(!first.refs && actor.Owns_Conversation(&next));
        next.Stop_Conversation();
        Manager::Think();
    }
    for (int stop : {CUSTOM_EVENT_CONVERSATION_REMARK_ENDED, CUSTOM_EVENT_CONVERSATION_REMARK_STARTED}) {
        ActiveConversationClass line(ordinary);
        line.Add_Orator(&actor);
        line.Start_Conversation();
        line.Say_Next_Remark();
        const int spoken = actor.lines;
        line.stopOn = stop;
        line.Say_Next_Remark();
        assert(line.Is_Finished() && line.notifications == 1 && actor.lines == spoken);
        assert(line.notices.back() == stop);
        Manager::Think();
    }
    assert(!Manager::ActiveConversationList.Count());
    puts("dialogue ownership passed");
}
