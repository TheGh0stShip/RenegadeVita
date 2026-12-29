"""Replay the effect patch chain and exercise both decal material selectors."""
import subprocess
from pathlib import Path
import tempfile
import unittest
from tools.original_effect_source_replay import replay

ROOT = Path(__file__).resolve().parents[1]


class OriginalDecalSubmission(unittest.TestCase):
    def test_anchored_connected_replay(self):
        with tempfile.TemporaryDirectory() as directory:
            replay(directory)
            mesh = Path(directory, 'mesh.cpp').read_text()
            native = mesh.split('RenegadeVitaRenderer::Submit_Mesh(*this, rinfo);', 1)[1].split('#else', 1)[0]
            self.assertIn('RINFO_OVERRIDE_ADDITIONAL_PASSES_ONLY', native)
            self.assertIn('Get_Decal_Rejection_Distance()', native)
            self.assertIn('TheDX8MeshRenderer.Add_To_Render_List(DecalMesh)', native)
            ww3d = Path(directory, 'ww3d.cpp').read_text().split('void WW3D::Flush(RenderInfoClass & rinfo)', 1)[1]
            self.assertLess(ww3d.index('TheDX8MeshRenderer.Flush();'), ww3d.index('Render_And_Clear_Static_Sort_Lists'))
            decal = Path(directory, 'decalmsh.cpp').read_text()
            original = (ROOT / 'upstream/CnC_Renegade/Code/ww3d2/decalmsh.cpp').read_text()
            for kind in ('Rigid', 'Skin'):
                signature = f'void {kind}DecalMeshClass::Render(void)'
                body = decal.split(signature, 1)[1].split('/***********************************************************************************************', 1)[0]
                reference = original.split(signature, 1)[1].split('/***********************************************************************************************', 1)[0]
                self.assertEqual(body.strip(), reference.strip())
                self.assertNotIn("Submit_Decals_Unsupported", body)

    def test_materials_are_indexed_by_vertex(self):
        source = (ROOT / "staging/ww3d2/decalmsh.cpp").read_text(encoding="latin1")
        methods = []
        for kind in ("Rigid", "Skin"):
            start = source.index(f"int {kind}DecalMeshClass::Process_Material_Run(")
            methods.append(source[start:source.index("\n}", start)+2])
        with tempfile.TemporaryDirectory() as directory:
            exe = Path(directory) / "decal"
            subprocess.run(["g++", "-std=c++17", "-O2", "-no-pie",
                            "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                            "-x", "c++", "-", "-o", exe], check=True, text=True,
                           input=FIXTURE + "\n".join(methods) + RUN)
            subprocess.run([exe], check=True, timeout=10)

    def test_original_list_owner_and_reset(self):
        boundary = (ROOT / 'port/renderer/vita/ww3d_dx8_boundary.cpp').read_text()
        queue = boundary.split('void DX8MeshRendererClass::Add_To_Render_List', 1)[1].split('void DX8MeshRendererClass::Flush', 1)[0]
        for statement in ('Set_Next_Visible(visible_decal_meshes)', 'visible_decal_meshes = decalmesh',
                          'decal_mesh->Render()', 'Peek_Next_Visible()', 'visible_decal_meshes = NULL',
                          'D3DRS_ZBIAS, 8', 'D3DRS_ZBIAS, 0'):
            self.assertIn(statement, queue)


FIXTURE = r"""
#include <cassert>
namespace DX8Wrapper {
    int texture, material, shader;
    void Set_Texture(int stage, int value) { assert(!stage); texture = value; }
    void Set_Material(int value) { material = value; }
    void Set_Shader(int value) { shader = value; }
}
struct Mesh {
    struct Face { int I; };
    struct Faces {
        Face faces[8];
        int count = 0;
        int Count() const { return count; }
        Face &operator[](int i) { assert(i >= 0 && i < count); return faces[i]; }
    } Polys;
    int Textures[8], Shaders[8], VertexMaterials[24];
};
struct RigidDecalMeshClass : Mesh { int Process_Material_Run(int); };
struct SkinDecalMeshClass : Mesh { int Process_Material_Run(int); };
"""

RUN = r"""
template<class T> void check(bool skin) {
    T m = {};
    // Two faces per decal. A rigid clipped fan shares its first vertex,
    // while the skin path emits three new vertices per triangle.
    for (int removed=0; removed<=2; removed+=2) {
        int count = m.Polys.count = 8-removed;
        for (int i=0; i<count; ++i) {
            m.Polys[i].I = skin ? 3*i : 4*(i/2);
            m.Textures[i] = (i+removed >= 4) ? 11 : 9;
            m.Shaders[i] = (i+removed >= 6) ? 22 : 8;
        }
        for (int i=0; i<count*(skin ? 3 : 2); ++i)
            m.VertexMaterials[i] = (!removed && i < (skin ? 6 : 4)) ? 5 : 7;
        for (int i=0; i<count; i+=2) {
            assert(m.Process_Material_Run(i) == i+2);
            assert(DX8Wrapper::texture == m.Textures[i] && DX8Wrapper::shader == m.Shaders[i]);
            assert(DX8Wrapper::material == (i+removed ? 7 : 5));
        }
    }
}
int main() { check<RigidDecalMeshClass>(false); check<SkinDecalMeshClass>(true); }
"""
