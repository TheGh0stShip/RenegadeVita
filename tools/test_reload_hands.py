"""The hands only play a reload that takes time; the repair gun's does not."""
import re
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

CASE = r'''
#include <cstdio>
#include <cstddef>
enum WeaponStateType { STATE_IDLE, STATE_READY, STATE_CHARGE, STATE_FIRE_PRIMARY, STATE_FIRE_SECONDARY,
	STATE_RELOAD, STATE_START_SWITCH, STATE_END_SWITCH };
struct Ammo { float RateOfFire = 1, ChargeTime = 0; };
struct Definition_ { float ReloadTime; int ReloadSoundDefID; };
struct Matrix3D {};
struct Soldier {} player, other;
struct AudibleSoundClass {
	void Set_Transform(const Matrix3D &) {} void Attach_To_Object(void *) {}
	void Add_To_Scene(bool) {} void Release_Ref() {}
};
struct RefCountedGameObjReference { void Set_Ptr(Soldier *) {} };
struct WWAudioClass {
	static WWAudioClass *Get_Instance() { static WWAudioClass one; return &one; }
	AudibleSoundClass *Create_Sound(int, RefCountedGameObjReference *) { return NULL; }
};
#define REF_PTR_RELEASE(p) { delete p; p = NULL; }
#define COMBAT_STAR (&player)
struct WeaponClass {
	WeaponStateType State = STATE_IDLE; float StateTimer = 0;
	Definition_ *Definition; Soldier *Owner; void *Model = NULL;
	Ammo ammo, *PrimaryAmmoDefinition = &ammo, *SecondaryAmmoDefinition = &ammo;
	Soldier *Get_Owner() { return Owner; }
	Matrix3D Get_Muzzle() { return Matrix3D(); }
	bool Is_Reload_OK() { return true; }
	void Set_State(WeaponStateType); void Force_Reload();
};
int told = 0;
struct WeaponViewClass { static void Notify_Reload_Started(const WeaponClass *) { ++told; } };
%s
int main()
{
	const struct { float time; Soldier *owner; } cases[] = {{0, &player}, {1.86f, &player}, {1.86f, &other}};
	for (const auto &one : cases) {
		Definition_ definition = {one.time, 0};
		WeaponClass weapon; weapon.Definition = &definition; weapon.Owner = one.owner;
		told = 0;
		weapon.Force_Reload();
		printf("%%d%%d ", weapon.State == STATE_RELOAD, told);
	}
}
'''


def function(source, name):
    start = re.search(r'^void\s+WeaponClass::' + name + r'\(', source, re.M).start()
    return source[start:source.index('\n}', start) + 2]


class ReloadHands(unittest.TestCase):
    def test_only_a_reload_that_takes_time_is_shown(self):
        source = (ROOT / 'staging/combat/weapons.cpp').read_text(errors='replace')
        code = CASE % '\n'.join(function(source, name) for name in ('Set_State', 'Force_Reload'))
        with tempfile.TemporaryDirectory() as folder:
            path = Path(folder)
            (path / 'case.cpp').write_text(code)
            subprocess.run(['g++', '-std=c++17', '-w', path / 'case.cpp', '-o', path / 'case'], check=True)
            shown = subprocess.run([path / 'case'], capture_output=True, text=True, check=True).stdout.split()
        # Each reload is accepted; the hands hear of the player's second one alone.
        self.assertEqual(shown, ['10', '11', '10'])


if __name__ == '__main__':
    unittest.main()
