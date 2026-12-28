#pragma once

#include <cstddef>
#include <cstdint>

// PathClass used to write the whole PATH_NODE. Vita's one-byte ACTION_ID
// and the host's four-byte enum put the mechanism and both vectors at
// different offsets. Keep the existing Vita representation on both writers.
// Both targets store 32-bit floats and integers in little-endian order.
namespace RenegadePathAction {
struct Motion {
    uint32_t mechanism;
    float destination[3];
    float position[3];
};

struct Record {
    float time, next_time;
    uint8_t tighten, action;
    uint8_t padding[2];
    Motion motion;
};

struct WideRecord {
    float time, next_time;
    uint8_t tighten;
    uint8_t padding[3];
    uint32_t action;
    Motion motion;
};

static_assert(sizeof(Motion) == 28 && sizeof(float) == 4, "Path motion layout");
static_assert(sizeof(Record) == 40 && offsetof(Record, action) == 9 &&
              offsetof(Record, motion) == 12, "Vita path action layout");
static_assert(sizeof(WideRecord) == 44 && offsetof(WideRecord, action) == 12 &&
              offsetof(WideRecord, motion) == 16, "Legacy path action layout");

template<class Node>
Record Encode(const Node &node)
{
    return {node.time, node.next_time, static_cast<uint8_t>(node.tighten_spline),
            static_cast<uint8_t>(node.action_id), {0, 0},
            {node.mechanism_id, {node.dest_pos.X, node.dest_pos.Y, node.dest_pos.Z},
                                {node.pos.X, node.pos.Y, node.pos.Z}}};
}

template<class Reader, class Node>
bool Read(Reader &input, Node &node, uint32_t last_action)
{
    Record value;
    const auto length = input.Cur_Micro_Chunk_Length();
    if (length == sizeof(Record)) {
        if (input.Read(&value, sizeof(value)) != sizeof(value)) return false;
    } else if (length == sizeof(WideRecord)) {
        WideRecord wide;
        if (input.Read(&wide, sizeof(wide)) != sizeof(wide) || wide.action > last_action)
            return false;
        value = {wide.time, wide.next_time, wide.tighten,
                 static_cast<uint8_t>(wide.action), {0, 0}, wide.motion};
    } else {
        return false;
    }
    // Legacy padding is unspecified. Never interpret it as part of the enum.
    if (value.tighten > 1 || value.action > last_action) return false;
    node.time = value.time;
    node.next_time = value.next_time;
    node.tighten_spline = value.tighten != 0;
    node.action_id = static_cast<decltype(node.action_id)>(value.action);
    node.mechanism_id = value.motion.mechanism;
    const float *dest = value.motion.destination;
    const float *pos = value.motion.position;
    node.dest_pos.Set(dest[0], dest[1], dest[2]);
    node.pos.Set(pos[0], pos[1], pos[2]);
    return true;
}
} // namespace RenegadePathAction
