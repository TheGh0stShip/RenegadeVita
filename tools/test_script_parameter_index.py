"""Exercise the production named-field lookup against Westwood's parser."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def provider_body(path):
    text = path.read_text(encoding="latin-1")
    signature = "int ScriptImpClass::Get_Parameter_Index(const char* parameterName)"
    start = text.index("{", text.index(signature))
    body = text[start:text.index("\n}", start) + 2]
    return body.replace("mFactory->GetParamDescription()", "description")


class ScriptParameterIndexTests(unittest.TestCase):
    def test_original_field_number_and_truncation(self):
        original = provider_body(ROOT / "upstream/CnC_Renegade/Code/Scripts/scripts.cpp")
        active = provider_body(ROOT / "staging/scripts/scripts.cpp")
        self.assertIn("Renegade_Parameter_Index(", active)
        with tempfile.TemporaryDirectory() as folder:
            source = Path(folder) / "lookup.cpp"
            source.write_text(HARNESS.replace("REFERENCE_BODY", original).replace("ACTIVE_BODY", active))
            exe = Path(folder) / "lookup"
            subprocess.run(["c++", "-std=c++17", "-O1", "-g", "-Wall", "-Wextra",
                            "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                            "-I", str(ROOT / "port/compatibility/include"),
                            "-I", str(ROOT / "staging/scripts"), str(source),
                            str(ROOT / "staging/scripts/strtrim.cpp"), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True, timeout=60)


HARNESS = r"""
#include "renegade_script_parameter_index.h"
#include "strtrim.h"
#include <cassert>
#include <random>
#include <string>
#define stricmp strcasecmp
static int reference(const char *description, const char *parameterName) REFERENCE_BODY
static int active(const char *description, const char *parameterName) ACTIVE_BODY

static void compare(std::string fields, std::string key) {
    auto original = fields;
    assert(reference(fields.c_str(), key.c_str()) == active(fields.c_str(), key.c_str()));
    assert(fields == original);
}

int main() {
    const char *mixed = " x1=1:int, \tX  \r:float,empty=,X=other,Display Name:string,";
    assert(active(mixed, "x") == 1);
    assert(active(mixed, "Display Name") == 4);
    assert(active(mixed, " x") == -1);
    assert(active(mixed, "") == -1);
    assert(active("a,,b", "") == 1);
    assert(active("one=two:three, four\nfive:int", "four") == 1);
    assert(active("", "") == -1);
    for (int n = 490; n < 517; ++n) {
        std::string fields = std::string(n, 'a') + ",Second:float,Third:int";
        for (auto key : {"", "Sec", "Second", "third", "Second:float"}) compare(fields, key);
        compare(fields, std::string(n, 'a'));
        compare(fields, std::string(511, 'A'));
    }
    std::mt19937 gen(1955);
    const std::string alphabet = ",=:\n  \t\r\v\fabcABC013.";
    for (int i = 0; i < 8192; ++i) {
        std::string fields;
        for (int n = gen() % 850; n > 0; --n) fields += alphabet[gen() % alphabet.size()];
        compare(fields, fields.substr(0, gen() % 17));
        compare(fields, i % 2 ? "a" : "absent");
    }
}
"""

if __name__ == "__main__":
    unittest.main()
