#pragma once
#include "basecontroller.h"
#include "bitpackids.h"
#include "cncmodesettings.h"
#include "doors.h"
#include "messagewindow.h"
#include "refinerygameobj.h"
#include "staticnetworkobject.h"
#include "translatedb.h"
#include "translateobj.h"

// Only run inside the two-process loopback fixture. The server exercises
// the original door controller. The client can only observe imported state.
class LanSceneProbe {
    DoorPhysClass *door = nullptr;
    unsigned ticks = 0;
    bool advanced = false, opened = false, returned = false;
    bool building_hit = false, shield_hit = false, right_timing = true;
    int heard_factory = 0, heard_unit = 0;
    static int Messages(int id) {
        auto *msg = CombatManager::Get_Message_Window();
        auto *line = id > 0 ? TranslateDBClass::Find_Object(id) : nullptr;
        int count = 0;
        for (int i = 0; msg && line && i < msg->Get_Log_Count(); ++i) {
            // Some localized strings carry trailing whitespace. Match
            // exactly what Play_Announcement adds to the message log.
            if (line->Get_String() == msg->Get_Log_Entry(i)) ++count;
        }
        return count;
    }

    static VehicleGameObj *Find_Unit(BaseControllerClass &base) {
        auto *building = base.Find_Building(BuildingConstants::TYPE_REFINERY);
        auto *refinery = building ? building->As_RefineryGameObj() : nullptr;
        if (!refinery) return nullptr;
        for (auto *item = GameObjManager::Get_Smart_Game_Obj_List()->Head(); item; item = item->Next()) {
            auto *unit = item->Data()->As_VehicleGameObj();
            if (unit && int(unit->Get_Definition().Get_ID()) == refinery->Get_Harvester_Def_ID())
                return unit;
        }
        return nullptr;
    }

    void Bind(SmartGameObj *player) {
        Vector3 spawn;
        player->Get_Position(&spawn);
        RefPhysListIterator it = COMBAT_SCENE->Get_Static_Anim_Object_Iterator();
        for (it.First(); !it.Is_Done(); it.Next()) {
            auto *phys = static_cast<StaticAnimPhysClass *>(it.Peek_Obj());
            auto *candidate = phys->As_DoorPhysClass();
            if (!candidate || !candidate->Get_Animation_Manager().Peek_Animation()) continue;
            Vector3 pos;
            candidate->Get_Position(&pos);
            // The spawn on Walls can keep an adjacent door open by design.
            // Exercise an idle pedestrian door outside the spawn area.
            if (candidate->Get_DoorPhysDef()->Is_Vehicle_Door() ||
                (pos - spawn).Length2() < 20.0f * 20.0f) continue;
            if (!door || candidate->Get_ID() < door->Get_ID()) door = candidate;
        }
        auto *settings = CNCModeSettingsDef::Get_Instance();
        printf("scene.door=%d interval=%d\n", door ? int(door->Get_ID()) : -1,
            settings ? settings->Get_Announcement_Interval() : -1);
        for (int team : {PLAYERTYPE_NOD, PLAYERTYPE_GDI}) {
            auto *base = BaseControllerClass::Find_Base(team);
            auto *factory = base ? base->Find_Building(BuildingConstants::TYPE_VEHICLE_FACTORY) : nullptr;
            auto *building = base ? base->Find_Building(BuildingConstants::TYPE_REFINERY) : nullptr;
            auto *refinery = building ? building->As_RefineryGameObj() : nullptr;
            const auto *preset = refinery ? DefinitionMgrClass::Find_Definition(refinery->Get_Harvester_Def_ID()) : nullptr;
            const auto *def = preset && preset->Get_Class_ID() == CLASSID_GAME_OBJECT_DEF_VEHICLE ?
                static_cast<const VehicleGameObjDef *>(preset) : nullptr;
            const int a = factory ? factory->Get_Definition().Get_Damage_Report(team) : -1;
            const int b = def ? def->Get_Damage_Report(team) : -1;
            auto *line = a > 0 ? TranslateDBClass::Find_Object(a) : nullptr;
            auto *unit = b > 0 ? TranslateDBClass::Find_Object(b) : nullptr;
            printf("scene.team=%d factory=%d sound=%d harvester=%d sound=%d\n", team, a,
                line ? int(line->Get_Sound_ID()) : -1, b, unit ? int(unit->Get_Sound_ID()) : -1);
        }
        fflush(stdout);
    }

public:
    void Tick(bool server, SmartGameObj *player) {
        if (!player) return;
        if (++ticks == 1) Bind(player);
        if (door && ticks >= 30) {
            if (server && ticks == 30) door->Lock_Door_Open(true);
            auto &anim = door->Get_Animation_Manager();
            if (anim.Get_Current_Frame() > 0.0f) advanced = true;
            if (!opened && door->Is_Door_Open()) {
                opened = true;
                if (server) door->Lock_Door_Open(false);
                printf("scene.opened=%u\n", ticks);
            }
            if (opened && anim.Get_Current_Frame() == 0.0f && !door->Is_Door_Open())
                returned = true;
        }
        const int team = player->Get_Player_Type();
        auto *base = BaseControllerClass::Find_Base(team);
        auto *factory = base ? base->Find_Building(BuildingConstants::TYPE_VEHICLE_FACTORY) : nullptr;
        if (!factory) return;
        const int report = factory->Get_Definition().Get_Damage_Report(team);
        if (server && (ticks == 360 || ticks == 390)) {
            auto *defense = factory->Get_Defense_Object();
            defense->Set_Health(defense->Get_Health() * 0.9f);
            factory->Set_Object_Dirty_Bit(NetworkObjectClass::BIT_OCCASIONAL, true);
            building_hit = true;
        }
        auto *unit = Find_Unit(*base);
        auto *armor = unit ? unit->Get_Defense_Object() : nullptr;
        if (server && unit && (ticks == 960 || ticks == 1050)) {
            if (ticks == 960 && armor->Get_Shield_Strength() > 0.0f) {
                armor->Set_Shield_Strength(armor->Get_Shield_Strength() * 0.9f);
                shield_hit = true;
            } else armor->Set_Health(armor->Get_Health() * 0.9f);
            unit->Set_Object_Dirty_Bit(NetworkObjectClass::BIT_OCCASIONAL, true);
        }
        if (!server) {
            const int buildings = Messages(report);
            const int vehicles = unit ? Messages(unit->Get_Definition().Get_Damage_Report(team)) : 0;
            if (buildings > heard_factory) heard_factory = buildings;
            if (vehicles > heard_unit) heard_unit = vehicles;
            if (ticks == 120 && (heard_factory || heard_unit)) right_timing = false;
            if (ticks == 600 && (heard_factory != 1 || heard_unit)) right_timing = false;
            if (ticks == 1010 && heard_unit != 1) right_timing = false;
        }
        if (ticks == 600 || ticks == 1010 || ticks == 1260) {
            printf("scene.t=%u team=%d seconds=%.1f factory=%.1f report=%d announcement=%d/%d AI=%d unit=%d hp=%.1f shield=%.1f\n",
                ticks, team, TimeManager::Get_Total_Seconds(), factory->Get_Defense_Object()->Get_Health(),
                report, heard_factory, heard_unit, int(base->Get_Harvester_Vehicle() != nullptr),
                unit ? unit->Get_Player_Type() : -1, armor ? armor->Get_Health() : -1.0f,
                armor ? armor->Get_Shield_Strength() : -1.0f);
            fflush(stdout);
        }
    }

    bool Passed(bool server) const {
        const bool alerts = server ? building_hit && shield_hit :
            right_timing && heard_factory == 1 && heard_unit == 1;
        printf("scene.door_moved=%d opened=%d closed=%d announcements=%d/%d alerts=%d\n",
            int(advanced), int(opened), int(returned), heard_factory, heard_unit, int(alerts));
        return advanced && opened && returned && alerts;
    }
};
