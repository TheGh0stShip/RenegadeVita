"""Run staged TT rare seat handling and delayed creation against an isolated object list."""
from pathlib import Path
import unittest

from tools.test_campaign_and_round_binding import run_cpp

ROOT = Path(__file__).resolve().parents[1]


class TTSeats(unittest.TestCase):
    def test_delayed_creation_and_superseding_claims(self):
        source = (ROOT / 'staging/combat/vehicle.cpp').read_text('latin1')
        methods = source[source.index('void VehicleGameObj::Clear_TT_Seats'):source.index('VehicleGameObj::~')]
        begin = source.index('std::vector<SoldierGameObj *> occupants')
        snapshot = source[begin:source.index('bool was_delivered', begin)]
        run_cpp(r"""
#include <cassert>
#include <cstddef>
#include <vector>
static unsigned pending_tt_vehicles = 0;
struct VehicleGameObj;
struct SoldierGameObj;
struct SmartGameObj {
    virtual VehicleGameObj *As_VehicleGameObj(){return nullptr;}
    virtual SoldierGameObj *As_SoldierGameObj(){return nullptr;}
    bool deleted=false;
    bool Is_Delete_Pending(){return deleted;}
};
struct SoldierGameObj : SmartGameObj {
    int id;
    VehicleGameObj *vehicle=nullptr;
    SoldierGameObj(int i):id(i){}
    int Get_ID(){return id;}
    VehicleGameObj *Get_Vehicle(){return vehicle;}
    SoldierGameObj *As_SoldierGameObj() override {return this;}
};
template<class T> struct SLNode {
    T *data;
    SLNode *next;
    SLNode *Head(){return this;}
    T *Data(){return data;}
    SLNode *Next(){return next;}
};
struct GameObjManager {
    static SLNode<SmartGameObj> *list;
    static SLNode<SmartGameObj> *Get_Smart_Game_Obj_List(){return list;}
    static SmartGameObj *Find_SmartGameObj(int id) {
        for(auto n=list;n;n=n->next){
            auto s=n->data->As_SoldierGameObj();
            if(s && s->id==id)return s;
        }
        return nullptr;
    }
};
SLNode<SmartGameObj> *GameObjManager::list=nullptr;
struct Packet {bool error=false; void Mark_Read_Error(){error=true;}} packet;
struct VehicleGameObj : SmartGameObj {
    VehicleGameObj *As_VehicleGameObj() override {return this;}
    bool ReceivedTTFrequent=false, DriverIsGunner=false, engine=false;
    bool Is_Engine_Enabled(){return engine;}
    void Enable_Engine(bool e){engine=e;}
    struct Seats {
        SoldierGameObj *data[2]={};
        SoldierGameObj *&operator[](int i){assert(i>=0 && i<2);return data[i];}
        int Length(){return 2;}
    } SeatOccupants;
    std::vector<int> PendingTTSeats;
    void Clear_TT_Seats();
    ~VehicleGameObj(){Clear_TT_Seats();}
    static void Resolve_TT_Seat(int,SoldierGameObj *);
    void Add_Occupant(SoldierGameObj *s,int i){
        assert(!s->vehicle && !SeatOccupants[i]);
        s->vehicle=this; SeatOccupants[i]=s;
        if(i==0)DriverIsGunner=false;
        engine=true;
    }
    void Remove_Occupant(SoldierGameObj *s){
        assert(s && s->vehicle==this);
        for(auto &seat:SeatOccupants.data)if(seat==s)seat=nullptr;
        s->vehicle=nullptr;
    }
    void snapshot(int a,int b){
        struct {std::vector<int> Occupants;} next{{a,b}};
""" + snapshot + r"""
    }
};
""" + methods + r"""
int main(){
    VehicleGameObj a,b;
    SoldierGameObj first(101), second(102);
    SLNode<SmartGameObj> nb{&b,nullptr}, na{&a,&nb}, ns{&first,nullptr};
    GameObjManager::list=&na;
    a.snapshot(101,102);
    assert(pending_tt_vehicles==1);
    a.snapshot(101,101);
    assert(packet.error && pending_tt_vehicles==1);
    a.ReceivedTTFrequent=true; a.DriverIsGunner=true;
    a.Resolve_TT_Seat(101,&first);
    assert(a.SeatOccupants[0]==&first && a.DriverIsGunner && !a.engine);
    assert(pending_tt_vehicles==1);
    a.Resolve_TT_Seat(101,&first);
    b.snapshot(-1,102);
    assert(pending_tt_vehicles==1 && a.PendingTTSeats.empty());
    b.Resolve_TT_Seat(102,&second);
    assert(second.vehicle==&b && b.SeatOccupants[1]==&second);
    assert(pending_tt_vehicles==0);
    a.snapshot(-1,-1); b.snapshot(-1,-1);
    a.snapshot(101,-1); a.snapshot(-1,-1);
    a.Resolve_TT_Seat(101,&first);
    assert(!first.vehicle && !pending_tt_vehicles);
    a.snapshot(-1,101);
    a.Resolve_TT_Seat(101,nullptr);
    a.Resolve_TT_Seat(101,&first);
    assert(!first.vehicle && !pending_tt_vehicles);
    b.snapshot(101,-1); b.deleted=true;
    b.Resolve_TT_Seat(101,&first);
    assert(!first.vehicle && !pending_tt_vehicles);
    b.deleted=false;
    b.snapshot(101,-1); a.Add_Occupant(&first,1);
    b.Resolve_TT_Seat(101,&first);
    assert(first.vehicle==&a && !pending_tt_vehicles);
    nb.next=&ns;
    b.snapshot(101,-1);
    assert(first.vehicle==&b && !a.SeatOccupants[1]);
    b.snapshot(-1,-1);
    {
        VehicleGameObj temp;
        temp.snapshot(102,-1);
        assert(pending_tt_vehicles==1);
    }
    assert(!pending_tt_vehicles);
}
""")
