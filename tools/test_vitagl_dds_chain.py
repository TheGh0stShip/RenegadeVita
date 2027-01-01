"""Compile the actual native chain upload against pinned swizzle and GXM records."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def write_dds_sources(work, dx):
    dds = (ROOT / 'staging/ww3d2/ddsfile.cpp').read_text()
    parts = [dds[dds.index('WWINLINE static unsigned RGB565_To_ARGB8888'):
                 dds.index('\n}', dds.index('bool DDSFileClass::Get_4x4_Block(')) + 2]]
    for signature in ('unsigned Surface_Bytes_Per_Pixel(', 'UINT IDirect3DTexture8::GetLevelCount(',
                      'IDirect3DSurface8::IDirect3DSurface8(', 'IDirect3DSurface8::~IDirect3DSurface8(',
                      'ULONG IDirect3DSurface8::Release(', 'void IDirect3DSurface8::Set_Texture_Owner(',
                      'void Destroy_Texture_Surface_Levels(', 'bool Allocate_Texture_Surface_Levels(',
                      'bool DDS_Chain_Fits_Loaded_Data(DDSFileClass &dds, const char *filename)\n{',
                      'GLenum DDS_Native_Format(', 'unsigned Native_DXT_Level_Count(',
                      'IDirect3DSurface8 *Decode_DXT_Level_Surface(',
                      'bool Materialize_Lazy_DDS_Surface_Levels('):
        start = dx.index(signature)
        parts.append(dx[start:dx.index('\n}', start) + 2])
    bitmap = (ROOT / 'staging/ww3d2/bitmaphandler.h').read_text()
    (work / 'bitmap.inc').write_text(bitmap[bitmap.index('class BitmapHandlerClass'):
                                             bitmap.rindex('#endif')])
    header = (ROOT / 'staging/ww3d2/ddsfile.h').read_text()
    # Exclude only the IDirect3DSurface8 lock wrapper. Exercise its
    # underlying byte-surface implementation against a memory file.
    layout = [header[header.index('struct IDirect3DSurface8;'):
                     header.index('\n};', header.index('class DDSFileClass')) + 3],
              dds[dds.index('DDSFileClass::DDSFileClass('):
                  dds.index('void DDSFileClass::Copy_Level_To_Surface(unsigned level,')],
              dds[dds.index('void DDSFileClass::Copy_Level_To_Surface(\n'):
                  dds.index('\n}', dds.index('bool DDSFileClass::Get_4x4_Block(')) + 2]]
    (work / 'layout.inc').write_text('\n'.join(layout))
    (work / 'readback.inc').write_text('\n'.join(parts))
    # The loader must use the staged reader, not the two-level mock
    # used for the independent readback failure tests.
    def function(signature):
        start = dx.index(signature)
        return dx[start:dx.index('\n}', start) + 2]

    loader = [function(signature) for signature in (
        'uint32_t Mix_Texture_Checksum(', 'bool Texture_Format_Has_Alpha(',
        'bool Texture_Format_Is_Supported(', 'bool Bound_Linear_Upload_Succeeded(',
        'ULONG IDirect3DSurface8::AddRef(', 'HRESULT IDirect3DSurface8::GetDesc(',
        'HRESULT IDirect3DTexture8::GetLevelDesc(', 'HRESULT IDirect3DTexture8::GetSurfaceLevel(',
        'ULONG IDirect3DBaseTexture8::Release(', 'bool Upload_Retained_DDS_Chain(')]
    loader.append('namespace Loader { using Archive::DDSFileClass; using Archive::file_auto_ptr;')
    loader.extend(function(signature) for signature in (
        'bool DDS_Chain_Fits_Loaded_Data(DDSFileClass &dds, const char *filename)\n{',
        'unsigned Native_DXT_Level_Count(', 'IDirect3DSurface8 *Decode_DXT_Level_Surface(',
        'bool Materialize_Lazy_DDS_Surface_Levels(', 'bool DDS_Keep_Full_Detail(',
        'bool DDS_Opaque_DXT1_Chain(',
        'IDirect3DTexture8 *Load_DDS_Texture('))
    (work / 'dds-loader.inc').write_text('\n'.join(loader + ['}']))


class DDSChainTests(unittest.TestCase):
    def test_dxt3_readback_reopens_validates_and_rolls_back(self):
        vita = ROOT / 'port/renderer/vita'
        dx = (vita / 'ww3d_dx8_boundary.cpp').read_text()
        with tempfile.TemporaryDirectory(prefix='dds-readback-') as folder:
            work = Path(folder)
            write_dds_sources(work, dx)
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-fsanitize=address,undefined',
                            '-fno-sanitize-recover=all', '-no-pie', '-I', work, '-I', vita,
                            '-I', ROOT / 'port/compatibility/include',
                            ROOT / 'tools/host_dds_readback_test.cpp', '-o', work / 'test'], check=True)
            subprocess.run([work / 'test'], check=True)

    def test_native_chain_pixels_layout_and_failure(self):
        with tempfile.TemporaryDirectory(prefix='renegade-dds-chain-') as folder:
            p = Path(folder)
            subprocess.run(['tar', '-xzf', str(ROOT/'build/deps/vitagl-demo/source.tar.gz'),
                '--strip-components=1', '-C', folder], check=True)
            subprocess.run(['patch', '--batch', '--fuzz=0', '-p1', '-i', str(ROOT/
                'port/renderer/vita/dependency-patches/vitagl-dds-chain.patch')],
                cwd=p, check=True, capture_output=True)
            source = (p/'source/textures.c').read_text()
            (p/'dxt-chain-production.inc').write_text(source[source.index(
                'GLboolean vglRenegadeUploadDXTChain('):])
            swizzle = (p/'source/utils/texture_swizzler.cpp').read_text()
            a = swizzle.index('static inline uint32_t Part1By1(')
            b = swizzle.index('// Inverse of Part1By1', a)
            c = swizzle.index('template <uint32_t pixelSize, CopyPixel copyPixel>')
            d = swizzle.index('#pragma GCC diagnostic push', c)
            (p/'dxt-swizzle-reference.inc').write_text(swizzle[a:b]+swizzle[c:d])
            boundary = (ROOT/'port/renderer/vita/ww3d_dx8_boundary.cpp').read_text()
            start = boundary.index('static GLboolean Probed_Upload_DXT_Chain(')
            end = boundary.index('\n#endif', start)
            (p/'dds-upload-probe-production.inc').write_text(boundary[start:end])
            start = boundary.index('bool Upload_Retained_DDS_Chain(')
            # The next function is a linear upload check with its own GL mocks.
            end = boundary.index('\n}', start) + 2
            (p/'dds-surface-production.inc').write_text(boundary[start:end])
            subprocess.run(['g++', '-std=c++17', '-O1', '-g', '-Wall', '-Wextra', '-Werror',
                '-fsanitize=address,undefined', '-fno-omit-frame-pointer', '-I'+folder,
                str(ROOT/'tools/vitagl_dds_chain_test.cpp'), '-o', str(p/'test')], check=True)
            subprocess.run([str(p/'test')], check=True)


if __name__ == '__main__':
    unittest.main()
