"""Run the platform registry through its public API and force a page failure."""
from pathlib import Path
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

DRIVER = r"""
#include "registry.h"
#include "renegade_mission_ranks.h"
#include "renegade_movie_unlocks.h"
#include "renegade_quicksave_slot.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#undef NDEBUG
#include <cassert>

bool Renegade_Replace_File(const char *, const char *) { abort(); }
static bool deny;
static int live, attempts;
static void *reserve_page(size_t bytes) {
    ++attempts;
    if (deny) return nullptr;
    void *page = malloc(bytes);
    assert(page);
    ++live;
    return page;
}
static void return_page(void *page) {
    assert(page && live > 0);
    --live;
    free(page);
}
#define malloc reserve_page
#define free return_page
#include "renegade_registry.cpp"
#undef malloc
#undef free

int main() {
    static_assert(sizeof(g_registry) <= 16 * 1024, "empty keys must not reserve payloads");
    RegistryClass missing("options", false);
    assert(!missing.Is_Valid());
    RegistryClass key("options"), second("options", false);
    assert(key.Is_Valid() && second.Is_Valid());
    assert(second.Get_Int("missing", -1) == -1 && attempts == 0);
    char name[32], text[520];
    for (int i = 0; i < 8; ++i) {
        sprintf(name, "item%d", i);
        key.Set_Int(name, 200 + i);
    }
    assert(live == 1);
    deny = true;
    assert(!key.Set_String_Checked("extra", "no space"));
    assert(attempts == 2 && g_registry[0].value_count == 8);
    second.Set_Int("item0", 101);
    assert(key.Get_Int("item0", -1) == 101 && attempts == 2);
    deny = false;
    assert(second.Set_String_Checked("extra", "moved") && live == 2);
    key.Delete_Value("item1");
    assert(live == 1 && second.Get_Int("item1", -1) == -1);
    assert(!strcmp(second.Get_String("extra", text, sizeof(text), ""), "moved"));

    unsigned char payload[520], copy[520];
    memset(payload, 'A', sizeof(payload));
    key.Set_Bin("extra", payload, sizeof(payload));
    assert(second.Get_Bin_Size("extra") == 512);
    second.Get_Bin("extra", copy, sizeof(copy));
    assert(!memcmp(payload, copy, 512) && copy[512] == 0 && copy[519] == 0);
    assert(strlen(key.Get_String("extra", text, sizeof(text), "")) == 512);
    RegistryClass::Set_Read_Only(true);
    assert(!key.Set_String_Checked("extra", "overwrite"));
    key.Delete_Value("extra");
    key.Deleta_All_Values();
    assert(live == 1 && key.Get_Bin_Size("extra") == 512);
    RegistryClass::Set_Read_Only(false);
    key.Set_Float("extra", 1.25f);
    assert(key.Get_Float("extra", 0) == 1.25f && key.Get_Bin_Size("extra") == 0);
    key.Set_Bin("extra", payload, 1);
    key.Set_Int("extra", -13);
    assert(key.Get_Int("extra", 0) == -13 && key.Get_Bin_Size("extra") == 0);
    key.Set_Bin("extra", payload, 4);
    key.Set_String("extra", text);
    assert(key.Get_Bin_Size("extra") == 0);
    assert(strlen(second.Get_String("extra", text, sizeof(text), "")) == 511);
    second.Deleta_All_Values();
    assert(live == 0 && key.Get_Int("item0", -1) == -1);

    for (int pass = 0; pass < 2; ++pass) {
        for (int k = 0; k < 64; ++k) {
            if (k) sprintf(name, "key%d", k);
            RegistryClass handle(k ? name : "options", pass == 0);
            assert(handle.Is_Valid());
            for (int i = 0; i < 128; ++i) {
                sprintf(name, "value%d", i);
                if (!pass) handle.Set_Int(name, k * 128 + i);
                assert(handle.Get_Int(name, -1) == k * 128 + i);
            }
            assert(!handle.Set_String_Checked("overflow", "no"));
            if (pass) handle.Deleta_All_Values();
        }
        assert(live == (pass ? 0 : 1024));
        assert(!RegistryClass("overflow").Is_Valid());
    }
}
"""


class RegistryStorage(unittest.TestCase):
    def test_paging_and_value_lifetime(self):
        with tempfile.TemporaryDirectory(prefix="registry-pages-") as temp:
            source = Path(temp) / "test.cpp"
            source.write_text(DRIVER)
            exe = Path(temp) / "test"
            includes = ["port/compatibility/include", "port/platform", "port/filesystem",
                        "staging/wwlib", "staging/wwmath", "staging/wwdebug",
                        "upstream/CnC_Renegade/Code/wwdebug", "upstream/CnC_Renegade/Code/wwlib",
                        "upstream/CnC_Renegade/Code/WWMath"]
            subprocess.run([
                "g++", "-std=c++17", "-O1", "-g", "-DNDEBUG=1", "-D_UNIX=1",
                "-DRENEGADE_HOST_ABI_TEST=1", "-DRENEGADE_VITA_PORT=1",
                "-include", "msvc_compat.h", "-Wno-write-strings",
                "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-no-pie",
                "-ffunction-sections", "-fdata-sections", "-Wl,--gc-sections",
                *["-I" + str(ROOT / path) for path in includes],
                str(source), "-o", str(exe),
            ], check=True, timeout=90)
            subprocess.run([str(exe)], check=True, timeout=15)


if __name__ == "__main__":
    unittest.main()
