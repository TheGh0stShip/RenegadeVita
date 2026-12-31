"""Execute the production Vita sampler functions against an object-state GL fake."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
if not __package__:
    sys.path.insert(0, str(ROOT))


def build_contract(directory: Path, source: Path, sanitize: bool = False,
                   draw: bool = False, mip_filters: bool = False) -> Path:
    renderer = source.read_text()

    def section(start: str, end: str) -> str:
        offset = renderer.index(start)
        return renderer[offset:renderer.index(end, offset)]

    def function(start: str) -> str:
        offset = renderer.index(start)
        return renderer[offset:renderer.index("\n}\n", offset) + 3]

    # Compile the actual __vita__ bodies, not a second implementation of the cache.
    parts = [
        section("struct NativeTextureStageCache {", "struct NativeRenderStateCache {"),
        "NativeTextureStageCache g_texture_stage_cache[2] = {};\n",
        section("unsigned g_render_work_cache_mode =", "VitaIndexedMeshBatch g_indexed_mesh_batch;"),
        section("struct NativeTextureObjectSampler {", "void Read_Render_Work_Cache_Mode()"),
        section("bool Set_Texture_Stage_Enabled(", "bool Render_State_Cache_Matches("),
        section("GLenum To_GL_Texture_Argument(", "uint32_t Original_Primary_Color_Op("),
        function("void Invalidate_Render_Target_State()"),
        function("void Invalidate_Native_State_Cache()"),
        function("void Invalidate_Texture_Upload("),
        function("void Invalidate_Texture_State_Cache()"),
        function("bool Bind_Offscreen_Render_Target("),
        function("bool Restore_Default_Render_Target()"),
        section("bool Bind_Texture(uint32_t", "bool Apply_DX8_Texture_Stage_State("),
        section("bool Apply_DX8_Texture_Stage_State(", "void Apply_Platform_Texture_Stage("),
        function("void Release_Texture(uint32_t"),
    ]
    if draw:
        parts.extend((
            section("bool g_texture_stage_once_enabled =", "void Read_Texture_Stage_Once_Mode()"),
            function("void Begin_Batch_Texture_State("), function("void End_Batch_Texture_State()"),
            function("bool Texture_Combiner_Follows()"),
            function("void Apply_Platform_Texture_Stage("),
            section("uint32_t Original_Primary_Color_Op(", "int Get_Original_UV_Source("),
            function("void Replay_Static_Mesh_Batch("),
            function("void Apply_Indexed_Shader_State("),
        ))
        write_draw_sources(directory, source.parent, renderer)
    (directory / "sampler-production.inc").write_text("\n".join(parts))
    executable = directory / "sampler-cache-test"
    command = ["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", "-Werror",
               "-DRENEGADE_TEST_TEXTURE_DRAW" if draw else "-D__vita__=1",
               "-include", "initializer_list", f"-I{directory}",
               str(ROOT / "tools/vita_sampler_cache_test.cpp"), "-o", str(executable)]
    if sanitize:
        command[2:3] = ["-O1", "-g", "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
                        "-fno-sanitize-recover=all", "-no-pie"]
    if draw:
        if mip_filters:
            command.append("-DRENEGADE_VITA_DDS_MIP_FILTERS=1")
        command.extend(["-I" + str(ROOT / "port/renderer/vita"), "-Wno-error=extra"])
        for path in ("port/compatibility/include", "staging/ww3d2", "staging/wwlib",
                     "staging/wwmath", "staging/wwdebug"):
            command.extend(["-isystem", str(ROOT / path)])
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode:
        raise RuntimeError("Production sampler harness compilation failed:\n" + result.stderr)
    return executable


def write_draw_sources(directory, vita, renderer):
    """Keep both wrapper early-outs, the real surface upload and the draw together."""
    from tools.test_vita_texture_surface_contract import atlas_source
    from tools.test_vita_render_state_shadow import function_body

    staged = ROOT / "staging/ww3d2"
    wrapper = (staged / "dx8wrapper.h").read_text()
    texture = (staged / "texture.cpp").read_text()
    header = (staged / "texture.h").read_text()
    dx = (vita / "ww3d_dx8_boundary.cpp").read_text()
    ww3d = (staged / "ww3d.cpp").read_text()
    submit = function_body(dx, "void Submit_Bound_Triangles(")
    (directory / "indexed-stages.inc").write_text(
        submit[submit.index("const bool indexed_texturing ="):
               submit.index("Apply_Indexed_Texture_Coordinate_State(state.material)")])
    # Keep the original capability assignments and successful startup branch.
    ready = renderer.index("if (!g_shader_compiler_available || !display_ready || !gl_ready)")
    start = renderer.index("\n\t}\n", ready) + 4
    (directory / "filter-init.inc").write_text(
        renderer[start:renderer.index("g_logged_first_frame = false;", start)])
    (directory / "filter-caps.inc").write_text(
        dx[dx.index("Caps.TextureOpCaps ="):dx.index("memset(SupportTextureFormat")])
    (directory / "texture-enums.inc").write_text(
        header[header.index("enum FilterType"):header.index("// Create texture with")] +
        function_body(header, "void Apply_For_Platform_Boundary("))
    (directory / "draw-production.inc").write_text("\n".join((
        dx[dx.index("unsigned DX8Wrapper::TextureStageStates"):dx.index("RenderStateStruct DX8Wrapper::render_state")],
        texture[texture.index("unsigned _MinTextureFilters["):texture.index("// --------", texture.index("unsigned _MinTextureFilters["))],
        function_body(wrapper, "WWINLINE void DX8Wrapper::Set_DX8_Texture("),
        function_body(wrapper, "WWINLINE void DX8Wrapper::Set_DX8_Texture_Stage_State("),
        dx[dx.index("const D3DCAPS8 g_vita_caps_description"):dx.index("const D3DADAPTER_IDENTIFIER8 g_vita_adapter_description")],
        "DX8Caps g_vita_caps(g_vita_caps_description);",
        dx[dx.index("DX8Caps *DX8Wrapper::CurrentCaps"):dx.index("bool DX8Wrapper::FogEnable")],
        function_body(texture, "void TextureClass::_Init_Filters("),
        function_body(ww3d, "void WW3D::Set_Texture_Filter("),
        texture[texture.index("void TextureClass::Init()"):texture.index("void TextureClass::Invalidate()")],
        function_body(texture, "void TextureClass::Invalidate()"),
        function_body(texture, "void TextureClass::Apply(unsigned int stage)"),
        dx[dx.index("struct TextureStageSamplerState {"):
           dx.index("bool Apply_Texture_Stage_Transform(DWORD stage)")],
        dx[dx.index("void RenegadeVita_Release_DX8_Bound_Textures()"):
           dx.index("void RenegadeVita_Release_DX8_Scratch()")],
        function_body(dx, "HRESULT IDirect3DDevice8::SetTextureStageState("),
        function_body(dx, "HRESULT IDirect3DDevice8::SetTexture("),
        atlas_source(dx),
        function_body(dx, "HRESULT IDirect3DTexture8::GetLevelDesc("),
        function_body(dx, "HRESULT IDirect3DSurface8::LockRect("),
        function_body(dx, "HRESULT IDirect3DSurface8::UnlockRect("),
        function_body(dx, "HRESULT IDirect3DSurface8::Upload_Texture_Owner()"),
    )))


class VitaTextureDrawTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        directory = tempfile.TemporaryDirectory(prefix="renegade-texture-draw-")
        cls.addClassCleanup(directory.cleanup)
        cls.source = Path(os.environ.get("RENEGADE_SAMPLER_SOURCE",
                                        ROOT / "port/renderer/vita/ww3d_vita_renderer.cpp"))
        cls.sanitize = os.environ.get("RENEGADE_SAMPLER_SANITIZE") == "1"
        cls.default = build_contract(Path(directory.name), cls.source, cls.sanitize, draw=True)

    def run_draws(self, binary, filters=None):
        args = [] if filters is None else ["filters"]
        for mode in ("0", "15"):
            for once in ("0", "1"):
                with self.subTest(cache=mode, once=once, filters=filters):
                    result = subprocess.run([binary, mode, once, *args], capture_output=True,
                                            text=True, timeout=30)
                    self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                    self.assertIn("mismatches=0", result.stdout)
                    if filters is not None:
                        self.assertIn(f"filters={int(filters)}", result.stdout)
                    print(result.stdout.strip())

    def test_late_upload_at_draw(self):
        self.run_draws(self.default)

    def test_filter_tables_at_draw(self):
        self.run_draws(self.default, filters=False)
        with tempfile.TemporaryDirectory(prefix="renegade-filter-draw-") as directory:
            trial = build_contract(Path(directory), self.source, self.sanitize,
                                   draw=True, mip_filters=True)
            self.run_draws(trial, filters=True)


class VitaSamplerCacheTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.temporary = tempfile.TemporaryDirectory(prefix="renegade-sampler-")
        cls.addClassCleanup(cls.temporary.cleanup)
        cls.executable = build_contract(
            Path(cls.temporary.name),
            Path(os.environ.get("RENEGADE_SAMPLER_SOURCE", str(
                ROOT / "port/renderer/vita/ww3d_vita_renderer.cpp"))),
            sanitize=os.environ.get("RENEGADE_SAMPLER_SANITIZE") == "1")

    def run_case(self, name):
        for mode in ("0", "1"):
            with self.subTest(mode=mode):
                result = subprocess.run([str(self.executable), name, mode],
                                        capture_output=True, text=True)
                self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
                self.assertIn(f"sampler_cache={name} PASS", result.stdout)

    def test_shared_object(self): self.run_case("shared-object")
    def test_binding_restoration(self): self.run_case("binding-restoration")
    def test_redundant_bind(self): self.run_case("redundant-bind")
    def test_failed_write(self): self.run_case("failed-write")
    def test_failed_alias_write(self): self.run_case("failed-alias-write")
    def test_unrelated_object(self): self.run_case("unrelated-object")
    def test_delete_reuse(self): self.run_case("delete-reuse")
    def test_external_invalidation(self): self.run_case("external-invalidation")
    def test_invalid_stage(self): self.run_case("invalid-stage")
    def test_filter_translation(self): self.run_case("filter-translation")
    def test_batch_final_request(self): self.run_case("batch-final-request")
    def test_batch_cross_stage_order(self): self.run_case("batch-cross-stage-order")
    def test_batch_release_drops_pending(self): self.run_case("batch-release")
    def test_release_keeps_unrelated_state(self): self.run_case("release-scope")
    def test_texenv_shadow(self): self.run_case("texenv-shadow")
    def test_target_changes(self): self.run_case("target-switch")
    def test_upload_failure_and_alias(self): self.run_case("upload-scope")
    def test_colliding_names(self): self.run_case("collisions")

    def test_randomized_equivalence(self):
        """Random op streams (uploads, name reuse, releases, batched applies,
        combiner and env-mode changes): each draw must match the immediate
        reference model in both modes, and mode 1 must leave the fake GL in the
        same observable state as mode 0 while issuing no more writes."""
        for seed in range(1, 201):
            outputs = {}
            for mode in ("0", "1n", "1"):
                result = subprocess.run([str(self.executable), "random", mode, str(seed)],
                                        capture_output=True, text=True)
                self.assertEqual(result.returncode, 0,
                                 f"seed={seed} mode={mode}\n{result.stdout}{result.stderr}")
                fields = dict(item.split("=", 1) for item in result.stdout.split()
                              if "=" in item)
                outputs[mode] = fields
            with self.subTest(seed=seed):
                self.assertEqual(outputs["0"]["trace"], outputs["1n"]["trace"])
                self.assertEqual(outputs["0"]["trace"], outputs["1"]["trace"])
                self.assertGreater(int(outputs["0"]["draws"]), 0)
                for key in ("parameter_calls", "env_calls", "bind_calls"):
                    self.assertLessEqual(int(outputs["1n"][key]), int(outputs["0"][key]), key)
                    self.assertLessEqual(int(outputs["1"][key]), int(outputs["1n"][key]), key)


if __name__ == "__main__":
    unittest.main()
