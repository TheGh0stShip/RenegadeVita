"""Check the host writer against the retail single-pointer microchunk width."""
from pathlib import Path
import re
import unittest

from tools.test_campaign_and_round_binding import run_cpp


class HostSaveTokens(unittest.TestCase):
    def test_model_checksum_has_a_fixed_width_and_accepts_old_host_saves(self):
        root = Path(__file__).resolve().parents[1] / "staging"
        source = (root / "combat/bullet.cpp").read_text("latin1")
        io = (root / "wwlib/chunkio.h").read_text("latin1")
        writer = io.index("template<class T> inline void RV_Write_Micro_Chunk_Value")
        field = re.search(r"(?m)^\s*(\w+)\s+ModelNameCRC;", source)[1]
        write = next(line for line in source.splitlines() if "WRITE_MICRO_CHUNK( csave, MICROCHUNKID_MODEL_NAME_CRC," in line)
        start = source.index("#define READ_REQUIRED_BULLET_VALUE")
        macro = source[start:source.index("\n\t\t\t\t\t\tREAD_REQUIRED_BULLET_VALUE(", start)]
        read = source[source.index("\n", source.index("READ_REQUIRED_BULLET_VALUE(MICROCHUNKID_TRACKING_ERROR,", start)):
                      source.index("#undef READ_REQUIRED_BULLET_VALUE", start)]
        run_cpp(r"""
#include <cassert>
#include <cstdint>
#include <cstring>
#include <initializer_list>
using uint32 = uint32_t;
constexpr unsigned MICROCHUNKID_MODEL_NAME_CRC = 8;
struct ChunkSaveClass {
    uint32 value = 0;
    void Begin_Micro_Chunk(int id) { assert(id == 8); }
    void End_Micro_Chunk() {}
    void Write(const void *p, unsigned size) {
        assert(size == 4);
        memcpy(&value, p, 4);
    }
};
struct ChunkLoadClass {
    uint32 words[2];
    unsigned length, available;
    unsigned Cur_Micro_Chunk_Length() { return length; }
    unsigned Read(void *p, unsigned size) {
        assert(size <= sizeof(words));
        if (available < size) return 0;
        memcpy(p, words, size);
        return size;
    }
};
uint32 RV_Save_Pointer_Token(const void *);
""" + io[writer:io.index("#else", writer)] + "\n" + field + r""" ModelNameCRC;
bool load(ChunkLoadClass cload, uint32 loaded_values=0x7f) {
    bool loaded = true;
    switch (MICROCHUNKID_MODEL_NAME_CRC) {
""" + macro + "\n" + read + r"""
    }
    return loaded && loaded_values == 0xff;
}
int main() {
    for (uint32 value : {0u, 0x82aa56b4u, 0xffffffffu}) {
        ModelNameCRC = value;
        ChunkSaveClass csave;
""" + write + r"""
        assert(csave.value == value);
        for (unsigned n=0; n<=10; ++n) {
            ModelNameCRC = 19;
            const bool valid = n == 4 || n == 8;
            assert(load({{value,0},n,n}) == valid);
            assert(ModelNameCRC == (valid ? value : 19));
            if (n) assert(!load({{value,0},n,n-1}));
            assert(!load({{value,0},n,n},0xff));
        }
        assert(!load({{value,1},8,8}));
        assert(!load({{value,0xffffffffu},8,8}));
    }
}
""")

    def test_short_arm_enums_and_strict_non_enum_reads(self):
        source = (Path(__file__).resolve().parents[1] / 'staging/wwlib/chunkio.h').read_text('latin1')
        start = source.index('template<class T> inline void RV_Read_Micro_Chunk_Value')
        reader = source[start:source.index('// PC and Vita store long', start)]
        run_cpp(r"""
#include <cassert>
#include <cstdint>
#include <cstring>
struct ChunkLoadClass {
    uint32_t data, width, available;
    unsigned Cur_Micro_Chunk_Length() { return width; }
    unsigned Read(void *p, unsigned n) {
        if (n > width || n > available) return 0;
        memcpy(p, &data, n);
        return n;
    }
};
""" + reader + r"""
enum Signed : int32_t { Negative = -1, Zero = 0 };
enum Unsigned : uint32_t { High = 65535 };
int main() {
    for (unsigned width = 1; width <= 4; ++width) {
        ChunkLoadClass input{0xffffffffu, width, width};
        Signed s = Zero;
        Unsigned u = High;
        RV_Read_Micro_Chunk_Value(input, s);
        RV_Read_Micro_Chunk_Value(input, u);
        assert(s == (width == 3 ? Zero : Negative));
        assert(u == (width == 1 ? 255u : width == 4 ? 0xffffffffu : 65535u));
        uint32_t scalar = 7;
        RV_Read_Micro_Chunk_Value(input, scalar);
        assert(scalar == (width == 4 ? 0xffffffffu : 7u));
        input.available = 0;
        s = Zero;
        RV_Read_Micro_Chunk_Value(input, s);
        assert(s == Zero);
    }
}
""")

    def test_pointer_identity_and_non_pointer_width(self):
        source = (Path(__file__).resolve().parents[1] / 'staging/wwlib/chunkio.h').read_text('latin1')
        begin = source.index('template<class T> inline void RV_Write_Micro_Chunk_Value')
        writer = source[begin:source.index('#else', begin)]
        run_cpp(r"""
#include <cassert>
#include <cstdint>
#include <cstring>
using uint32 = uint32_t;
struct ChunkSaveClass {
    unsigned char bytes[64]{};
    unsigned used=0;
    void Begin_Micro_Chunk(int) {used=0;}
    void End_Micro_Chunk() {}
    void Write(const void *p,unsigned size) {
        assert(used+size<=sizeof(bytes));
        memcpy(bytes+used,p,size);
        used+=size;
    }
    uint32 word(int index=0) {
        uint32 result;
        memcpy(&result,bytes+4*index,4);
        return result;
    }
};
uint32 RV_Save_Pointer_Token(const void *value) {
    return static_cast<uint32>(reinterpret_cast<uintptr_t>(value));
}
""" + writer + r"""
int main(){
    ChunkSaveClass out;
    int item=1;
    int *ptr=&item;
    void *observer=ptr;
    const int *constant=ptr;
    const uint32 expected=static_cast<uint32>(reinterpret_cast<uintptr_t>(ptr));
    WRITE_MICRO_CHUNK(out,1,ptr);
    assert(out.used==4 && out.word()==expected);
    WRITE_MICRO_CHUNK(out,2,observer);
    assert(out.used==4 && out.word()==expected);
    WRITE_MICRO_CHUNK(out,3,constant);
    assert(out.used==4 && out.word()==expected);
    int *seats[3]={nullptr,ptr,nullptr};
    out.used=0;
    for(auto seat:seats) RV_Write_Micro_Chunk_Value(out,seat);
    assert(out.used==12 && out.word()==0 && out.word(1)==expected && out.word(2)==0);
    uint64_t numeric=0xFEDCBA9876543210ULL;
    WRITE_MICRO_CHUNK(out,4,numeric);
    assert(out.used==8 && !memcmp(out.bytes,&numeric,8));
    float coordinates[3]={1,2,3};
    WRITE_MICRO_CHUNK(out,5,coordinates);
    assert(out.used==12 && !memcmp(out.bytes,coordinates,12));
}
""")

    def test_host_load_macro_uses_width_aware_reader_and_writer_registry_resets(self):
        root = Path(__file__).resolve().parents[1]
        header = (root / 'staging/wwlib/chunkio.h').read_text('latin1')
        implementation = (root / 'staging/wwlib/chunkio.cpp').read_text('latin1')
        self.assertIn('RV_Read_Micro_Chunk_Value(cload, var);', header)
        self.assertIn('RV_Save_Pointer_Token(value)', header)
        self.assertIn('RVHostSavePointerTokens.find(address)', implementation)
        constructor = implementation[implementation.index('ChunkSaveClass::ChunkSaveClass(FileClass'):]
        constructor = constructor[:constructor.index('bool ChunkSaveClass::Begin_Chunk')]
        self.assertIn('RV_Reset_Host_Save_Pointer_Tokens();', constructor)
