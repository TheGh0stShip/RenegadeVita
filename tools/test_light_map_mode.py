"""Light maps are drawn as the original's options draw them: as a second texture."""
from pathlib import Path
import os
import struct
import subprocess
import tempfile
import unittest

from tools.audit_m13_level_owners import chunks
from tools.audit_prelit_material_candidates import select_prelit
from tools.renegade_cinematic_dependency_scan import MixArchive

ROOT = Path(__file__).resolve().parents[1]
RETAIL = Path(os.environ.get('RENEGADE_RETAIL_ROOT', ROOT / 'retail-pc')) / 'Data'
EXTRA_PASS, SECOND_TEXTURE = 0x25, 0x26

PROGRAM = r'''
#include "renegade_light_map_mode.h"
#include <assert.h>
#include <stdint.h>
#include <strings.h>
#include <unistd.h>
#include "w3d_flags.inc"
struct WW3D {
    enum PrelitModeEnum { PRELIT_MODE_VERTEX, PRELIT_MODE_LIGHTMAP_MULTI_PASS, PRELIT_MODE_LIGHTMAP_MULTI_TEXTURE };
    static PrelitModeEnum mode;
    static PrelitModeEnum Get_Prelit_Mode() { return mode; }
};
WW3D::PrelitModeEnum WW3D::mode;
enum { PRELIT_VERTEX = 1, PRELIT_LIGHTMAP_MULTI_PASS, PRELIT_LIGHTMAP_MULTI_TEXTURE };
static void Set_Flag(int, bool) {}
#define WWASSERT(x) assert(x)
enum { W3D_NAME_LEN = 16 };
#define strnicmp strncasecmp
struct W3dMeshHeader3Struct { uint32_t Attributes; char MeshName[W3D_NAME_LEN], ContainerName[W3D_NAME_LEN]; };
#include "missing.inc"
struct Context { W3dMeshHeader3Struct Header; uint32_t PrelitChunkID; };
static uint32_t Selected(int mode, uint32_t attributes, const char *container = "", const char *mesh = "")
{
    Context storage = {}, *context = &storage;
    storage.Header.Attributes = attributes;
    strncpy(storage.Header.ContainerName, container, W3D_NAME_LEN);
    strncpy(storage.Header.MeshName, mesh, W3D_NAME_LEN);
    WW3D::mode = static_cast<WW3D::PrelitModeEnum>(mode);
    #include "selection.inc"
    return storage.PrelitChunkID;
}
static int Read(const char *text)
{
    FILE *file = fopen("light-maps.flag", "wb"); assert(file != NULL);
    fputs(text, file); fclose(file);
    return Renegade_Light_Map_Mode_Read("light-maps.flag");
}
int main()
{
    // The two values are the loader's own.
    assert(static_cast<int>(RENEGADE_LIGHT_MAP_PASS) == WW3D::PRELIT_MODE_LIGHTMAP_MULTI_PASS);
    assert(static_cast<int>(RENEGADE_LIGHT_MAP_TEXTURE) == WW3D::PRELIT_MODE_LIGHTMAP_MULTI_TEXTURE);
    unlink("light-maps.flag");
    assert(Renegade_Light_Map_Mode_Read("light-maps.flag") == RENEGADE_LIGHT_MAP_TEXTURE);
    assert(Read("RVLM1 1\n") == RENEGADE_LIGHT_MAP_PASS);
    assert(Read("RVLM1 2\n") == RENEGADE_LIGHT_MAP_TEXTURE);
    static const char *const broken[] = {"", "RVLM1 1", "RVLM1 1\n\n", "RVLM1 0\n", "RVLM1 3\n", "RVLM2 1\n", "RVLM1 11\n"};
    for (const char *text : broken) assert(Read(text) == RENEGADE_LIGHT_MAP_TEXTURE);
    assert(Renegade_Light_Map_Mode_Parse(NULL, 8U) == RENEGADE_LIGHT_MAP_TEXTURE);

    const uint32_t unlit = W3D_MESH_FLAG_PRELIT_UNLIT, vertex = W3D_MESH_FLAG_PRELIT_VERTEX,
        pass = W3D_MESH_FLAG_PRELIT_LIGHTMAP_MULTI_PASS, texture = W3D_MESH_FLAG_PRELIT_LIGHTMAP_MULTI_TEXTURE;
    // A wall has both kinds of light map, a ladder or a window only the second texture.
    assert(Selected(RENEGADE_LIGHT_MAP_PASS, unlit | vertex | pass | texture) == W3D_CHUNK_PRELIT_LIGHTMAP_MULTI_PASS);
    assert(Selected(RENEGADE_LIGHT_MAP_PASS, unlit | vertex | texture) == W3D_CHUNK_PRELIT_VERTEX);
    const int normal = Renegade_Light_Map_Mode_Read("no-such-file");
    assert(Selected(normal, unlit | vertex | pass | texture) == W3D_CHUNK_PRELIT_LIGHTMAP_MULTI_TEXTURE);
    assert(Selected(normal, unlit | vertex | texture) == W3D_CHUNK_PRELIT_LIGHTMAP_MULTI_TEXTURE);
    // Two models carry the mark without the data; their neighbours have both.
    assert(Selected(normal, vertex | texture, "HND_INT_LM005", "HND#ALPHA_CIL01") == W3D_CHUNK_PRELIT_VERTEX);
    assert(Selected(normal, vertex | texture, "HND_INT_LM005", "HND#ALPH_CAGE") == W3D_CHUNK_PRELIT_VERTEX);
    assert(Selected(normal, vertex | texture, "HND_INT_LM005", "HND#TAMP") == W3D_CHUNK_PRELIT_LIGHTMAP_MULTI_TEXTURE);
    assert(Selected(normal, vertex | texture, "OTHER", "HND#ALPHA_CIL01") == W3D_CHUNK_PRELIT_LIGHTMAP_MULTI_TEXTURE);
    // What was never light mapped is found as before.
    assert(Selected(normal, unlit | vertex) == W3D_CHUNK_PRELIT_VERTEX);
    assert(Selected(normal, unlit) == W3D_CHUNK_PRELIT_UNLIT);
}
'''


def fields(node):
    result = {}
    for child in chunks(node):
        result.setdefault(child.kind, []).append(child.data)
    return result


def numbers(data):
    return struct.unpack(f'<{len(data) // 4}I', data)


def layers(wrapper, triangles):
    """(passes, [(texture name per triangle, coordinates, coordinate indices)]) of one variant."""
    top = fields(wrapper)
    names = [chunks(texture.data)[0].data.split(b'\0')[0].lower()
             for texture in chunks(top[0x30][0])] if 0x30 in top else []
    result = []
    for data in top.get(0x38, []):
        for stage in fields(data).get(0x48, []):
            parts = fields(stage)
            used = [names[index] if index < len(names) else None
                    for index in numbers(parts[0x49][0])]
            result.append((tuple(used * triangles if len(used) == 1 else used),
                           parts.get(0x4a), parts.get(0x4b)))
    return len(top.get(0x38, [])), result


class LightMapModeTests(unittest.TestCase):
    def test_flag_file_and_the_loaders_choice(self):
        loader = (ROOT / 'staging/ww3d2/meshmdlio.cpp').read_text(encoding='latin-1')
        start = loader.index('switch (WW3D::Get_Prelit_Mode()) {')
        selection = loader[start:loader.index('\n\t\t}', start) + 4]
        start = loader.index('static bool Marked_Light_Map_Is_Missing(')
        missing = loader[start:loader.index('\n}\n', start) + 3]
        header = (ROOT / 'staging/ww3d2/w3d_file.h').read_text(encoding='latin-1')
        flags = [line for line in header.splitlines() if line.startswith('#define W3D_MESH_FLAG_PRELIT_')]
        kinds = [line.split('//')[0] for line in header.splitlines()
                 if line.strip().startswith('W3D_CHUNK_PRELIT_')]
        self.assertEqual((len(flags), len(kinds)), (5, 4))
        with tempfile.TemporaryDirectory(prefix='renegade-light-maps-') as folder:
            work = Path(folder)
            (work / 'selection.inc').write_text(selection)
            (work / 'missing.inc').write_text(missing)
            (work / 'w3d_flags.inc').write_text(
                '\n'.join(flags) + '\nenum {\n' + '\n'.join(kinds) + '\n};\n')
            (work / 'test.cpp').write_text(PROGRAM)
            subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', '-Werror',
                            '-Wno-implicit-fallthrough', '-I', folder,
                            '-I', str(ROOT / 'port/platform'), str(work / 'test.cpp'),
                            '-o', str(work / 'test')], check=True)
            subprocess.run([str(work / 'test')], cwd=folder, check=True)

    def test_console_and_host_set_it_before_the_first_model(self):
        console = (ROOT / 'port/platform/vita/a31_vita_runtime.cpp').read_text()
        self.assertEqual(console.count('WW3D::Set_Prelit_Mode('), 1)
        self.assertLess(console.index('WW3D::Set_Prelit_Mode('), console.index('asset_manager = new '))
        host = (ROOT / 'tools/host_a30_definitions/a31_interactive_main.cpp').read_text()
        self.assertEqual(host.count('WW3D::Set_Prelit_Mode('), 1)
        self.assertLess(host.index('WW3D::Set_Prelit_Mode('), host.index('Stage("wwphys_init");'))

    @unittest.skipUnless((RETAIL / 'always.dat').is_file(), 'retail data unavailable')
    def test_only_two_retail_models_lack_the_variant_they_are_marked_with(self):
        lacking = []
        for level in ('always.dat', 'M02.mix'):
            archive = MixArchive(RETAIL / level)
            for name in archive.entries:
                if not name.lower().endswith('.w3d'):
                    continue
                for mesh in chunks(archive.read_binary(name)):
                    if mesh.kind != 0:
                        continue
                    parts = {child.kind: child.data for child in mesh.children}
                    if 0x1f not in parts:
                        continue
                    chosen = select_prelit(numbers(parts[0x1f][4:8])[0], 2)
                    if chosen is not None and chosen not in parts:
                        lacking.append((name.lower(), parts[0x1f][8:24].split(b'\0')[0],
                                        parts[0x1f][24:40].split(b'\0')[0], chosen, 0x24 in parts))
        self.assertEqual(sorted(lacking), [
            ('hnd_int_lm005.w3d', b'HND#ALPHA_CIL01', b'HND_INT_LM005', SECOND_TEXTURE, True),
            ('hnd_int_lm005.w3d', b'HND#ALPH_CAGE', b'HND_INT_LM005', SECOND_TEXTURE, True)])

    @unittest.skipUnless((RETAIL / 'M01.mix').is_file(), 'retail data unavailable')
    def test_both_variants_of_a_retail_model_draw_the_same_layers(self):
        for level, counts in (('M01.mix', (735, 1588, 853, 32)), ('M13.mix', (139, 348, 209, 7))):
            archive = MixArchive(RETAIL / level)
            both = extra = second = only_texture = 0
            for name in archive.entries:
                if not name.lower().endswith('.w3d'):
                    continue
                for mesh in chunks(archive.read_binary(name)):
                    if mesh.kind != 0:
                        continue
                    parts = {child.kind: child.data for child in mesh.children}
                    attributes = numbers(parts[0x1f][4:8])[0]
                    triangles = numbers(parts[0x1f][40:44])[0]
                    kept = select_prelit(attributes, 1)
                    chosen = select_prelit(attributes, 2)
                    if chosen != SECOND_TEXTURE:
                        self.assertEqual(kept, chosen)  # nothing else changes
                        continue
                    if kept != EXTRA_PASS:
                        only_texture += 1
                        continue
                    both += 1
                    passes, old = layers(parts[EXTRA_PASS], triangles)
                    fewer, new = layers(parts[SECOND_TEXTURE], triangles)
                    extra, second = extra + passes, second + fewer
                    self.assertEqual(passes, fewer + 1, name)
                    light = lambda layer: any(texture is not None and b'+' in texture for texture in layer[0])
                    self.assertEqual([layer for layer in old if not light(layer)],
                                     [layer for layer in new if not light(layer)], name)
                    # One light map at the end, or the same one with every layer.
                    self.assertEqual(len([layer for layer in old if light(layer)]), 1, name)
                    self.assertTrue(all(layer == old[-1] for layer in new if light(layer)), name)
                    self.assertTrue(any(light(layer) for layer in new), name)
            self.assertEqual((both, extra, second, only_texture), counts, level)


if __name__ == '__main__':
    unittest.main()
