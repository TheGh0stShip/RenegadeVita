#pragma once
#include "stubs.h"
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
#include "rect.h"
struct Render2DClass { // records quads, paints unscaled texels like the 1:1 2D pass; back faces are culled
	struct Q { RectClass S, U; uint32 C; }; std::vector<Q> Quads; TextureClass *T = NULL; bool Hidden = false; ShaderClass Sh;
	static int Live; static std::map<std::pair<int,int>, uint16> Frame;
	Render2DClass() { ++Live; } ~Render2DClass() { REF_PTR_RELEASE(T); --Live; }
	static ShaderClass Get_Default_Shader() { return ShaderClass(); } static RectClass Get_Screen_Resolution() { return RectClass(0,0,960,544); }
	ShaderClass *Get_Shader() { return &Sh; } void Set_Coordinate_Range(const RectClass &) {}
	void Reset() { Quads.clear(); } void Move(Vector2) {} void Force_Alpha(float) {} void Set_Hidden(bool h) { Hidden = h; }
	void Set_Texture(TextureClass *t) { REF_PTR_SET(T, t); }
	void Add_Quad(const RectClass &s, const RectClass &u, uint32 c) { Quads.push_back({s, u, c}); }
	void Render() { if (Hidden || !T) return; for (Q &q : Quads) {
		if (q.S.Width() <= 0 || q.S.Height() <= 0) continue;
		int u = (int)lroundf(q.U.Left * T->S->W), v = (int)lroundf(q.U.Top * T->S->H);
		for (int y = 0; y < (int)q.S.Height(); ++y) for (int x = 0; x < (int)q.S.Width(); ++x) {
			uint16 p = T->S->P.at((v + y) * T->S->W + u + x);
			if (p >> 12) Frame[{(int)q.S.Left + x, (int)q.S.Top + y}] = p; } } }
};
