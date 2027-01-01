"""Compare production per-pass material reuse with its uncached evaluator."""
from pathlib import Path
import os
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


class MaterialCacheTests(unittest.TestCase):
    def test_production_material_equivalence(self):
        source = (ROOT / 'port/renderer/vita/ww3d_vita_renderer.cpp').read_text()
        def section(start, end):
            offset = source.index(start)
            return source[offset:source.index(end, offset)]
        with tempfile.TemporaryDirectory(prefix='renegade-material-') as temporary:
            directory = Path(temporary)
            (directory / 'material-production.inc').write_text('\n'.join([
                '#include "normal_transform.h"\nusing RenegadeVitaRenderer::Transform_Normal_Inverse_Transpose;',
                section('DWORD Texture_Coordinate_Mode(', 'const Vector2 *Resolve_UV_Array_For_Texture_State('),
                section('Vector3 Normalize_Or_Default(', 'void Begin_Texture_Coordinate_Primitive(')
                .replace('const Vector3 &normal)\n{\n\tfloat world[9];',
                         'const Vector3 &normal)\n{\n\t++world_normal_calls;\n\tfloat world[9];'),
                section('bool Emit_Original_Texture_Coordinate(', 'const float *Select_Indexed_UV_Array('),
                section('float Clamp01(', 'void Log_System_Memory(').replace('#if defined(__vita__)\n', '', 1)]))
            command = ['g++', '-std=c++17', '-O2', '-Wall', '-Wextra', '-Werror',
                       '-I' + temporary, '-I' + str(ROOT / 'port/renderer/vita'),
                       str(ROOT / 'tools/vita_material_cache_test.cpp'),
                       '-o', str(directory / 'material')]
            if os.environ.get('RENEGADE_MATERIAL_SANITIZE') == '1':
                command[2:3] = ['-O1', '-g', '-fsanitize=address,undefined',
                                '-fno-omit-frame-pointer']
            subprocess.run(command, check=True)
            result = subprocess.run([str(directory / 'material')], check=True,
                                    capture_output=True, text=True)
            self.assertIn('material equivalence PASS', result.stdout)
            print(result.stdout, end='')


if __name__ == '__main__':
    unittest.main()
