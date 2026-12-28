"""Check the host writer against the retail single-pointer microchunk width."""
from pathlib import Path
import re
import unittest

from tools.test_campaign_and_round_binding import run_cpp


class HostSaveTokens(unittest.TestCase):
    def test_path_action_microchunks_across_arm_and_host(self):
        path = Path(__file__).resolve().parents[1] / "staging/wwphys/Path.cpp"
        source = path.read_text("latin1")
        self.assertIn("RenegadePathAction::Encode(node)", source)
        self.assertIn("RenegadePathAction::Read(cload, node, ACTION_MECHANISM)", source)
        self.assertNotIn("LOAD_MICRO_CHUNK (cload, node)", source)
        run_cpp(r"""
#include "renegade_path_action_io.h"
#include <cassert>
#include <cstring>
#include <initializer_list>
struct Vec {
    float X, Y, Z;
    void Set(float x, float y, float z) { X=x; Y=y; Z=z; }
};
template<class Base> struct Node {
    enum Action : Base { None, Jump, Leap, Ladder, Mechanism };
    float time, next_time;
    bool tighten_spline;
    Action action_id;
    uint32_t mechanism_id;
    Vec dest_pos, pos;
};
struct Input {
    unsigned char data[46]{};
    unsigned length, available;
    unsigned Cur_Micro_Chunk_Length() const { return length; }
    unsigned Read(void *dest, unsigned size) {
        assert(size <= length);
        if (size > available) return 0;
        memcpy(dest, data, size);
        return size;
    }
};
template<class NodeType> void check() {
    using namespace RenegadePathAction;
    for (unsigned size : {40u, 44u}) {
        for (unsigned action=0; action<=4; ++action) for (unsigned flag : {0u, 1u}) {
            Input in{};
            in.length = in.available = size;
            // Deliberately nonzero legacy padding and distinct vector components.
            memset(in.data, 0x9a, size);
            float times[] = {2.5f, 3.75f}, points[] = {1,-2,3,4,-5,6};
            uint32_t id = 0x80025a65;
            memcpy(in.data, times, 8);
            in.data[8] = flag;
            if (size == 40) in.data[9] = action;
            else memcpy(in.data + 12, &action, 4);
            memcpy(in.data + size - 28, &id, 4);
            memcpy(in.data + size - 24, points, 24);
            NodeType node{};
            assert(Read(in,node,4));
            assert(node.time == 2.5f && node.next_time == 3.75f && node.tighten_spline == bool(flag));
            assert(unsigned(node.action_id) == action && node.mechanism_id == id);
            auto encoded = Encode(node);
            unsigned char expected[40]{};
            memcpy(expected,in.data,9);
            expected[9] = action;
            memcpy(expected+12,in.data+size-28,28);
            assert(memcmp(&encoded,expected,40) == 0);
            --in.available;
            assert(!Read(in,node,4));
            ++in.available;
            in.data[8] = 2;
            assert(!Read(in,node,4));
            in.data[8] = flag;
            in.data[size == 40 ? 9 : 13] = 5; // wide value must be checked before narrowing
            assert(!Read(in,node,4));
        }
    }
    for (unsigned size=0; size<=46; ++size) {
        Input in{};
        in.length = in.available = size;
        NodeType node{};
        assert(Read(in,node,4) == (size == 40 || size == 44));
    }
}
int main() { check<Node<uint8_t>>(); check<Node<uint32_t>>(); }
""")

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
