// Lists vitaGL fixed-function program keys with the renderer's own selection
// function.
//   vita_ffp_program_list all            every program a draw can select
//   vita_ffp_program_list likely FILE... programs and patched variants of the
//                                        listed draws ("bits stage0 stage1
//                                        projected ...", census or host run)
// Lines: "v MASK", "f MASK LOW HIGH", "l VERTEX MASK LOW HIGH BLEND".

#include "ww3d_vita_ffp_program_select.h"

#include <array>
#include <cstdio>
#include <cstring>
#include <set>

using namespace RenegadeVitaFfpProgramSelect;

namespace {

std::set<uint32_t> g_vertex;
std::set<std::array<uint32_t, 3>> g_fragment;
std::set<std::array<uint32_t, 5>> g_links;

void Add(const DrawInputs &draw)
{
	const ProgramKey key = Select(draw);
	const auto &fragment = key.fragment;
	g_vertex.insert(key.vertex);
	g_fragment.insert({ fragment.mask, fragment.combiner_low, fragment.combiner_high });
	g_links.insert({ key.vertex, fragment.mask, fragment.combiner_low,
		fragment.combiner_high, key.blend });
}

bool Add_Listed(const char *path)
{
	FILE *file = fopen(path, "r");
	if (file == NULL) return false;
	char line[256];
	bool valid = true;
	while (fgets(line, sizeof(line), file) != NULL) {
		if (line[0] == '#' || line[0] == '\n') continue;
		unsigned bits, stage0, stage1, projected;
		if (sscanf(line, "%x %u %u %u", &bits, &stage0, &stage1, &projected) != 4) {
			valid = false;
			break;
		}
		const ShaderClass shader(bits);
		DrawInputs draw = {};
		draw.shader_bits = bits;
		draw.stage0 = stage0 != 0U;
		draw.projective = projected != 0U;
		// The mesh path binds the second stage only for shaders that use it;
		// a second texture under another shader reaches vitaGL only through
		// the indexed path, which the host run lists as flag 2.
		draw.stage1 = stage1 == 2U || (stage1 != 0U && shader.Uses_Post_Detail_Texture());
		for (unsigned fog = 0U; fog < 2U; ++fog) {
			draw.scene_fog = fog != 0U;
			Add(draw);
		}
	}
	fclose(file);
	return valid;
}

} // namespace

int main(int argc, char **argv)
{
	const bool all = argc == 2 && strcmp(argv[1], "all") == 0;
	if (!all && (argc < 3 || strcmp(argv[1], "likely") != 0)) return 2;
	if (all) {
		for (unsigned index = 0U; index < kPrograms; ++index) Add(Program_Inputs(index));
		if (g_fragment.size() != kPrograms || g_vertex.size() != kVertexPrograms) return 1;
	} else {
		for (int argument = 2; argument < argc; ++argument) {
			if (!Add_Listed(argv[argument])) {
				fprintf(stderr, "cannot read %s\n", argv[argument]);
				return 1;
			}
		}
	}
	for (const uint32_t mask : g_vertex) printf("v %08X\n", mask);
	for (const auto &key : g_fragment) printf("f %08X %08X %08X\n", key[0], key[1], key[2]);
	if (!all) {
		for (const auto &key : g_links)
			printf("l %08X %08X %08X %08X %08X\n", key[0], key[1], key[2], key[3], key[4]);
	}
	return 0;
}
