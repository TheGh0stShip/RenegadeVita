"""Exercise the real Targa decoder and DX8 surface entry point with in-memory files."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
VITA = ROOT / "port/renderer/vita"


def method(text, signature):
    start = text.index(signature)
    return text[start:text.index("\n}", start) + 2]


def section(text, start, end):
    begin = text.index(start)
    return text[begin:text.index(end, begin)]


class TargaSurfaceTests(unittest.TestCase):
    def test_real_decoder_and_upload(self):
        tga = (ROOT / "staging/wwlib/TARGA.CPP").read_text("latin1")
        fmt = (ROOT / "staging/ww3d2/ww3dformat.cpp").read_text("latin1")
        dx = (VITA / "ww3d_dx8_boundary.cpp").read_text()
        decoder = (section(tga, "Targa::Targa(void)", "void Targa::Close(void)") +
                   section(tga, "long Targa::Load(", "long Targa::Save(") +
                   section(tga, "void Targa::XFlip(void)", "long Targa::EncodeImage()") +
                   section(tga, "void Targa::InvertImage(void)", "void Targa::Clear_File(void)"))
        boundary = "\n".join([
            method(fmt, "void Get_WW3D_Format(WW3DFormat& src_format,"),
            method(dx, "uint32_t Mix_Texture_Checksum("),
            method(dx, "bool Convert_Surface_Pixel_To_RGBA("),
            method(dx, "uint32_t Expand_A1R5G5B5_Row("),
            method(dx, "IDirect3DSurface8 *DX8Wrapper::_Create_DX8_Surface(const char *filename)"),
        ])
        create = section(dx, "IDirect3DTexture8 *Create_Texture_From_Surface(",
                         "IDirect3DTexture8 *Create_Checkerboard_Fallback()\n{")
        self.assertIn("checksum = Expand_A1R5G5B5_Row(source_row, description.Width,", create)
        with tempfile.TemporaryDirectory(prefix="targa-surface-") as folder:
            work = Path(folder)
            (work / "decoder.inc").write_text(decoder, "latin1")
            (work / "boundary.inc").write_text(boundary)
            exe = work / "test"
            for flags in (("-O1", "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie"),
                          ("-O3",)):
                subprocess.run(["c++", "-std=c++17", "-DRENEGADE_VITA_PORT=1", *flags,
                                "-I", work, "-I", VITA, "-I", ROOT / "port/compatibility/include",
                                ROOT / "tools/host_targa_surface_test.cpp", "-o", exe], check=True)
                run = subprocess.run([exe] + (["time"] if flags == ("-O3",) else []),
                                     capture_output=True, text=True, timeout=45)
                self.assertEqual(run.returncode, 0, run.stdout + run.stderr)
                self.assertIn("Targa PASS", run.stdout)
                print(run.stdout, end="")


if __name__ == "__main__":
    unittest.main()
