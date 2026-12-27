"""The recorded draw inputs of the retail models are the census of today."""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
RETAIL = Path(os.environ.get('RENEGADE_RETAIL_ROOT', ROOT / 'retail-pc')) / 'Data'
DRAWS = ROOT / 'tools/ffp_program_draws/retail-models.txt'


class FfpProgramCensusTests(unittest.TestCase):
    @unittest.skipUnless((RETAIL / 'always.dat').is_file(), 'retail data unavailable')
    def test_census_of_every_archive_equals_the_recorded_inputs(self):
        archives = sorted(path for path in RETAIL.iterdir()
                          if path.suffix.lower() in ('.mix', '.dat', '.dbs'))
        self.assertGreater(len(archives), 20)
        with tempfile.TemporaryDirectory(prefix='renegade-census-') as folder:
            output = Path(folder) / 'draws.txt'
            subprocess.run([sys.executable, str(ROOT / 'tools/census_ffp_programs.py'),
                            *map(str, archives), '--output', str(output)],
                           check=True, capture_output=True, text=True, timeout=900)
            self.assertEqual(output.read_text(), DRAWS.read_text())


if __name__ == '__main__':
    unittest.main()
