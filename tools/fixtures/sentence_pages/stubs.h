// Host stand-ins for everything around the real render2dsentence.{h,cpp} and
// the real wwlib/vector.h. Test code only.
#pragma once
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>
typedef char16_t WCHAR; typedef uint8_t uint8; typedef uint16_t uint16; typedef uint32_t uint32;
typedef void *HFONT, *HBITMAP, *HDC;
#define WWINLINE inline
#define WWASSERT(x) assert(x)
#define WWMEMLOG(x)
#define WWPROFILE(x)
#define NEW_REF(C,P) (new C P)
#define REF_PTR_RELEASE(x) { if (x) (x)->Release_Ref(); x = NULL; }
#define REF_PTR_SET(d,s) { if (s) (s)->Add_Ref(); if (d) (d)->Release_Ref(); (d) = (s); }
template<class T> T max(T a, T b) { return a > b ? a : b; }
template<class T> T min(T a, T b) { return a < b ? a : b; }
class RefCountClass { int N = 1; public: virtual ~RefCountClass() {} void Add_Ref() { ++N; } void Release_Ref() { if (--N == 0) delete this; } };
class StringClass { std::string S; public: void operator=(const char *s) { S = s; } operator const char *() const { return S.c_str(); }
	void Format(const char *, const char *n, int) { S = n; } int Compare_No_Case(const char *o) { return S.compare(o); } };
struct Vector2 { float X, Y; Vector2(float x = 0, float y = 0) : X(x), Y(y) {} void Set(float x, float y) { X = x; Y = y; } };
inline Vector2 operator-(Vector2 a, Vector2 b) { return Vector2(a.X - b.X, a.Y - b.Y); }
struct Vector2i { int I, J; Vector2i(int i = 0, int j = 0) : I(i), J(j) {} void Set(int i, int j) { I = i; J = j; } };
struct ShaderClass { enum { DSTBLEND_ONE, SRCBLEND_ONE, GRADIENT_MODULATE, SECONDARY_GRADIENT_DISABLE };
	void Set_Dst_Blend_Func(int) {} void Set_Src_Blend_Func(int) {} void Set_Primary_Gradient(int) {} void Set_Secondary_Gradient(int) {} };
enum { WW3D_FORMAT_A4R4G4B4 = 1 };
struct SurfaceClass : RefCountClass {
	struct SurfaceDescription { int Format; unsigned Width, Height; };
	static int Created; int W, H; std::vector<uint16> P;
	SurfaceClass(int w, int h, int) : W(w), H(h), P(w * h) { ++Created; }
	void *Lock(int *s) { *s = W * 2; return P.data(); } void Unlock() {}
	void Get_Description(SurfaceDescription &d) { d.Format = 1; d.Width = W; d.Height = H; }
	SurfaceClass *Peek_D3D_Surface() { return this; } };
struct TextureClass : RefCountClass { enum { MIP_LEVELS_1 }; SurfaceClass *S; static int Live;
	TextureClass(int w, int h, int f, int) : S(new SurfaceClass(w, h, f)) { ++Live; --SurfaceClass::Created; }
	~TextureClass() { S->Release_Ref(); --Live; } void *Peek_DX8_Texture() { return this; }
	SurfaceClass *Get_Surface_Level() { S->Add_Ref(); return S; } };
struct DX8Wrapper { static bool Is_Initted() { return true; } static bool Is_Device_Lost() { return false; }
	static void _Copy_DX8_Rects(SurfaceClass *a, void *, int, SurfaceClass *b, void *) { b->P = a->P; } };
inline void SelectObject(void*,void*){} inline void DeleteObject(void*){} inline void DeleteDC(void*){}
