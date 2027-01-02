"""The radar rings and blips stay on the HUD frame after a mission restart.

A restart loads the level inside the loading screen's 640x480 resolution, so
RadarManager::Init sees another 2D resolution than HUDClass::Init and
HUDClass::Think, which always use the 960x544 HUD resolution. The staged
RadarManager::Init and Update, the Render2DClass coordinate conversion and the
HUD frame placement are compiled here and run in the order of a first load and
of a restart. The frame, the rings and a blip on the player must land on the
same screen pixels both times.
"""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RADAR = ROOT / 'staging/combat/radar.cpp'
HUD = ROOT / 'staging/combat/hud.cpp'
RENDER2D = ROOT / 'staging/ww3d2/render2d.cpp'
RUNTIME = ROOT / 'port/platform/vita/a31_vita_runtime.cpp'
PATCH = 'combat-a37-radar-hud-coordinate-range.patch'
RANGE = '	Renderer->Set_Coordinate_Range( Render2DClass::Get_Screen_Resolution() );'


def section(source, start, end):
    first = source.index(start)
    return source[first:source.index(end, first)]


def text(path):
    return path.read_text(errors='replace').replace('\r\n', '\n')


MOCK = r'''
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>
typedef wchar_t WCHAR;
typedef unsigned int uint32;
#define WWPROFILE(x)
#define WWASSERT(x) assert(x)
#define DEG_TO_RAD(x) ((x) * 3.14159265358979323846 / 180.0)
#define DEG_TO_RADF(x) ((x) * 3.14159265358979323846f / 180.0f)

struct Vector2 {
	union { float X; float U; };
	union { float Y; float V; };
	Vector2(float x = 0, float y = 0) : X(x), Y(y) {}
	Vector2 &operator+=(const Vector2 &o) { X += o.X; Y += o.Y; return *this; }
	bool operator!=(const Vector2 &o) const { return X != o.X || Y != o.Y; }
};
inline Vector2 operator+(Vector2 a, const Vector2 &b) { return a += b; }
inline Vector2 operator-(const Vector2 &a, const Vector2 &b) { return Vector2(a.X - b.X, a.Y - b.Y); }
inline Vector2 operator*(const Vector2 &a, float s) { return Vector2(a.X * s, a.Y * s); }

struct Vector3 {
	float X, Y, Z;
	Vector3(float x = 0, float y = 0, float z = 0) : X(x), Y(y), Z(z) {}
	Vector3 &operator*=(float s) { X *= s; Y *= s; Z *= s; return *this; }
	float Length() const { return std::sqrt(X*X + Y*Y + Z*Z); }
	void Normalize() { const float l = Length(); if (l > 0) *this *= 1 / l; }
	unsigned Convert_To_ARGB() const { return 0xFFFFFFFFu; }
};

struct RectClass {
	float Left, Top, Right, Bottom;
	RectClass(float l = 0, float t = 0, float r = 0, float b = 0) : Left(l), Top(t), Right(r), Bottom(b) {}
	RectClass(const Vector2 &a, const Vector2 &b) : Left(a.X), Top(a.Y), Right(b.X), Bottom(b.Y) {}
	void Set(const Vector2 &a, const Vector2 &b) { *this = RectClass(a, b); }
	float Width() const { return Right - Left; }
	float Height() const { return Bottom - Top; }
	Vector2 Center() const { return Vector2((Left + Right) / 2, (Top + Bottom) / 2); }
	Vector2 Upper_Left() const { return Vector2(Left, Top); }
	Vector2 Upper_Right() const { return Vector2(Right, Top); }
	Vector2 Lower_Left() const { return Vector2(Left, Bottom); }
	Vector2 Lower_Right() const { return Vector2(Right, Bottom); }
	RectClass &operator+=(const Vector2 &o) { Left += o.X; Right += o.X; Top += o.Y; Bottom += o.Y; return *this; }
	void Scale(const Vector2 &s) { Left *= s.X; Right *= s.X; Top *= s.Y; Bottom *= s.Y; }
	void Scale_Relative_Center(float s) {
		const Vector2 c = Center(); const float w = Width() * s / 2, h = Height() * s / 2;
		*this = RectClass(c.X - w, c.Y - h, c.X + w, c.Y + h);
	}
};

// The player looks along +X from the origin.
struct Matrix3D {
	void Pre_Rotate_Z(float) {}
	float Get_Z_Rotation() const { return 0; }
};
inline Vector3 operator*(const Matrix3D &, const Vector3 &v) { return v; }

struct WWMath {
	static float Clamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
	static float Wrap(float v, float lo, float hi) { while (v < lo) v += hi - lo; while (v >= hi) v -= hi - lo; return v; }
	static float Fabs(float v) { return std::fabs(v); }
};

template <class T> struct DynamicVectorClass {
	std::vector<T> V;
	DynamicVectorClass() { V.reserve(256); }
	int Count() const { return int(V.size()); }
	T &operator[](int i) { return V[i]; }
	void Reset_Active() { V.clear(); }
	T *Uninitialized_Add() { assert(V.size() < V.capacity()); V.push_back(T()); return &V.back(); }
};

struct WW3D { static bool Is_Screen_UV_Biased() { return true; } };

class Render2DClass {
public:
	Render2DClass() : CoordinateScale(1, 1) {}
	void Set_Texture(const char *) {}
	void Reset() { Vertices.Reset_Active(); UVCoordinates.Reset_Active(); Colors.Reset_Active(); Indices.Reset_Active(); Update_Bias(); }
	void Set_Coordinate_Range(const RectClass &range);
	void Add_Quad(const Vector2 &v0, const Vector2 &v1, const Vector2 &v2, const Vector2 &v3, const RectClass &uv, unsigned long color = 0xFFFFFFFF);
	void Add_Quad_Backfaced(const Vector2 &v0, const Vector2 &v1, const Vector2 &v2, const Vector2 &v3, const RectClass &uv, unsigned long color = 0xFFFFFFFF);
	void Add_Quad(const RectClass &screen, const RectClass &uv, unsigned long color = 0xFFFFFFFF);
	void Move(const Vector2 &a);
	void Force_Alpha(float alpha);
	void Force_Color(int color);
	static void Set_Screen_Resolution(const RectClass &r) { ScreenResolution = r; }
	static const RectClass &Get_Screen_Resolution() { return ScreenResolution; }
	// Screen pixels of one quad on the 960x544 display.
	RectClass Pixels(int quad) {
		RectClass r(1e9f, 1e9f, -1e9f, -1e9f);
		for (int i = quad * 4; i < quad * 4 + 4; ++i) {
			const float x = (Vertices[i].X + 1) * 480, y = (1 - Vertices[i].Y) * 272;
			r.Left = std::fmin(r.Left, x); r.Right = std::fmax(r.Right, x);
			r.Top = std::fmin(r.Top, y); r.Bottom = std::fmax(r.Bottom, y);
		}
		return r;
	}
	int Quads() { return Vertices.Count() / 4; }
private:
	Vector2 CoordinateScale, CoordinateOffset, BiasedCoordinateOffset;
	DynamicVectorClass<unsigned short> Indices;
	DynamicVectorClass<Vector2> Vertices, UVCoordinates;
	DynamicVectorClass<unsigned long> Colors;
	static RectClass ScreenResolution;
	void Convert_Vert(Vector2 &out, const Vector2 &in);
	void Convert_Vert(Vector2 &out, float x, float y);
	void Update_Bias();
	void Internal_Add_Quad_Vertices(const Vector2 &, const Vector2 &, const Vector2 &, const Vector2 &);
	void Internal_Add_Quad_Vertices(const RectClass &);
	void Internal_Add_Quad_UVs(const RectClass &);
	void Internal_Add_Quad_Colors(unsigned long);
	void Internal_Add_Quad_VColors(unsigned long, unsigned long);
	void Internal_Add_Quad_HColors(unsigned long, unsigned long);
	void Internal_Add_Quad_Indicies(int, bool backfaced = false);
};
RectClass Render2DClass::ScreenResolution;

struct FontCharsClass {};
struct StyleMgrClass { enum { FONT_INGAME_TXT }; static FontCharsClass *Peek_Font(int) { return NULL; } };
struct Render2DSentenceClass {
	void Set_Font(FontCharsClass *) {}
	void Reset() {}
	void Build_Sentence(const WCHAR *) {}
	Vector2 Get_Text_Extents(const WCHAR *) { return Vector2(10, 10); }
	void Set_Location(const Vector2 &) {}
	void Draw_Sentence() {}
};
#define TRANSLATE(x) L""
enum { IDS_HUD_COMPASS_N, IDS_HUD_COMPASS_NE, IDS_HUD_COMPASS_E, IDS_HUD_COMPASS_SE,
	IDS_HUD_COMPASS_S, IDS_HUD_COMPASS_SW, IDS_HUD_COMPASS_W, IDS_HUD_COMPASS_NW };
struct TimeManager { static float Get_Frame_Seconds() { return 1.0f / 30; } };
struct HUDGlobalSettingsDef {
	static HUDGlobalSettingsDef *Get_Instance() { return NULL; }
	Vector3 Get_Nod_Color() { return Vector3(); }
	Vector3 Get_GDI_Color() { return Vector3(); }
	Vector3 Get_Neutral_Color() { return Vector3(); }
	Vector3 Get_Mutant_Color() { return Vector3(); }
	Vector3 Get_Renegade_Color() { return Vector3(); }
	Vector3 Get_Primary_Objective_Color() { return Vector3(); }
	Vector3 Get_Secondary_Objective_Color() { return Vector3(); }
	Vector3 Get_Tertiary_Objective_Color() { return Vector3(); }
};

enum { PLAYERTYPE_NOD, PLAYERTYPE_GDI };
enum RadarModeEnum { RADAR_NOBODY, RADAR_TEAMMATES, RADAR_ALL };
struct DefenseMock { float Get_Health() { return 1; } };
struct SmartGameObj { bool Is_Stealthed() { return false; } int Get_Player_Type() { return 0; } };
struct PhysicalGameObj {
	bool Is_Team_Visible() const { return true; }
	void *Peek_Physical_Object() { return NULL; }
	void *As_SoldierGameObj() { return NULL; }
	SmartGameObj *As_SmartGameObj() { return NULL; }
	DefenseMock *Get_Defense_Object() { return NULL; }
	int Get_Player_Type() { return 0; }
	void Get_Position(Vector3 *p) { *p = Vector3(); }
	int Get_Radar_Blip_Shape_Type() { return 0; }
	int Get_Radar_Blip_Color_Type() { return 0; }
	float Get_Radar_Blip_Intensity() { return 0; }
	void Set_Radar_Blip_Intensity(float) {}
};
static PhysicalGameObj *COMBAT_STAR = NULL;
struct BaseGameObj { PhysicalGameObj *As_PhysicalGameObj() { return NULL; } };
template <class T> struct SLNode { T *Data() { return NULL; } SLNode *Next() { return NULL; } };
template <class T> struct SListMock { SLNode<T> *Head() { return NULL; } };
struct GameObjManager { static SListMock<BaseGameObj> *Get_Game_Obj_List() { static SListMock<BaseGameObj> l; return &l; } };
struct Objective {
	bool DrawBlip; int Status; float BlipIntensity; Vector3 Position;
	int Radar_Blip_Color_Type() { return 0; }
};
struct ObjectiveManager {
	enum { STATUS_IS_PENDING };
	static int Get_Objective_Count() { return 0; }
	static Objective *Get_Objective(int) { return NULL; }
};
struct RadarMarkerClass { int ID, Type, Color; Vector3 Position; float Intensity; };

class RadarManager {
public:
	enum { BLIP_SHAPE_TYPE_NONE, BLIP_SHAPE_TYPE_HUMAN, BLIP_SHAPE_TYPE_VEHICLE, BLIP_SHAPE_TYPE_STATIONARY,
		BLIP_SHAPE_TYPE_OBJECTIVE, NUM_BLIP_SHAPE_TYPES, BLIP_BRACKET = NUM_BLIP_SHAPE_TYPES, BLIP_SWEEP, NUM_BLIP_TYPES };
	enum { BLIP_COLOR_TYPE_NOD, BLIP_COLOR_TYPE_GDI, BLIP_COLOR_TYPE_NEUTRAL, BLIP_COLOR_TYPE_MUTANT,
		BLIP_COLOR_TYPE_RENEGADE, BLIP_COLOR_TYPE_PRIMARY_OBJECTIVE, BLIP_COLOR_TYPE_SECONDARY_OBJECTIVE,
		BLIP_COLOR_TYPE_TERTIARY_OBJECTIVE, NUM_BLIP_COLOR_TYPES };
	static void Init();
	static void Update(const Matrix3D &player_tm, const Vector2 &center);
	static float Add_Blip(const Vector3 &pos, int shape_type, int color_type, float intensity, bool bracket, bool altitude_fade = false);
	static Render2DClass *Renderer;
	static DynamicVectorClass<RadarMarkerClass> Markers;
	static unsigned int BlipColors[NUM_BLIP_COLOR_TYPES];
	static const PhysicalGameObj *BracketObj;
	static RectClass BlipUV[NUM_BLIP_TYPES];
	static bool IsHidden;
	static float HiddenTimer;
	static RadarModeEnum RadarMode;
	static Render2DSentenceClass *CompassRenderers[8];
	static int CurrentCompassRendererIndex;
};
Render2DClass *RadarManager::Renderer;
DynamicVectorClass<RadarMarkerClass> RadarManager::Markers;
unsigned int RadarManager::BlipColors[NUM_BLIP_COLOR_TYPES];
const PhysicalGameObj *RadarManager::BracketObj;
RectClass RadarManager::BlipUV[NUM_BLIP_TYPES];
bool RadarManager::IsHidden;
float RadarManager::HiddenTimer;
RadarModeEnum RadarManager::RadarMode = RADAR_ALL;
Render2DSentenceClass *RadarManager::CompassRenderers[8];
int RadarManager::CurrentCompassRendererIndex;
static Matrix3D RadarTM;
'''

DRIVER = r'''
static const RectClass HudSpace(0, 0, 960, 544);
static const RectClass LoadingSpace(0, 0, 640, 480);
static Render2DClass *InfoRenderer;
static Vector2 InfoBase;

static void Hud_Init()
{
	InfoRenderer = new Render2DClass();
	InfoRenderer->Set_Coordinate_Range( Render2DClass::Get_Screen_Resolution() );
	@INFO_BASE@
}

static void Draw_Frame()
{
	InfoRenderer->Reset();
	RectClass uv;
	RectClass draw;
	@FRAME_1@
}

static bool Near(float a, float b) { return std::fabs(a - b) < 0.02f; }

static int Check(const char *name)
{
	Render2DClass::Set_Screen_Resolution(HudSpace);
	Draw_Frame();
	@RADAR_CENTER@
	RadarManager::Update(Matrix3D(), radar_center);
	assert(RadarManager::Renderer->Quads() == 3);
	const RectClass frame = InfoRenderer->Pixels(0);
	const RectClass left = RadarManager::Renderer->Pixels(0);
	const RectClass right = RadarManager::Renderer->Pixels(1);
	const RectClass blip = RadarManager::Renderer->Pixels(2);
	std::printf("%s frame %.1f,%.1f-%.1f,%.1f rings %.1f,%.1f-%.1f,%.1f blip %.1f,%.1f\n", name,
		frame.Left, frame.Top, frame.Right, frame.Bottom, left.Left, left.Top, right.Right, right.Bottom,
		blip.Center().X, blip.Center().Y);
	// HUD_MAIN draws the bezel around frame pixel (59, 80); the rings and the
	// blip of an object on the player are centred there within one pixel.
	const Vector2 bezel(frame.Left + 59, frame.Top + 80);
	const bool ok = Near(frame.Width(), 118) && Near(frame.Height(), 150) &&
		Near(right.Right - left.Left, 104) && Near(left.Height(), 102) && Near(right.Height(), 102) &&
		std::fabs((left.Left + right.Right) / 2 - bezel.X) <= 1.01f &&
		std::fabs((left.Top + left.Bottom) / 2 - bezel.Y) <= 1.01f &&
		std::fabs(blip.Center().X - bezel.X) <= 1.01f && std::fabs(blip.Center().Y - bezel.Y) <= 1.01f;
	if (!ok) std::printf("%s MISALIGNED\n", name);
	return ok ? 0 : 1;
}

int main()
{
	RadarMarkerClass *marker = RadarManager::Markers.Uninitialized_Add();
	marker->Type = RadarManager::BLIP_SHAPE_TYPE_HUMAN;
	int failed = 0;
	// First load: the HUD and the radar start in the HUD resolution.
	Render2DClass::Set_Screen_Resolution(HudSpace);
	Hud_Init();
	RadarManager::Init();
	failed |= Check("first-load");
	// Restart: the HUD stays, the radar starts again under the loading screen.
	Render2DClass::Set_Screen_Resolution(LoadingSpace);
	RadarManager::Init();
	failed |= Check("restart") << 1;
	return failed;
}
'''


def program(radar):
    hud, render2d = text(HUD), text(RENDER2D)
    conversion = section(render2d, 'void	Render2DClass::Set_Coordinate_Range(',
                         'void	Render2DClass::Add_Quad_VGradient(')
    rect_quad = section(render2d, 'void	Render2DClass::Add_Quad( const RectClass & screen, const RectClass & uv',
                        '\n}\n') + '\n}\n'
    layout = section(hud, 'Vector2	INFO_UV_SCALE(', '	// Reticle')
    driver = DRIVER.replace('@INFO_BASE@', section(hud, 'InfoBase = Render2DClass::', '\n'))
    driver = driver.replace('@FRAME_1@', section(hud, '	uv.Set( FRAME_1_UV_UL', '	uv.Set( FRAME_2_UV_UL')
                            .replace('RectClass draw = uv;', 'draw = uv;'))
    driver = driver.replace('@RADAR_CENTER@', section(hud, 'Vector2	radar_center = InfoBase', '\n'))
    init = section(radar, 'void 	RadarManager::Init()', '/*\n**\n*/\nvoid 	RadarManager::Shutdown()')
    update = section(radar, '#define	RADAR_RADIUS', '/*\n**\n*/\nvoid	RadarManager::Render( void )')
    return '\n'.join([MOCK, conversion, rect_quad, layout, '#define RADAR_TEXTURE "HUD_MAIN.TGA"', init, update, driver])


def run(radar):
    with tempfile.TemporaryDirectory() as folder:
        source, binary = Path(folder) / 'radar.cpp', Path(folder) / 'radar'
        source.write_text(program(radar))
        subprocess.run(['g++', '-std=c++17', '-w', '-g', '-fsanitize=address,undefined',
                        '-fno-sanitize-recover=undefined', str(source), '-o', str(binary)], check=True)
        return subprocess.run([str(binary)], text=True, capture_output=True,
                              env={'ASAN_OPTIONS': 'detect_leaks=0'})


class RadarHudCoordinateRangeTests(unittest.TestCase):
    def test_rings_and_blips_match_the_frame_after_load_and_restart(self):
        result = run(text(RADAR))
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
        lines = [line.split(' ', 1)[1] for line in result.stdout.splitlines()]
        self.assertEqual(lines[0], lines[1])

    def test_original_radar_is_wrong_only_after_restart(self):
        radar = text(RADAR)
        update = radar.index('void	RadarManager::Update(')
        self.assertEqual(radar[update:].count(RANGE), 1)
        result = run(radar[:update] + radar[update:].replace(RANGE, ''))
        self.assertEqual(result.returncode, 2, result.stdout + result.stderr)
        self.assertIn('restart MISALIGNED', result.stdout)

    def test_restart_still_loads_inside_the_loading_resolution(self):
        # The condition the original radar cannot follow on its own.
        reload = section(text(RUNTIME), 'A31VitaScopedLoadingRenderResolution reload_loading_resolution;', 'Input::Flush();')
        self.assertIn('cGod::Restart();', reload)

    def test_patch_registered_once(self):
        self.assertEqual(text(ROOT / 'tools/stage_sources.sh').count(PATCH), 1)
        self.assertTrue((ROOT / 'port/patches' / PATCH).is_file())


if __name__ == '__main__':
    unittest.main()
