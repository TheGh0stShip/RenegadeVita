"""Static lights, a number for the log, are counted with the other objects, not every frame."""
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class StaticLightCensusTests(unittest.TestCase):
    def test_static_lights_are_counted_with_the_other_objects(self):
        source = (ROOT / "port/platform/a31_gameplay_boundary.cpp").read_text(encoding="latin-1")
        census = source[source.index("census_age == 0U) {"):]
        census = census[:census.index("census_age = (census_age + 1U)")]
        self.assertIn("census_lights = static_cast<uint32_t>(scene->Get_Static_Light_Count());", census)
        after = source[source.index("trace.static_light_count ="):].split(";", 1)[0]
        self.assertIn("RENEGADE_SAVE_LIGHT_CENSUS) ? census_lights :", after)


if __name__ == "__main__":
    unittest.main()
