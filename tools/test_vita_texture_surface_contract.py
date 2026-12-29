import pathlib
import re
import subprocess
import tempfile
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[1]


class VitaTextureSurfaceContractTests(unittest.TestCase):
    def test_sentence_fallback_never_draws_a_missing_atlas(self):
        owner = (ROOT / "staging/ww3d2/render2dsentence.cpp").read_text()
        start = owner.index("TextureClass *new_texture = NULL;", owner.index("::Build_Textures (void)"))
        body = owner[start:owner.index("REF_PTR_RELEASE (curr_surface);", start)]
        harness = r"""
#include <cassert>
#include <cstddef>
#define __vita__ 1
#define RENEGADE_VITA_PORT 1
#define REF_PTR_RELEASE(p) do { delete p; p = nullptr; } while(0)
enum { WW3D_FORMAT_A4R4G4B4 };
bool direct;
int failure, copies;
namespace RenegadeVitaRenderer { bool Use_Direct_Text_Atlas_Upload() { return direct; } }
struct SurfaceClass { void *Peek_D3D_Surface() { return this; } };
struct TextureClass {
    enum { MIP_LEVELS_1 };
    TextureClass(int,int,int,int) {}
    TextureClass(SurfaceClass*,int) {}
    void *Peek_DX8_Texture() { return failure == 1 ? nullptr : this; }
    SurfaceClass *Get_Surface_Level() {
        assert(Peek_DX8_Texture());
        return failure == 2 ? nullptr : new SurfaceClass;
    }
};
namespace DX8Wrapper {
void _Copy_DX8_Rects(void *s,void*,int,void *d,void*) { assert(s && d); ++copies; }
}
struct Render2DClass {
    bool hidden, assigned;
    void Set_Hidden(bool f) { hidden = f; }
    void Set_Texture(TextureClass *t) { assigned = t != nullptr; }
} renderer;
struct { struct {
    int Count() { return 1; }
    Render2DClass *operator[](int) { return &renderer; }
} Renderers; } surface_info;
int main() {
    SurfaceClass source, *curr_surface = &source;
    struct { int Format=0, Width=32, Height=32; } desc;
    for (int mode=0; mode<2; ++mode) for (failure=2; failure>=0; --failure) {
        copies = 0;
        direct = mode;
""" + body + r"""
        const bool valid = failure == 0 || (direct && failure == 2);
        assert(renderer.hidden == !valid && renderer.assigned == valid);
        assert(copies == (!direct && valid));
    }
}
"""
        with tempfile.TemporaryDirectory() as folder:
            exe = pathlib.Path(folder) / "sentence"
            subprocess.run(["g++", "-std=c++17", "-O1", "-fsanitize=address,undefined",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=harness, text=True, check=True)
            subprocess.run([exe], check=True)

    def test_atlas_conversion_and_snapshot_rollback(self):
        vita = ROOT / "port/renderer/vita"
        dx = (vita / "ww3d_dx8_boundary.cpp").read_text()
        signatures = (
            "uint32_t Mix_Texture_Checksum(", "unsigned Surface_Bytes_Per_Pixel(",
            "bool Convert_Surface_Pixel_To_RGBA(", "bool Surface_Format_Can_Convert_To_RGBA(",
            "uint32_t Expand_A4R4G4B4_Row(", "uint32_t Expand_A1R5G5B5_Row(",
            "UINT IDirect3DTexture8::GetLevelCount(", "IDirect3DSurface8::IDirect3DSurface8(",
            "IDirect3DSurface8::~IDirect3DSurface8(", "ULONG IDirect3DSurface8::AddRef(",
            "ULONG IDirect3DSurface8::Release(", "HRESULT IDirect3DSurface8::GetDesc(",
            "void IDirect3DSurface8::Set_Texture_Owner(", "void Destroy_Texture_Surface_Levels(",
            "bool Allocate_Texture_Surface_Levels(", "bool Attach_Texture_Surface_Copy(",
            "bool Convert_Surface_To_RGBA(", "bool Bound_Linear_Upload_Succeeded(",
            "bool Upload_Texture_Level_From_Surface(", "IDirect3DTexture8 *Create_Packed_A1R5G5B5_Texture(",
            "ULONG IDirect3DBaseTexture8::AddRef(", "IDirect3DTexture8 *Create_Checkerboard_Fallback()\n{",
            "IDirect3DTexture8 *Create_Texture_From_Surface(",
            "ULONG IDirect3DBaseTexture8::Release(",
        )
        with tempfile.TemporaryDirectory(prefix="atlas-upload-") as folder:
            work = pathlib.Path(folder)
            starts = [dx.index(signature) for signature in signatures]
            (work / "atlas.inc").write_text("\n".join(
                dx[start:dx.index("\n}", start) + 2] for start in starts))
            exe = work / "test"
            for flags in (("-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"),
                          ("-O3",)):
                subprocess.run(["c++", "-std=c++17", *flags, "-I", work, "-I", vita,
                                "-I", ROOT / "port/compatibility/include",
                                ROOT / "tools/host_atlas_upload_test.cpp", "-o", exe], check=True)
                run = subprocess.run([exe] + (["time"] if flags == ("-O3",) else []),
                                     capture_output=True, text=True, timeout=45)
                self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
                print(run.stdout, end="")

    def test_procedural_textures_keep_the_original_vita_surface_allocation_path(self):
        texture = (ROOT / "staging/ww3d2/texture.cpp").read_text(
            encoding="utf-8", errors="replace"
        )
        constructor_start = texture.index(
            "TextureClass::TextureClass(unsigned width,"
        )
        constructor_end = texture.index(
            "TextureClass::TextureClass(\n\tconst char *name", constructor_start
        )
        constructor = texture[constructor_start:constructor_end]

        # Render2DSentence builds its glyph atlas through this original
        # procedural TextureClass constructor.  Vita must retain the ordinary
        # DX8-shaped allocation so CopyRects can upload those glyph surfaces.
        self.assertIn("D3DTexture = DX8Wrapper::_Create_DX8_Texture", constructor)
        self.assertIn("mip_level_count, pool, rendertarget);", constructor)
        self.assertNotIn("(void)rendertarget;", constructor)

    def test_dx8_texture_handles_expose_lockable_surface_levels(self):
        header = (ROOT / "port/renderer/vita/d3d8.h").read_text(
            encoding="utf-8"
        )
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )

        for needle in (
            "IDirect3DSurface8 **SurfaceLevels;",
            "DWORD *SurfaceLockFlags;",
            "DWORD Priority;",
            "UINT LockedSurfaceCount;",
            "bool *SurfaceLocked;",
            "bool TextureLocked;",
            "void Set_Texture_Owner(IDirect3DTexture8 *texture, UINT level);",
            "HRESULT Upload_Texture_Owner();",
            "IDirect3DTexture8 *OwnerTexture;",
            "UINT OwnerTextureLevel;",
            "DWORD LockFlags;",
            "bool Locked;",
            "HRESULT LockRect(UINT level, D3DLOCKED_RECT *locked, const RECT *rectangle,",
            "HRESULT UnlockRect(UINT level);",
        ):
            self.assertIn(needle, header)

        self.assertIn("IDirect3DTexture8 *DX8Wrapper::_Create_DX8_Texture(unsigned int width,", boundary)
        self.assertIn("Calculate_Texture_Mip_Count(width, height,", boundary)
        self.assertIn("Allocate_Texture_Surface_Levels(texture)", boundary)
        self.assertIn("Upload_Texture_Level_From_Surface(texture, level)", boundary)
        self.assertIn("Destroy_Texture_Surface_Levels(static_cast<IDirect3DTexture8 *>(this));", boundary)

    def test_get_surface_level_returns_valid_refcounted_surface_not_invalid_call(self):
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )
        method = boundary[
            boundary.index("HRESULT IDirect3DTexture8::GetSurfaceLevel"):
            boundary.index("HRESULT IDirect3DTexture8::LockRect")
        ]

        self.assertIn("SurfaceLevels[level]->AddRef();", method)
        self.assertIn("*surface = SurfaceLevels[level];", method)
        self.assertIn("new (std::nothrow) IDirect3DSurface8(", method)
        self.assertIn("*surface = descriptor_surface;", method)
        self.assertNotEqual(
            method.count("return static_cast<HRESULT>(D3DERR_INVALIDCALL);"),
            1,
            "GetSurfaceLevel must not collapse back to a single invalid-call stub",
        )

    def test_texture_lock_unlock_uploads_writable_surface_storage(self):
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )
        lock_method = boundary[
            boundary.index("HRESULT IDirect3DTexture8::LockRect"):
            boundary.index("HRESULT IDirect3DTexture8::UnlockRect")
        ]
        unlock_method = boundary[
            boundary.index("HRESULT IDirect3DTexture8::UnlockRect"):
            boundary.index("DWORD IDirect3DTexture8::GetPriority")
        ]

        self.assertIn("SurfaceLevels[level]->LockRect(locked, rectangle, flags)", lock_method)
        self.assertIn("SurfaceLocked[level] = true;", lock_method)
        self.assertIn("SurfaceLockFlags[level] = flags;", lock_method)
        self.assertIn("++LockedSurfaceCount;", lock_method)
        self.assertIn("TextureLocked = true;", lock_method)
        self.assertNotIn("|| TextureLocked ||", lock_method)
        self.assertIn("!SurfaceLocked[level]", unlock_method)
        self.assertIn("const DWORD flags = SurfaceLockFlags[level];", unlock_method)
        self.assertIn("SurfaceLocked[level] = false;", unlock_method)
        self.assertIn("SurfaceLockFlags[level] = 0U;", unlock_method)
        self.assertIn("TextureLocked = LockedSurfaceCount != 0U;", unlock_method)
        self.assertIn("(flags & D3DLOCK_READONLY) != 0U", unlock_method)
        self.assertIn("SurfaceLevels[level]->UnlockRect()", unlock_method)
        self.assertNotIn("Upload_Texture_Level_From_Surface(this, level)", unlock_method)

        surface_unlock = boundary[
            boundary.index("HRESULT IDirect3DSurface8::UnlockRect"):
            boundary.index("void IDirect3DSurface8::Set_Texture_Owner")
        ]
        owner_upload = boundary[
            boundary.index("HRESULT IDirect3DSurface8::Upload_Texture_Owner"):
            boundary.index("HRESULT IDirect3DDevice8::CopyRects")
        ]
        self.assertIn("return Upload_Texture_Owner();", surface_unlock)
        self.assertIn("Upload_Texture_Level_From_Surface(OwnerTexture, OwnerTextureLevel)", owner_upload)
        self.assertIn("RenegadeVitaRenderer::Record_Texture_Upload_Failure();", owner_upload)

    def test_copy_rects_keeps_original_render2d_surface_copy_live(self):
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )
        render_sentence = (ROOT / "staging/ww3d2/render2dsentence.cpp").read_text(
            encoding="utf-8"
        )
        method = boundary[
            boundary.index("HRESULT IDirect3DDevice8::CopyRects"):
            boundary.index("HRESULT D3DXLoadSurfaceFromSurface")
        ]

        self.assertIn("DX8Wrapper::_Copy_DX8_Rects", render_sentence)
        self.assertIn("curr_surface->Peek_D3D_Surface", render_sentence)
        self.assertIn("texture_surface->Peek_D3D_Surface", render_sentence)
        self.assertGreater(
            len(method.splitlines()),
            40,
            "CopyRects must not collapse back to a one-line invalid-call stub",
        )
        self.assertIn("source_description.Format != destination_description.Format", method)
        self.assertIn("Validate_Surface_Copy_Rect", method)
        self.assertIn("Validate_Surface_Destination_Rect", method)
        self.assertIn("Copy_Surface_Rect_Bytes", method)
        self.assertIn("destination->Upload_Texture_Owner()", method)
        self.assertIn("memmove(", boundary)

    def test_texture_surface_owner_is_attached_and_detached_at_lifetime_edges(self):
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )

        self.assertIn("surface->Set_Texture_Owner(texture, level);", boundary)
        self.assertIn("copy->Set_Texture_Owner(texture, level);", boundary)
        self.assertIn("texture->SurfaceLevels[level]->Set_Texture_Owner(NULL, 0U);", boundary)
        self.assertIn("OwnerTexture->SurfaceLevels[OwnerTextureLevel] != this", boundary)

    def test_d3dx_surface_copy_and_filter_boundary_is_available(self):
        header = (ROOT / "port/renderer/vita/D3dx8core.h").read_text(
            encoding="utf-8"
        )
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )
        load_method = boundary[
            boundary.index("HRESULT D3DXLoadSurfaceFromSurface"):
            boundary.index("HRESULT D3DXFilterTexture")
        ]
        filter_method = boundary[
            boundary.index("HRESULT D3DXFilterTexture"):
            boundary.index("HRESULT IDirect3DDevice8::SetTransform")
        ]

        for needle in (
            "D3DX_FILTER_NONE",
            "D3DX_FILTER_POINT",
            "D3DX_FILTER_LINEAR",
            "D3DX_FILTER_TRIANGLE",
            "D3DX_FILTER_BOX",
            "HRESULT D3DXLoadSurfaceFromSurface(IDirect3DSurface8 *destination,",
            "HRESULT D3DXFilterTexture(IDirect3DTexture8 *texture,",
        ):
            self.assertIn(needle, header)
        self.assertIn("destination_palette != NULL", load_method)
        self.assertIn("source_palette != NULL", load_method)
        self.assertIn("color_key != 0U", load_method)
        self.assertIn("Load_Surface_Rect_Filtered", load_method)
        self.assertIn("destination->Upload_Texture_Owner()", load_method)
        self.assertIn("D3DXLoadSurfaceFromSurface(", filter_method)
        self.assertIn("texture->SurfaceLevels[level - 1U]", filter_method)

    def test_dds_loaded_textures_retain_decoded_surface_levels(self):
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )
        method = boundary[
            boundary.index("IDirect3DTexture8 *Load_DDS_Texture"):
            boundary.index("IDirect3DTexture8 *Load_Targa_Texture")
        ]

        self.assertIn("texture->SourceFormat = WW3DFormat_To_D3DFormat(dds.Get_Format());", method)
        self.assertIn("Allocate_Texture_Surface_Levels(texture)", method)
        self.assertIn("new (std::nothrow) IDirect3DSurface8(", method)
        self.assertIn("width, height, D3DFMT_A8R8G8B8,", method)
        self.assertIn("RenegadeVitaTextureUpload::Store_RGBA_From_ARGB_At", method)
        self.assertNotIn("Store_RGBA_From_ARGB_Flipped(argb,", method)
        self.assertIn("if (rgba != NULL)", method)
        self.assertIn("bytes += level_bytes;", method)
        self.assertNotIn("std::vector<unsigned char> rgba(", method)
        self.assertIn("surface->Set_Texture_Owner(texture, level);", method)
        self.assertIn("texture->SurfaceLevels[level] = surface;", method)
        self.assertIn("Destroy_Texture_Surface_Levels(texture);", method)

    def test_archive_targa_textures_drop_cpu_copy_and_materialize_lazily(self):
        header = (ROOT / "port/renderer/vita/d3d8.h").read_text(encoding="utf-8")
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )
        self.assertIn("char *LazyTargaSource;", header)

        # Only the archive TGA loader opts out of the retained copy; every other
        # Create_Texture_From_Surface caller keeps the default (retain).
        create = boundary[
            boundary.index("IDirect3DTexture8 *Create_Texture_From_Surface("):
            boundary.index("IDirect3DTexture8 *Create_Checkerboard_Fallback()\n{")
        ]
        self.assertIn("bool retain_surface_copy = true)", create)
        self.assertLess(create.index("if (retain_surface_copy && !Attach_Texture_Surface_Copy("),
                        create.index("RenegadeVitaRenderer::Record_Texture_Upload("))
        self.assertIn(
            "return Create_Texture_From_Surface(surface, mip_level_count);", boundary
        )

        targa = boundary[
            boundary.index("IDirect3DTexture8 *Load_Targa_Texture"):
            boundary.index("int Get_Indexed_Material_UV_Source")
        ]
        self.assertIn("Create_Texture_From_Surface(surface,\n\t\tmip_level_count, lazy_source == NULL);", targa)
        self.assertIn("texture->LazyTargaSource = lazy_source;", targa)
        # The name is attached only to a real texture, never the shared fallback.
        self.assertLess(
            targa.index("if (texture != NULL && !texture->DiagnosticFallback)"),
            targa.index("texture->LazyTargaSource = lazy_source;"),
        )
        self.assertIn("delete [] lazy_source;", targa)

        materialize = boundary[
            boundary.index("bool Materialize_Lazy_Targa_Surface_Levels"):
            boundary.index("bool Materialize_Lazy_Texture_Surfaces")
        ]
        # Same original decode as the load path, validated against the upload.
        self.assertIn("DX8Wrapper::_Create_DX8_Surface(texture->LazyTargaSource)", materialize)
        self.assertIn("description.Width != texture->Width", materialize)
        self.assertIn("description.Height != texture->Height", materialize)
        self.assertIn("static_cast<D3DFORMAT>(texture->SourceFormat)", materialize)
        self.assertIn("surface->Set_Texture_Owner(texture, 0U);", materialize)
        self.assertIn("texture->SurfaceLevels[0] = surface;", materialize)
        self.assertIn("surface->Release();", materialize)

        for start, end in (
            ("HRESULT IDirect3DTexture8::GetSurfaceLevel", "HRESULT IDirect3DTexture8::LockRect"),
            ("HRESULT IDirect3DTexture8::LockRect", "HRESULT IDirect3DTexture8::UnlockRect"),
        ):
            method = boundary[boundary.index(start):boundary.index(end)]
            lazy = method.index("LazyTargaSource != NULL && !Materialize_Lazy_Targa_Surface_Levels(this)")
            self.assertLess(lazy, method.index("SurfaceLevels"))
        filter_method = boundary[
            boundary.index("HRESULT D3DXFilterTexture"):
            boundary.index("void RenegadeVita_Release_DX8_Bound_Textures")
        ]
        self.assertIn("!Materialize_Lazy_Texture_Surfaces(texture) || texture->SurfaceLevels == NULL", filter_method)

        release = boundary[
            boundary.index("ULONG IDirect3DBaseTexture8::Release()"):
            boundary.index("UINT IDirect3DTexture8::GetLevelCount()")
        ]
        self.assertIn("delete [] LazyTargaSource;", release)

    def test_direct_texture_uploads_invalidate_renderer_bind_cache(self):
        header = (ROOT / "port/renderer/vita/ww3d_vita_renderer.h").read_text(
            encoding="utf-8"
        )
        renderer = (ROOT / "port/renderer/vita/ww3d_vita_renderer.cpp").read_text(
            encoding="utf-8"
        )
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )

        self.assertIn("void Invalidate_Texture_State_Cache();", header)
        self.assertIn("void Invalidate_Texture_Upload(uint32_t texture);", header)
        invalidate_method = renderer[
            renderer.index("void Invalidate_Texture_Upload(uint32_t texture)"):
            renderer.index("bool Bind_Offscreen_Render_Target(")
        ]
        self.assertIn("memset(g_texture_stage_cache, 0, sizeof(g_texture_stage_cache));", invalidate_method)
        self.assertIn("Invalidate_Original_Shader_State_Cache();", invalidate_method)
        self.assertIn("Invalidate_Texture_Parameters(texture);", invalidate_method)
        self.assertIn("Invalidate_Texture_Upload(0U);", invalidate_method)
        binds = re.findall(r"glBindTexture\(GL_TEXTURE_2D, (\w+)\);\s*"
                           r"RenegadeVitaRenderer::Invalidate_Texture_Upload\((\w+)\);", boundary)
        self.assertEqual(len(binds), boundary.count("glBindTexture(GL_TEXTURE_2D,"))
        self.assertTrue(all(upload == bound for bound, upload in binds))

        for function_name in (
            "bool Upload_Texture_Level_From_Surface",
            "IDirect3DTexture8 *Create_Texture_From_Surface",
            "IDirect3DTexture8 *Create_Checkerboard_Fallback",
            "IDirect3DTexture8 *Load_DDS_Texture",
        ):
            function = boundary[
                boundary.index(function_name):
                boundary.index("glTexParameteri", boundary.index(function_name))
            ]
            self.assertIn("glBindTexture(GL_TEXTURE_2D,", function)
            self.assertIn("RenegadeVitaRenderer::Invalidate_Texture_Upload(", function)
            self.assertLess(
                function.index("glBindTexture(GL_TEXTURE_2D,"),
                function.index("RenegadeVitaRenderer::Invalidate_Texture_Upload("),
            )

    def test_lock_state_supports_original_multi_level_texture_loader_pattern(self):
        boundary = (ROOT / "port/renderer/vita/ww3d_dx8_boundary.cpp").read_text(
            encoding="utf-8"
        )
        texture_loader = (ROOT / "staging/ww3d2/textureloader.cpp").read_text(
            encoding="utf-8"
        )
        lock_method = boundary[
            boundary.index("HRESULT IDirect3DTexture8::LockRect"):
            boundary.index("HRESULT IDirect3DTexture8::UnlockRect")
        ]

        self.assertIn("for (level=0;level<sysmem_texture->GetLevelCount();++level)", texture_loader)
        self.assertIn("sysmem_texture->LockRect(", texture_loader)
        self.assertIn("SurfaceLocked[level]", lock_method)
        self.assertNotIn("TextureLocked ||", lock_method)

    def test_surface_wrapper_matches_original_attach_reference_ownership(self):
        surface_boundary = (ROOT / "port/renderer/vita/surface_boundary.cpp").read_text(
            encoding="utf-8"
        )
        constructor = surface_boundary[
            surface_boundary.index("SurfaceClass::SurfaceClass(IDirect3DSurface8 *surface)"):
            surface_boundary.index("SurfaceClass::~SurfaceClass")
        ]

        self.assertIn("D3DSurface->AddRef();", constructor)
        self.assertIn("Get_Description(description);", constructor)
        self.assertIn("SurfaceFormat = description.Format;", constructor)


if __name__ == "__main__":
    unittest.main()
