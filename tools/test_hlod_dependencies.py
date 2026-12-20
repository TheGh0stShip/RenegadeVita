from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

from tools.audit_hlod_dependencies import declared_render_names, inspect_hlod
from tools.test_prelit_material_candidates import chunk


def name(value, width):
    return value.encode('ascii') + bytes(width - len(value))


def array(kind, names):
    return chunk(kind, chunk(0x703, struct.pack('<If', len(names), 1.0)) +
                 b''.join(chunk(0x704, struct.pack('<I', i) + name(n, 32))
                          for i, n in enumerate(names)))


def hlod(arrays, count=1):
    return chunk(0x700, chunk(0x701, struct.pack('<II', 0x10000, count) +
                             name('RIG', 16) + name('TREE', 16)) + arrays)


class HlodDependencies(unittest.TestCase):
    def test_original_sibling_load_and_fallback(self):
        source = (Path(__file__).resolve().parents[1] /
                  'staging/ww3d2/assetmgr.cpp').read_text()
        create = source.split('WW3DAssetManager::Create_Render_Obj_For_LOD(', 1)[1]
        body = create.split('bool loaded = false;', 1)[1].split(
            'A35_Vita_Static_Load_Trace_Name("asset-load-on-demand-return"', 1)[0]
        body = body.rsplit('#if defined(__vita__)', 1)[0]
        probe = r'''
#include <cassert>
#include <cstring>
#include <string>
#define RENEGADE_VITA_PORT 1
#define RENEGADE_VITA_M00_DEMO 0
struct StringClass : std::string {
    using std::string::string;
    using std::string::operator=;
    StringClass(const StringClass& other, bool) : std::string(other) {}
    const char* Peek_Buffer() const { return c_str(); }
};
int primary, fallback;
bool available, parent;
bool Load_3D_Assets(const StringClass& file) {
    if (file.find("..\\") == 0) { ++fallback; return parent; }
    ++primary;
    return available;
}
bool request(StringClass* parsed_file, const char* filename, bool mesh_name=true) {
    bool already_parsed_without_prototype=false, loaded=false;
''' + body + r'''
    return loaded;
}
int main() {
    StringClass first, second;
    assert(!request(&first,"A.w3d"));
    available=true;
    assert(request(&first,"A.w3d"));
    assert(!request(&first,"A.w3d"));
    parent=true;
    assert(request(&first,"A.w3d"));
    assert(primary==2 && fallback==3);
    assert(request(&second,"A.w3d"));
    assert(request(&first,"A.w3d",false));
    assert(request(nullptr,"A.w3d"));
    assert(request(&first,"B.w3d"));
    assert(request(&first,"A.w3d"));
    assert(primary==7 && fallback==3);
}
'''
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / 'sibling'
            subprocess.run(['c++', '-std=c++11', '-x', 'c++', '-', '-o', str(exe)],
                           input=probe, text=True, check=True)
            subprocess.run([str(exe)], check=True)

    def test_other_prototype_header_names_keep_original_offsets(self):
        data=chunk(0x750,bytes(16)+name('RIG.HIDDEN',32))
        data+=chunk(0x741,chunk(1,bytes(8)+name('SHOCK',32)))
        data+=chunk(0x742,chunk(1,bytes(8)+name('RING',32)))
        for kind in (0x300,0x400,0x420,0x600,0xa00):
            data+=chunk(kind,chunk(kind+1,bytes(4)+name('MODEL',16)))
        rows=declared_render_names(data)
        self.assertEqual([r['kind'] for r in rows],
            ['null','sphere','ring','hmodel','lodmodel','collection','aggregate','sound'])
        self.assertEqual(rows[0]['name'],'RIG.HIDDEN')
        with self.assertRaises(ValueError):
            declared_render_names(chunk(0x750,bytes(47)))

    def test_mesh_owner_opens_headers_without_outer_nesting_flag(self):
        header=struct.pack('<II',0x40002,0)+name('BODY',16)+name('RIG',16)
        self.assertEqual(declared_render_names(chunk(0,chunk(0x1f,header),False)),
                         [{'name':'RIG.BODY','kind':'mesh'}])

    def test_lods_aggregates_and_repeated_names_preserved(self):
        data = hlod(array(0x702, ['RIG.BODY', 'RIG.BODY']) +
                    array(0x702, ['RIG.LOW']) + array(0x705, ['ATTACH']) +
                    chunk(0x706, b'proxy data'), 2)
        row = inspect_hlod(data)[0]
        self.assertEqual(row['hierarchy_name'], 'TREE')
        self.assertEqual([o['name'] for o in row['arrays'][0]['objects']], ['RIG.BODY'] * 2)
        self.assertEqual(row['arrays'][2]['kind'], 'aggregate')
        self.assertFalse(row['runtime_resolution_proven'])

    def test_counts_and_fixed_widths_are_not_guessed(self):
        with self.assertRaises(ValueError):
            inspect_hlod(hlod(array(0x702, []), 2))
        with self.assertRaises(ValueError):
            inspect_hlod(hlod(chunk(0x702, chunk(0x703, struct.pack('<If', 1, 1.0)))))
        with self.assertRaises(ValueError):
            inspect_hlod(hlod(chunk(0x702, chunk(0x703, struct.pack('<If', 1, 1.0)) +
                              chunk(0x704, bytes(35)))))
        with self.assertRaises(ValueError):
            inspect_hlod(hlod(chunk(0x702, chunk(0x703, struct.pack('<If', 1, 1.0)) +
                              chunk(0x704, bytes(4) + b'X' * 32))))
        self.assertEqual(inspect_hlod(chunk(0x200, b'not an HLOD')), [])

    def test_embedded_names_do_not_become_external_filenames(self):
        header = struct.pack('<II', 0x40002, 0) + name('BODY', 16) + name('RIG', 16)
        data = (chunk(0, chunk(0x1f, header), True) +
                chunk(0x740, bytes(8) + name('RIG.BOX', 32)) +
                hlod(array(0x702, ['RIG.BODY'])))
        self.assertEqual(declared_render_names(data),
                         [{'name': 'RIG.BODY', 'kind': 'mesh'},
                          {'name': 'RIG.BOX', 'kind': 'box'},
                          {'name': 'RIG', 'kind': 'hlod'}])
        with self.assertRaises(ValueError):
            declared_render_names(chunk(0x740, bytes(39)))

    def test_emitter_and_dazzle_prototypes_keep_their_names(self):
        data = (chunk(0x500, chunk(0x501, bytes(4) + name('SMOKE', 16))) +
                chunk(0x900, chunk(0x901, b'RIG.HEADLIGHT\0')))
        self.assertEqual(declared_render_names(data),
                         [{'name': 'SMOKE', 'kind': 'emitter'},
                          {'name': 'RIG.HEADLIGHT', 'kind': 'dazzle'}])
        with self.assertRaises(ValueError):
            declared_render_names(chunk(0x500, chunk(0x501, bytes(19))))
        with self.assertRaises(ValueError):
            declared_render_names(chunk(0x900, chunk(0x901, b'NO_TERMINATOR')))
