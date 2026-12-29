"""Compare WWLib table reloads against its original bucket chains."""
from pathlib import Path
import subprocess
import tempfile
import unittest

STAGE = Path(__file__).resolve().parents[1] / "staging"


class ReloadTests(unittest.TestCase):
    def test_reload_order_and_capacity(self):
        header = (STAGE / "wwlib/hashtemplate.h").read_text(encoding="latin-1")
        for path, name in (("wwtranslatedb/translatedb.cpp", "m_ObjectHash"),
                           ("combat/ccamera.cpp", "ProfileHash"),
                           ("ww3d2/animatedsoundmgr.cpp", "AnimationNameHash")):
            source = (STAGE / path).read_text(encoding="latin-1")
            self.assertRegex(source, name + r"\.Reset_For_Reload\s*\(\);")
        # Keep the actual table, iterator and filename hash. Count capacity
        # increases deterministically, independent of the host STL allocator.
        source = header.replace('#include "always.h"', FIXTURE).replace(
            '#include "wwstring.h"', '') + CHECKS
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "reload"
            subprocess.run(["g++", "-std=c++17", "-O2", "-fno-strict-aliasing",
                            "-fsanitize=address,undefined", "-no-pie",
                            "-fno-sanitize-recover=all", "-x", "c++", "-", "-o", exe],
                           input=source, text=True, check=True)
            subprocess.run([exe], check=True, timeout=20)


FIXTURE = r"""
#include <cassert>
#include <cstring>
#include <string>
#include <vector>
struct StringClass {
    std::string name;
    size_t capacity = 0;
    unsigned Get_Length() const { return name.size(); }
    const char *Peek_Buffer() const { return name.c_str(); }
    bool operator==(const StringClass &key) const { return name == key.name; }
    StringClass &operator=(const StringClass &key) {
        if (capacity < key.name.size()) capacity = key.name.size();
        name = key.name;
        return *this;
    }
};
"""


CHECKS = r"""
using Table = HashTemplateClass<StringClass, int *>;
using Iterator = HashTemplateIterator<StringClass, int *>;
static void compare(Table &a, Table &b) {
    Iterator i(a), j(b);
    for (; !i.Is_Done(); i.Next(), j.Next()) {
        assert(!j.Is_Done() && i.Peek_Key() == j.Peek_Key());
        assert(i.Peek_Value() == j.Peek_Value());
        assert(a.Get(i.Peek_Key()) == b.Get(j.Peek_Key()));
    }
    assert(j.Is_Done() && a.Get_Size() == b.Get_Size());
}
static size_t retained(Table &a) {
    size_t bytes = 0;
    for (unsigned i=0; i<a.Get_Size(); ++i) bytes += a.Get_Table()[i].Key.capacity;
    return bytes;
}
int main() {
    Table a, b;
    int values[600] = {};
    std::vector<StringClass> keys;
    for (int i=0; i<600; ++i) {
        // Some identical hash suffixes, some short keys and repeated names.
        keys.push_back({i % 7 == 0 ? std::to_string(i % 5) :
            std::string(i % 113, 'x') + std::to_string(i) + (i % 3 ? "same.mix" : ".mix")});
    }
    size_t stable=0, control=0;
    for (unsigned cycle=0; cycle<64; ++cycle) {
        a.Reset_For_Reload();
        b.Remove_All();
        if (cycle%2 == 0) a.Reset_For_Reload();
        compare(a,b);
        unsigned count = cycle < 48 ? 257 : (cycle%2 ? 600 : 13);
        for (unsigned k=0; k<count; ++k) {
            unsigned i = cycle < 48 ? k : count-1-k;
            a.Insert(keys[i], values+i);
            b.Insert(keys[i], values+i);
            assert(a.Get(keys[i]) == b.Get(keys[i]));
        }
        compare(a,b);
        if (cycle==1) { stable=retained(a); control=retained(b); }
        if (cycle>=2 && cycle<48) assert(stable==retained(a));
        if (cycle==47) assert(control<retained(b));
        for (Table *t : {&a,&b}) {
            t->Remove(keys[0],values);
            t->Remove(keys[1]);
            t->Set_Value(keys[2],values+1);
            t->Insert(keys[1],values+1);
        }
        compare(a,b);
    }
}
"""
