"""Exercise post-load settings without spawning gameplay objects."""
from pathlib import Path
import re
import unittest

from tools.test_campaign_and_round_binding import run_cpp, script

SCRIPTS = Path(__file__).resolve().parents[1] / 'staging/scripts'


class CampaignResume(unittest.TestCase):
    def test_parameter_defaults_before_saved_state(self):
        methods = []
        for file in ('Mission06.cpp', 'Mission07.cpp', 'mission08.cpp', 'Mission09.cpp'):
            source = (SCRIPTS / file).read_text('latin1')
            methods.extend(re.findall(r'// Save loads restore[^\n]*\n\s*(void Load\(ScriptLoader &loader\) override\s*\{[^}]*\})', source))
        self.assertEqual(len(methods), 26)
        code = r"""
#include <cassert>
#include <string>
using Vector3 = int;
struct ScriptLoader {};
struct ScriptImpClass {
    int calls=0, soldier_id=0, waypath_id=0, waypath_loc=0, flyover_id=0,
        apc_id=0, unit_id=0, point1_id=0, target=0;
    bool stationary=false;
    float alarm_enemy_seen=0, alarm_damaged=0;
    int Get_Int_Parameter(std::string key) {
        if(key=="Soldier_ID") return 11;
        if(key=="Waypath_ID") return 12;
        if(key=="Flyover_ID") return 13;
        if(key=="APC_ID") return 14;
        if(key=="Unit_ID") return 15;
        if(key=="Point1_ID") return 16;
        if(key=="Target_num") return 17;
        assert(key=="Stationary_at_End"); return 1;
    }
    Vector3 Get_Vector3_Parameter(std::string key) {assert(key=="Waypath_Loc"); return 18;}
    float Get_Float_Parameter(std::string key) {
        if(key=="Alarm_Enemy_Seen") return 0.25f;
        assert(key=="Alarm_Damaged"); return 0.125f;
    }
    int Get_Difficulty_Level(){return 2;}
    ScriptImpClass *Commands=this;
    virtual void Load(ScriptLoader &) {
        ++calls;
        if(alarm_enemy_seen || alarm_damaged) {
            assert(alarm_enemy_seen==0.75f && alarm_damaged==0.375f);
        }
        alarm_enemy_seen=2;
        alarm_damaged=3;
    }
};
int main(){
    ScriptLoader loader;
"""
        checks = dict(soldier_id=11, waypath_id=12, flyover_id=13, apc_id=14,
                      unit_id=15, point1_id=16, target=17, stationary=1, waypath_loc=18)
        for method in methods:
            code += '{ struct Script : ScriptImpClass {' + method + '} s; s.Load(loader);\n'
            code += 'assert(s.calls==1 && s.alarm_enemy_seen==2 && s.alarm_damaged==3);\n'
            for field, value in checks.items():
                if re.search(r'\b' + field + r'\s*=', method):
                    code += f'assert(s.{field}=={value});\n'
            code += '}\n'
        run_cpp(code + '}')

    def test_alarm_nearest_respects_destroyed_and_colocated_switches(self):
        alarm = script('Mission06.cpp', 'M06_Alarm_Behavior')
        method = alarm[alarm.index('int Nearest'):alarm.index('void Action_Complete')]
        run_cpp(r"""
#include <cassert>
#include <cmath>
using GameObject=int;
using Vector3=int;
namespace WWMath { float Min(float a,float b){return a<b?a:b;} }
struct World {
    int positions[3]={0,0,8};
    bool alive[3]={false,true,true};
    GameObject *Find_Object(int id){assert(id==1||id==2);return alive[id]?&positions[id]:nullptr;}
    int Get_Position(GameObject *obj){assert(obj);return *obj;}
    float Get_Distance(int a,int b){return std::abs(a-b);}
} world, *Commands=&world;
struct Alarm {
    int closest_id=999, alarm_switch_amnt=8, alarm_switch_id[8]={1,2};
""" + method + r"""
};
int main(){
    Alarm a;
    int soldier=0;
    assert(a.Nearest(&soldier)==1);
    world.alive[1]=false;
    assert(a.Nearest(&soldier)==2);
    a.alarm_switch_id[1]=0;
    assert(a.Nearest(&soldier)==0);
    world.alive[1]=true;
    assert(a.Nearest(&soldier)==1);
}
""")
