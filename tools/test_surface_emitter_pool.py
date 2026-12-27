"""Idle surface effect emitters must not carry their textures into a new level.

Compiles the staged bodies of the level release and of both effect pools
against a small scene and asset manager, and plays several levels in a row.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
CALL = 'SurfaceEffectsManager::Release_Idle_Emitters();'


def body(relative, signature):
    text = (ROOT / 'staging' / relative).read_text(encoding='latin1')
    start = text.index(signature)
    depth, end = 0, text.index('{', start)
    while True:
        depth += {'{': 1, '}': -1}.get(text[end], 0)
        end += 1
        if depth == 0:
            return text[start:end]


PRELUDE = r'''
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
#include <vector>
#define WWASSERT(x) assert(x)
#define WWPROFILE(x)
#define RECYCLE_EMITTERS 1

static int textures_alive = 0;
struct RefCount {
	int refs = 1;
	virtual ~RefCount() {}
	void Add_Ref() { ++refs; }
	void Release_Ref() { assert(refs > 0); if (--refs == 0) delete this; }
};
struct Texture : RefCount {
	Texture() { ++textures_alive; }
	~Texture() { --textures_alive; }
};
struct RenderObjClass : RefCount {
	Texture *texture;
	RenderObjClass(Texture *t) : texture(t) { t->Add_Ref(); }
	~RenderObjClass() { texture->Release_Ref(); }
};
// Same ownership as the engine list: the list holds one reference.
template <class T> struct RefList {
	std::vector<T *> items;
	void Add(T *o) { o->Add_Ref(); items.push_back(o); }
	bool Is_Empty() { return items.empty(); }
	T *Remove_Head() { T *o = items.front(); items.erase(items.begin()); return o; }
	void Reset_List() { while (!items.empty()) Remove_Head()->Release_Ref(); }
};
struct TimedDecorationPhysClass;
struct PhysClass : RefCount {
	virtual TimedDecorationPhysClass *As_TimedDecorationPhysClass() { return NULL; }
	virtual RenderObjClass *Peek_Model() { return NULL; }
};
struct TimedDecorationPhysClass : PhysClass {
	RenderObjClass *model = NULL;
	~TimedDecorationPhysClass() { Set_Model(NULL); }
	TimedDecorationPhysClass *As_TimedDecorationPhysClass() { return this; }
	RenderObjClass *Peek_Model() { return model; }
	void Set_Model(RenderObjClass *m) {
		if (m) m->Add_Ref();
		if (model) model->Release_Ref();
		model = m;
	}
};
struct RenderObjectRecyclerClass {
	RefList<RenderObjClass> InactiveModels;
	void Reset(void);
	void Return_Render_Object(RenderObjClass *);
	void Insert_Inactive_Model(RenderObjClass *);
};
struct EffectRecyclerClass {
	RenderObjectRecyclerClass ModelRecycler;
	RefList<TimedDecorationPhysClass> InactiveTDecos;
	void Reset(void);
	void Object_Removed_From_Scene(PhysClass *);
};
static EffectRecyclerClass _EmitterRecycler;
struct SurfaceEffectsManager { static void Release_Idle_Emitters(void); };

struct AssetManager {
	std::map<std::string, Texture *> by_name;
	static AssetManager *Get_Instance() { static AssetManager one; return &one; }
	Texture *Get(const char *name) {
		Texture *&t = by_name[name];
		if (!t) t = new Texture;
		return t;
	}
	void Free_Assets() {
		for (auto &p : by_name) p.second->Release_Ref();
		by_name.clear();
	}
};
#define WW3DAssetManager AssetManager
struct Scene {
	std::vector<PhysClass *> objects;
	void Remove(PhysClass *o) {
		objects.erase(std::find(objects.begin(), objects.end(), o));
		_EmitterRecycler.Object_Removed_From_Scene(o);
		o->Release_Ref();
	}
	void Remove_All() { while (!objects.empty()) Remove(objects.back()); }
};
static Scene scene;
#define COMBAT_SCENE (&scene)
struct SaveGameManager { static void Set_Map_Filename(const char *) {} };
struct ConversationMgrClass { static void Reset_Active_Conversations() {} };
struct SoundSceneClass { void Flush_Scene() {} };
struct WWAudioClass {
	static WWAudioClass *Get_Instance() { static WWAudioClass one; return &one; }
	SoundSceneClass *Get_Sound_Scene() { return NULL; }
	void Flush_Playlist() {}
};
struct GameObjManager { static void Destroy_All() {} };
struct TransitionManager { static void Reset() {} };
struct LevelManager { static void Release_Level(void); };
'''

MAIN = r'''
static void Spawn()
{
	RenderObjClass *model = new RenderObjClass(AssetManager::Get_Instance()->Get("e_master01.tga"));
	TimedDecorationPhysClass *deco = new TimedDecorationPhysClass;
	deco->Set_Model(model);
	model->Release_Ref();
	scene.objects.push_back(deco);
}
int main()
{
	for (int level = 0; level < 4; ++level) {
		for (int i = 0; i < 5; ++i) Spawn();
		// Two effects end in play and wait in the pool, three still run.
		scene.Remove(scene.objects[0]);
		scene.Remove(scene.objects[0]);
		LevelManager::Release_Level();
		printf("%d ", textures_alive);
	}
}
'''


def run(release):
    source = '\n'.join((
        PRELUDE,
        body('ww3d2/renderobjectrecycler.cpp', 'void RenderObjectRecyclerClass::Reset(void)'),
        body('ww3d2/renderobjectrecycler.cpp', 'void RenderObjectRecyclerClass::Return_Render_Object('),
        body('ww3d2/renderobjectrecycler.cpp', 'void RenderObjectRecyclerClass::Insert_Inactive_Model('),
        body('combat/effectrecycler.cpp', 'void EffectRecyclerClass::Reset(void)'),
        body('combat/effectrecycler.cpp', 'void EffectRecyclerClass::Object_Removed_From_Scene('),
        body('combat/surfaceeffects.cpp', 'void\tSurfaceEffectsManager::Release_Idle_Emitters('),
        release, MAIN))
    with tempfile.TemporaryDirectory() as folder:
        path = Path(folder, 'pool.cpp')
        path.write_text(source, encoding='latin1')
        subprocess.run(['g++', '-std=c++17', '-fsanitize=address,undefined', str(path),
                        '-o', str(path.with_suffix(''))], check=True)
        return subprocess.run([str(path.with_suffix(''))], check=True, capture_output=True,
                              text=True, env={'ASAN_OPTIONS': 'detect_leaks=0'}).stdout.split()


class SurfaceEmitterPoolTests(unittest.TestCase):
    def test_no_texture_of_an_old_level_stays(self):
        release = body('commando/level.cpp', 'void\t\tLevelManager::Release_Level( void )')
        self.assertEqual(release.count(CALL), 1)
        self.assertEqual(run(release), ['0', '0', '0', '0'])
        # Without the call every level leaves one more copy behind.
        self.assertEqual(run(release.replace(CALL, '')), ['1', '2', '3', '4'])
        # Before the scene is empty it would miss the emitters still running.
        early = release.replace(CALL, '').replace(
            'COMBAT_SCENE->Remove_All();', CALL + ' COMBAT_SCENE->Remove_All();')
        self.assertEqual(run(early), ['1', '1', '1', '1'])


if __name__ == '__main__':
    unittest.main()
