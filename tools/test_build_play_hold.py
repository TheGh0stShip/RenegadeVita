"""Verify the canonical build cannot accidentally enter fresh gameplay loops."""
from pathlib import Path
import os
import subprocess
import unittest
from tools.check_m00_host_log import validate

ROOT = Path(__file__).resolve().parents[1]


class BuildPlayHoldTests(unittest.TestCase):
    def test_m00_evidence_requires_both_probes_from_one_generation(self):
        def pair(legacy):
            rows = []
            for resets in ([1, 2] if legacy else [1, 4]):
                rows.extend(["runtime.checks=45" if legacy else "runtime.checks=46",
                             "runtime.failures=0", "world.render.geometry_checksum=" +
                             ("34FFAD42" if legacy else "2E5183CE")])
                if not legacy:
                    rows.append("world.render.mesh_name_checksum=E4403A07")
                rows.extend([f"world.default_render_target_resets={resets}",
                             "A3.0 original M00 world runtime: PASS"])
            return rows

        old, new = pair(True), pair(False)
        self.assertEqual(validate(new), "current")
        self.assertTrue(validate(old, retained=True).startswith("historical"))
        with self.assertRaises(ValueError):
            validate(old)
        for malformed in (new[:6], old[:5] + new[6:], new + old,
                          [s.replace("E4403A07", "74CFFA6B") for s in new],
                          [s.replace("resets=4", "resets=2") for s in new]):
            with self.assertRaises(ValueError):
                validate(malformed, retained=True)

    def test_actual_script_stops_before_any_build_when_no_retained_log_is_selected(self):
        result = subprocess.run(['bash', str(ROOT / 'tools/build.sh')], cwd=ROOT,
                                env={**os.environ, 'RENEGADE_REUSE_HOST_VALIDATION_LOG': ''},
                                capture_output=True, text=True)
        self.assertEqual(result.returncode, 12)
        self.assertIn('gameplay validation is held', result.stderr)
        self.assertNotIn('Verifying the pinned', result.stdout)

    def test_only_explicit_nonfresh_mode_can_pass_the_early_guard(self):
        source = (ROOT / 'tools/build.sh').read_text()
        guard = source.split('# BEGIN_RETAIL_CONTENT_PLAY_HOLD\n')[1].split('# END_RETAIL_CONTENT_PLAY_HOLD')[0]
        # Exercise the production guard in isolation: never run a full build
        # or gameplay harness for the retained-log branch of this fixture.
        for log, expected in [('', 12), ('/fixture/retained.log', 0)]:
            result = subprocess.run(['bash', '-c', guard],
                                    env={**os.environ, 'RENEGADE_REUSE_HOST_VALIDATION_LOG': log},
                                    capture_output=True, text=True)
            self.assertEqual(result.returncode, expected)


if __name__ == '__main__':
    unittest.main()
