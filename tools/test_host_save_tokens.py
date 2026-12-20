"""Check the host writer against the retail single-pointer microchunk width."""
from pathlib import Path
import unittest

from tools.test_campaign_and_round_binding import run_cpp


class HostSaveTokens(unittest.TestCase):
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
