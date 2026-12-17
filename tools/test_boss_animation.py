"""Compile staged boss callbacks with deterministic engine inputs."""
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def method(src, signature):
    start = src.index(signature)
    end = src.index('\n}', start)
    return src[src.index('{', start):end+2]


def extract(staging):
    m, r, a = [(staging / path).read_text(encoding='latin1') for path in (
        'combat/mendozabossgameobj.cpp', 'combat/raveshawbossgameobj.cpp', 'ww3d2/animobj.cpp')]
    return '\n'.join([
        'void Boss::punch()', method(m, 'MendozaBossGameObjClass::On_ATTACK_STATE_MELEE_PUNCH_Think (void)'),
        'void Boss::grab()', method(r, 'RaveshawBossGameObjClass::STATE_IMPL_THINK(RAVESHAW_STATE_GRAB_STAR) (void)'),
        'void Boss::slam()', method(r, 'RaveshawBossGameObjClass::STATE_IMPL_THINK(RAVESHAW_STATE_BODYSLAM) (void)'),
        'bool Boss::Apply_Bone_Collision_Damage(const char *bone_name)',
        method(m, 'MendozaBossGameObjClass::Apply_Bone_Collision_Damage (const char *bone_name)'),
        'bool Boss::Apply_Bone_Collision_Damage(float damage_scale, const char *bone_name)',
        method(r, 'RaveshawBossGameObjClass::Apply_Bone_Collision_Damage (float damage_scale, const char *bone_name)'),
        'const Matrix3D &Animatable3DObjClass::Get_Bone_Transform(int boneindex)',
        method(a, 'Animatable3DObjClass::Get_Bone_Transform(int boneindex)'),
        'bool Animatable3DObjClass::Simple_Evaluate_Bone(int boneindex, Matrix3D *tm) const',
        method(a, 'Animatable3DObjClass::Simple_Evaluate_Bone(int boneindex, Matrix3D *tm) const'),
        'bool Animatable3DObjClass::Simple_Evaluate_Bone(int boneindex, float frame, Matrix3D *tm) const',
        method(a, 'Animatable3DObjClass::Simple_Evaluate_Bone(int boneindex, float frame, Matrix3D *tm) const')])


class BossAnimationTests(unittest.TestCase):
    def test_boss_callbacks(self):
        with tempfile.TemporaryDirectory() as temp:
            folder = Path(temp)
            (folder/'callbacks.inc').write_text(extract(ROOT/'staging'))
            exe = folder/'boss'
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', '-fno-omit-frame-pointer',
                            '-I'+temp, ROOT/'tools/boss_animation_test.cpp', '-o', exe], check=True)
            for name in ('punch', 'grab', 'slam', 'collision', 'hierarchy'):
                with self.subTest(name=name):
                    subprocess.run([exe, name], check=True, timeout=10)


if __name__ == '__main__':
    unittest.main()
