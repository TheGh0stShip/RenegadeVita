"""Exercise the staged WWNet, purchase and Combat callbacks under ASan/UBSan."""
from pathlib import Path
import unittest

from tools.test_campaign_and_round_binding import run_cpp

ROOT = Path(__file__).resolve().parents[1]


def method(file, name, prefix='void '):
    source = (ROOT / 'staging' / file).read_text('latin1')
    start = source.index(name)
    return prefix + source[start:source.index('\n}', start) + 2] + '\n'


class MatchReplication(unittest.TestCase):
    def test_viewer_team_is_independent_of_script_and_animation_visibility(self):
        render = (ROOT / 'staging/ww3d2/rendobj.h').read_text('latin1')
        bits = render[render.index('COLLISION_TYPE_MASK ='):render.index('mutable unsigned long\t\tBits;')]
        visibility = render[render.index('Is_Really_Visible(void)'):render.index('Set_Animation_Hidden(int onoff)')]
        visibility = 'virtual int ' + visibility[:visibility.rindex('virtual void')]
        visibility += next(row for row in render.splitlines() if 'Set_Animation_Hidden(int onoff)' in row)
        header = (ROOT / 'port/platform/renegade_physical_rare.h').read_text()
        visible = method('combat/physicalgameobj.cpp', 'PhysicalGameObj::Is_Team_Visible()', 'bool ')
        run_cpp(r"""
#include <cassert>
#include <cstddef>
""" + header[header.index('enum {'):header.index('struct RenegadePhysicalRarePrefix')] + """
struct Render {
    static constexpr int COLLISION_TYPE_ALL = 1;
    enum { """ + bits + """
    unsigned long Bits = DEFAULT_BITS;
""" + visibility + r"""
};
struct PhysicalGameObj {
    int TeamVisibility, team;
    int Get_Player_Type() const { return team; }
    bool Is_Team_Visible();
};
PhysicalGameObj *COMBAT_STAR;
""" + visible + r"""
int main() {
    PhysicalGameObj tagged{0,0}, viewer{0,1};
    Render model;
    model.Set_Visible(true);
    assert(tagged.Is_Team_Visible() && model.Is_Really_Visible());
    tagged.TeamVisibility = 1;
    assert(!tagged.Is_Team_Visible());
    COMBAT_STAR = &viewer;
    for (int team=0;team<2;++team) {
        tagged.team=team;
        for (int mode=0;mode<3;++mode) {
            tagged.TeamVisibility=mode;
            for (int i=0;i<6;++i) {
                viewer.team=i%2;
                bool show = !mode || (mode==1 ? team==viewer.team : team!=viewer.team);
                assert(tagged.Is_Team_Visible()==show);
                model.Set_Team_Hidden(!show);
                for (int mask=0;mask<4;++mask) {
                    model.Set_Animation_Hidden(mask&1);
                    model.Set_Hidden(mask&2);
                    assert(model.Is_Really_Visible()==(show && !mask));
                    assert(model.Is_Not_Hidden_At_All()==(show && !mask));
                    assert(model.Is_Team_Hidden()!=show);
                    assert(model.Is_Hidden()==bool(mask&2));
                    assert(model.Is_Animation_Hidden()==bool(mask&1));
                }
            }
        }
    }
    COMBAT_STAR=&tagged;
    assert(tagged.Is_Team_Visible());
    assert(!Renegade_Team_Can_See(3,0,0));
}
""")

    def test_tt_radar_icons_stay_within_the_original_texture_tables(self):
        source = (ROOT / 'staging/combat/radar.cpp').read_text('latin1')
        header = (ROOT / 'staging/combat/radar.h').read_text('latin1')
        header_parts = [header[header.index(begin):header.index('};', header.index(begin)) + 2]
                        for begin in ('BLIP_SHAPE_TYPE_NONE', 'BLIP_COLOR_TYPE_NOD')]
        blips = source[source.index('enum\t{ LAST_SERVER_BLIP_SHAPE'):source.index('float\tRadarManager::Add_Blip')]
        run_cpp(r"""
#include <cassert>
#include <climits>
#include <initializer_list>
struct RadarManager {
    enum { """ + header_parts[0] + """
    enum { """ + header_parts[1] + """
};
""" + blips + r"""
int main() {
    for(int i=-256;i<256;++i) {
        int shape=Drawable_Blip_Shape(i),color=Drawable_Blip_Color(i);
        assert(shape >= 0 && shape < RadarManager::NUM_BLIP_SHAPE_TYPES);
        assert(color >= 0 && color < RadarManager::NUM_BLIP_COLOR_TYPES);
        assert(shape==(i<0 || i>12 ? 0 : (i<5 ? i : 3)));
        assert(color==(i<0 || i>=8 ? 2 : i));
    }
    for(int i : {INT_MIN, INT_MAX}) {
        assert(Drawable_Blip_Shape(i)==0 && Drawable_Blip_Color(i)==2);
    }
}
""")

    def test_early_destruction_during_delete_queue(self):
        manager = 'wwnet/networkobjectmgr.cpp'
        body = ''.join(method(manager, 'NetworkObjectMgrClass::' + fn + ' (')
                       for fn in ('Register_Object', 'Unregister_Object', 'Register_Object_For_Deletion',
                                  'Delete_Pending', 'Forget_Object_For_Deletion'))
        destructor = method('wwnet/networkobject.cpp', 'NetworkObjectClass::~NetworkObjectClass (', '')
        run_cpp(r"""
#include <algorithm>
#include <cassert>
#include <vector>
#define WWDEBUG_SAY(x)
#define WWASSERT(x) assert(x)
static int PendingCursor=-1, destroyed;
struct NetworkObjectClass;
struct List : std::vector<NetworkObjectClass *> {
    int Count(){return size();}
    void Insert(int n,NetworkObjectClass *p){insert(begin()+n,p);}
    int ID(NetworkObjectClass *p){auto it=find(begin(),end(),p);return it==end()?-1:it-begin();}
    void Delete(int n){erase(begin()+n);}
    void Add(NetworkObjectClass *p){push_back(p);}
    void Reset_Active(){clear();}
};
struct NetworkObjectMgrClass {
    inline static List _ObjectList, _DeletePendingList;
    inline static bool _IsLevelLoading;
    static bool Find_Object(int,int *);
    static void Register_Object(NetworkObjectClass *);
    static void Unregister_Object(NetworkObjectClass *);
    static void Register_Object_For_Deletion(NetworkObjectClass *);
    static void Forget_Object_For_Deletion(NetworkObjectClass *);
    static void Delete_Pending();
};
using M=NetworkObjectMgrClass;
struct NetworkObjectClass {
    int id;
    bool IsDeletePending=false;
    NetworkObjectClass *also=nullptr, *later=nullptr;
    explicit NetworkObjectClass(int i):id(i){M::Register_Object(this);}
    ~NetworkObjectClass();
    int Get_Network_ID(){return id;}
    bool Is_Delete_Pending(){return IsDeletePending;}
    void defer(){IsDeletePending=true; M::Register_Object_For_Deletion(this);}
    void Delete(){
        ++destroyed;
        if(also) {delete also; M::Delete_Pending();}
        if(later) later->defer();
        delete this;
    }
};
bool M::Find_Object(int id,int *n) {
    *n=0;
    for(auto *p:_ObjectList){if(p->id==id) return true; ++*n;}
    return false;
}
""" + body + destructor + r"""
int main() {
    auto *a=new NetworkObjectClass(1), *b=new NetworkObjectClass(2);
    auto *c=new NetworkObjectClass(3), *d=new NetworkObjectClass(4);
    auto *duplicate=new NetworkObjectClass(1);
    delete duplicate;
    assert(M::_ObjectList.size()==4 && M::_ObjectList[0]==a);
    a->also=b; a->later=d;
    a->defer(); b->defer(); c->defer(); c->defer();
    delete c;
    M::_IsLevelLoading=true; M::Delete_Pending();
    assert(!destroyed && M::_DeletePendingList.size()==3);
    M::_IsLevelLoading=false; M::Delete_Pending();
    assert(destroyed==2 && M::_ObjectList.empty() && M::_DeletePendingList.empty());
    for(int i=1;i<=2048;++i) (new NetworkObjectClass(i))->defer();
    M::Delete_Pending(); M::Delete_Pending();
    assert(destroyed==2050 && M::_ObjectList.empty() && PendingCursor==-1);
}
""")

    def test_tied_scores_have_a_total_order(self):
        compare = method('commando/playermanager.cpp', 'cPlayerManager::Fast_Player_Compare(', 'int ')
        run_cpp(r"""
#include <cassert>
#include <cstdlib>
#define WWASSERT(x) assert(x)
struct cPlayer {int id,key; int Get_Id(){return id;} int Get_Fast_Sort_Key(){return key;}};
struct cPlayerManager {static int Fast_Player_Compare(const void *, const void *);};
""" + compare + r"""
int main(){
    cPlayer players[]={{-2,14},{3,1},{1,14},{7,14}};
    cPlayer *order[]={players,players+1,players+2,players+3};
    auto cmp=cPlayerManager::Fast_Player_Compare;
    assert(cmp(order,order)==0);
    qsort(order,4,sizeof(cPlayer *),cmp);
    assert(order[0]->id==7 && order[1]->id==1 && order[2]->id==-2 && order[3]->id==3);
}
""")

    def test_one_client_result_and_duplicate_receipt(self):
        source = 'commando/winevent.cpp'
        run_cpp(r"""
#include <cassert>
#include <climits>
#include <cstddef>
#define WWASSERT(x) assert(x)
#define RENEGADE_A4_ORIGINAL_FRONTEND 1
#define RENEGADE_VITA_M00_DEMO 0
using ULONG=unsigned;
using DWORD=unsigned;
constexpr int BIT_CREATION=1;
struct BitStreamClass {
    int reads=0,round=5,winner=1;
    bool bad=false;
    template<class T> T Get(T &v) {
        ++reads; v=reads==1 ? winner : (reads==3 ? round : 0);
        return v;
    }
    void Get_Wide_Terminated_String(wchar_t *,int,bool){++reads;}
    bool Has_Read_Error(){return bad;}
};
struct cNetwork {
    static bool I_Am_Server(){return true;}
    static bool I_Am_Only_Client(){return true;}
};
struct WideStringClass {wchar_t *Get_Buffer(int){return nullptr;}};
struct StringClass {StringClass(int,bool){} const char *Peek_Buffer(){return "";}};
struct cGameData {
    struct {bool value=false; bool Is_True(){return value;}} IsIntermission;
    enum WinTypeEnum { Win };
    int hosted=5, winner=-1, starts=0, maps=0;
    int Get_Hosted_Game_Number(){return hosted;}
    void Set_Hosted_Game_Number(int n){hosted=n;}
    void Set_Winner_ID(int n){winner=n;}
    void Set_Win_Type(WinTypeEnum){}
    void Set_Game_Duration_S(DWORD){}
    void Set_Mvp_Name(WideStringClass){}
    void Set_Mvp_Count(int){}
    void Set_Mod_Name(const char *){}
    void Set_Mod_Name(StringClass){}
    void Set_Map_Name(StringClass){++maps;}
    void Begin_Intermission(){++starts; IsIntermission.value=true;}
} game;
cGameData *The_Game(){return &game;}
struct ModPackageMgrClass {
    static bool Get_Mod_Map_Name_From_CRC(ULONG,ULONG,StringClass *,StringClass *){return true;}
};
struct A31ClientConnect {
    inline static int seen=0;
    static bool Observe_Round_Identity(cGameData *,ULONG,ULONG,int,bool,bool,const char *,StringClass &){
        ++seen; return true;
    }
};
struct cNetEvent {void Import_Creation(BitStreamClass &){}};
struct cWinEvent : cNetEvent {
    int Winner=-1,Loser=-1,HostedGameNumber=0;
    int acts=0,deletes=0,client=-1;
    bool IsMapCycleOver=false;
    void Set_Object_Dirty_Bit(int id,int bit,bool on){assert(on && bit==BIT_CREATION);client=id;}
    void Act(){++acts;}
    void Set_Delete_Pending(){++deletes;}
    void Init_For_Client(int,int,bool);
    void Import_Creation(BitStreamClass &);
};
""" + method(source, 'cWinEvent::Init_For_Client(') + method(source, 'cWinEvent::Import_Creation(') + r"""
int main() {
    cWinEvent replay;
    replay.Init_For_Client(4,1,false);
    assert(replay.client==4 && replay.Winner==1 && replay.HostedGameNumber==5 && !replay.acts);
    BitStreamClass packet;
    cWinEvent first;
    first.Import_Creation(packet);
    assert(packet.reads==10 && first.acts==1 && game.hosted==6 && game.winner==1);
    packet={}; packet.winner=0;
    cWinEvent second;
    second.Import_Creation(packet);
    assert(packet.reads==10 && !second.acts && second.deletes==1);
    assert(game.starts==1 && game.maps==1 && A31ClientConnect::seen==1 && game.winner==1);
    packet={}; packet.round=6; packet.bad=true;
    second.Import_Creation(packet);
    assert(second.deletes==2 && game.hosted==6 && game.maps==1 && game.starts==1);
    game.IsIntermission.value=false;
    packet={}; packet.round=6;
    second.Import_Creation(packet);
    assert(game.hosted==7 && game.starts==2 && A31ClientConnect::seen==2);
    packet={}; packet.round=INT_MAX;
    game.hosted=INT_MIN;
    second.Import_Creation(packet);
    assert(second.deletes==3 && game.starts==2);
}
""")

    def test_replicated_health_shields_repairs_and_harvester_loss(self):
        run_cpp(r"""
#include <cassert>
#include <cstddef>
#define RENEGADE_A4_ORIGINAL_FRONTEND 1
#define RENEGADE_VITA_M00_DEMO 0
struct BitStreamClass {
    float hp,shield;
    bool bad=false;
    bool Has_Read_Error(){return bad;}
};
struct Defense {
    float h=100,s=60,limit=100;
    float Get_Health(){return h;}
    float Get_Health_Max(){return limit;}
    float Get_Shield_Strength(){return s;}
    void Import(BitStreamClass &p){if(!p.bad){h=p.hp; s=p.shield;}}
};
struct OffenseObjectClass {};
struct ScriptableGameObj {void Import_Occasional(BitStreamClass &){}};
struct DamageableGameObj;
struct GameObjObserverList {
    int Count() const{return 1;}
    const GameObjObserverList *operator[](int) const{return this;}
    void Damaged(DamageableGameObj *,void *,float) const;
    void Killed(DamageableGameObj *,void *) const{}
};
struct DamageableGameObj : ScriptableGameObj {
    Defense DefenseObject;
    GameObjObserverList observers;
    GameObjObserverList &Get_Observers(){return observers;}
    bool IsDestroyed=false;
    int calls=0;
    void Completely_Damaged(OffenseObjectClass &){IsDestroyed=true;}
    void On_Damaged(){++calls;}
    void Import_Occasional(BitStreamClass &);
};
void GameObjObserverList::Damaged(DamageableGameObj *b,void *,float) const{
    if(b->DefenseObject.h>0)b->On_Damaged();
}
struct VehicleGameObj;
struct RefineryGameObj {
    int attacks=0,losses=0;
    VehicleGameObj *harvester=nullptr;
    int Get_Harvester_Def_ID(){return 8;}
    VehicleGameObj *Get_Harvester_Vehicle(){return harvester;}
    void On_Harvester_Damaged(VehicleGameObj *){++attacks;}
    void On_Harvester_Destroyed(VehicleGameObj *){++losses;}
} refinery;
struct BuildingGameObj : DamageableGameObj {
    float displayed=100;
    void Update_State(){displayed=DefenseObject.h;}
    void Import_Occasional(BitStreamClass &);
    RefineryGameObj *As_RefineryGameObj(){return &refinery;}
} building;
namespace BuildingConstants {constexpr int TYPE_REFINERY=3;}
struct BaseControllerClass {
    static BaseControllerClass *Find_Base(int){static BaseControllerClass base; return &base;}
    BuildingGameObj *Find_Building(int){return &building;}
};
namespace CombatManager {
    bool server=false;
    bool I_Am_Client(){return true;}
    bool I_Am_Server(){return server;}
}
bool Renegade_Client_Uses_TT_Replication(){return false;}
struct SmartGameObj : DamageableGameObj {};
struct VehicleGameObj : SmartGameObj {
    int stamp=0,id=8;
    bool removed=false;
    Defense *Get_Defense_Object(){return &DefenseObject;}
    int Get_Last_Clientside_Update_Time(){return stamp;}
    bool Is_Delete_Pending(){return removed;}
    VehicleGameObj &Get_Definition(){return *this;}
    int Get_ID(){return id;}
    int Get_Player_Type(){return 0;}
    void Import_Occasional(BitStreamClass &);
    struct Selection {
        bool Import_TT_Weapon_Selection(BitStreamClass &){return false;}
        void Update_Muzzle_Flash(bool,bool){}
        void Stop_Firing_Sound(){}
    } *WeaponBag=nullptr;
    Selection *Get_Weapon(){return nullptr;}
    void Init_Muzzle_Bones(){}
};
""" + method('combat/damageablegameobj.cpp', 'DamageableGameObj::Import_Occasional(') +
                method('combat/building.cpp', 'BuildingGameObj::Import_Occasional (') +
                method('combat/vehicle.cpp', 'VehicleGameObj::Import_Occasional(') + r"""
template<class T> void health(T &obj,float h,float s,bool bad=false) {
    BitStreamClass p{h,s,bad}; obj.Import_Occasional(p);
}
int main(){
    auto &b=building;
    health(b,100,50); assert(b.calls==1);
    health(b,60,20); assert(b.calls==2 && b.displayed==60);
    health(b,60,20); health(b,90,60); assert(b.calls==2 && b.displayed==90);
    health(b,2,1,true); assert(b.calls==2 && b.displayed==90);
    health(b,0,0); assert(b.IsDestroyed && b.displayed==0);
    health(b,90,60); assert(b.displayed==0 && b.calls==2);
    VehicleGameObj truck;
    health(truck,90,49); assert(!refinery.attacks);
    truck.stamp=1;
    health(truck,90,48); health(truck,100,60); health(truck,30,10,true);
    assert(refinery.attacks==1 && !refinery.losses);
    CombatManager::server=true; health(truck,99,60); CombatManager::server=false;
    refinery.harvester=&truck; health(truck,98,60); refinery.harvester=nullptr;
    truck.id=12; health(truck,97,60); truck.id=8;
    truck.removed=true; health(truck,70,44);
    assert(refinery.attacks==1 && !refinery.losses);
    health(truck,0,0); health(truck,0,0);
    assert(refinery.losses==1 && refinery.attacks==1);
}
""")

    def test_price_and_sparse_alternates(self):
        page = 'commando/dlgcncpurchasemenu.cpp'
        run_cpp(r"""
#include <cassert>
#include <cstddef>
enum { PURCHASE_ALTERNATES=3 };
struct PurchaseSettingsDefClass {
    enum { TYPE_CLASSES, TYPE_SECRET_CLASSES, TYPE_VEHICLES };
    int Get_Alt_Definition(int,int slot){return slot==1?0:slot+1;}
};
struct BaseControllerClass {
    bool powered=true,soldiers=true;
    static BaseControllerClass *Find_Base_For_Star(){static BaseControllerClass base;return &base;}
    bool Is_Base_Powered(){return powered;}
    bool Can_Generate_Soldiers(){return soldiers;}
};
struct CNCPurchaseMenuClass {
    PurchaseSettingsDefClass data,*Definition=&data;
    float CostScalingFactor=1;
    bool IsProductionDisabled=false;
    int PurchaseType=PurchaseSettingsDefClass::TYPE_CLASSES;
    int Get_Selected_Alt_Index(int,int);
    bool Refresh_Purchase_Terms();
};
""" + method(page, 'CNCPurchaseMenuClass::Get_Selected_Alt_Index (', 'int ') +
                method(page, 'CNCPurchaseMenuClass::Refresh_Purchase_Terms (', 'bool ') + r"""
int main(){
    CNCPurchaseMenuClass page;
    for(int choice=-1;choice<4;++choice)
        assert(page.Get_Selected_Alt_Index(2,choice)==(choice==0?0:choice==1?2:-1));
    auto *base=BaseControllerClass::Find_Base_For_Star();
    assert(!page.Refresh_Purchase_Terms());
    base->powered=false; base->soldiers=false;
    assert(page.Refresh_Purchase_Terms() && page.IsProductionDisabled && page.CostScalingFactor==2);
    assert(!page.Refresh_Purchase_Terms());
    base->powered=true;
    assert(page.Refresh_Purchase_Terms() && page.IsProductionDisabled && page.CostScalingFactor==1);
    page.PurchaseType=PurchaseSettingsDefClass::TYPE_VEHICLES;
    assert(page.Refresh_Purchase_Terms() && !page.IsProductionDisabled);
}
""")

    def test_factory_billing_and_late_handover(self):
        factory = 'combat/vehiclefactorygameobj.cpp'
        run_cpp(r"""
#include <cassert>
#include <cstddef>
#define WWPROFILE(x)
constexpr float UNITIALIZED_TIMER=-1, HELD_DELIVERY_DRIVE_TIME=4;
constexpr int CLASSID_GAME_OBJECT_DEF_VEHICLE=9, TYPE_VEHICLE_FACTORY=1, BIT_RARE=2;
namespace TimeManager { float Get_Frame_Seconds(){return 1;} }
struct PlayerDataClass {
    int money=100;
    int Get_Money(){return money;}
    bool Purchase_Item(int cost){assert(cost>=0 && cost<=money);money-=cost;return true;}
};
struct SoldierGameObj {
    PlayerDataClass wallet;
    PlayerDataClass *Get_Player_Data(){return &wallet;}
};
struct DefinitionClass {
    int Get_Class_ID(){return CLASSID_GAME_OBJECT_DEF_VEHICLE;}
    float Get_Total_Building_Time(){return 2;}
};
struct DefinitionMgrClass {
    static DefinitionClass *Find_Definition(int id){static DefinitionClass d;return (id==0||id==9)?&d:nullptr;}
};
struct VehicleFactoryGameObj;
struct BuildingGameObj {
    VehicleFactoryGameObj *As_VehicleFactoryGameObj();
    void Think(){}
};
struct VehicleFactoryGameObj : BuildingGameObj {
    bool full=false,IsBusy=false,destroyed=false,DeliveryHeld=false,arriving=true;
    float GenerationTime=0,EndTimer=-1;
    int GeneratingVehicleID=0,completions=0;
    SoldierGameObj *Purchaser=nullptr;
    bool Is_Available(){return !IsBusy && !destroyed;}
    bool Is_Available_For_Purchase(){return Is_Available() && !full;}
    DefinitionClass Get_Definition(){return {};}
    bool Request_Vehicle(int,float,SoldierGameObj *);
    bool Is_Delivery_Pending(){return arriving;}
    void On_Generation_Complete(){++completions; IsBusy=false;}
    void Set_Object_Dirty_Bit(int,bool){}
    void Begin_Generation(){}
    void Think();
};
VehicleFactoryGameObj *BuildingGameObj::As_VehicleFactoryGameObj(){
    return static_cast<VehicleFactoryGameObj *>(this);
}
struct BaseControllerClass {
    VehicleFactoryGameObj factory;
    BuildingGameObj *Find_Building(int){return &factory;}
    float Get_Operation_Time_Factor(){return 1;}
};
struct VendorClass {
    enum PURCHASE_ERROR {PERR_NOT_IN_STOCK, PERR_NO_FUNDS, PERR_NO_FACTORY, PERR_SUCCESS};
    static PURCHASE_ERROR Purchase_Vehicle(BaseControllerClass *,SoldierGameObj *,int,int);
};
""" + method(factory, 'VehicleFactoryGameObj::Request_Vehicle (', 'bool ') +
                method(factory, 'VehicleFactoryGameObj::Think (') +
                method('commando/vendor.cpp', 'VendorClass::Purchase_Vehicle\n', 'VendorClass::PURCHASE_ERROR ') + r"""
int main(){
    SoldierGameObj actor;
    BaseControllerClass base;
    auto &f=base.factory;
    auto buy=[&](int id,int cost=50){return VendorClass::Purchase_Vehicle(&base,&actor,cost,id);};
    assert(buy(9,101)==VendorClass::PERR_NO_FUNDS);
    f.full=true; assert(buy(9)==VendorClass::PERR_NO_FACTORY);
    f.full=false; assert(buy(0)==VendorClass::PERR_NO_FACTORY);
    assert(!f.IsBusy && actor.wallet.money==100);
    assert(buy(9)==VendorClass::PERR_SUCCESS && f.Purchaser==&actor && f.IsBusy);
    for(int i=0;i<6;++i) f.Think();
    assert(f.DeliveryHeld && f.IsBusy && !f.completions);
    assert(buy(9)==VendorClass::PERR_NO_FACTORY && actor.wallet.money==50);
    f.arriving=false; f.Think();
    assert(!f.DeliveryHeld && f.EndTimer==4);
    for(int i=0;i<4;++i) f.Think();
    assert(!f.completions);
    f.Think(); f.Think();
    assert(f.completions==1 && !f.IsBusy);
    assert(buy(9)==VendorClass::PERR_SUCCESS && !actor.wallet.money);
}
""")
