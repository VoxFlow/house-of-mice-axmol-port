// House of Mice port: entity type table (the original's EntityRefData records).
// Generated data: core/generated/ref_table.inc, produced by Tools/port/gen_ref_table.py from the
// records the original builds in CDocument::BuildRefTable (0x347c8), dumped from the running oracle.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace hom {

struct Vec2Bits {
    uint32_t x, y;
};

struct RefData {
    // SpriteInfo
    std::string key;
    std::string sprite;
    int32_t has_shadow;
    int32_t frame_count;
    float frame_delay;
    // PhysicsInfo
    int32_t shape_type;  // 0 box from sprite rect, 1 circle, 2 polygon, 3 map boundary
    int32_t hp;
    int32_t is_sensor;
    int32_t destruct_bomb;
    float radius;
    float weight;  // used as fixture density; > 0 makes the body dynamic
    bool resizable;
    int32_t gen_fragments;
    std::vector<float> verts;  // x0, y0, x1, y1, ...
    // SFXInfo
    std::string sfx_ambient, sfx_collision, sfx_destroy;
    // ExtraInfo bytes (hex), empty if none
    std::string extra_hex;
};

const std::vector<RefData>& ref_table();       // in the original's std::map (key) order
const RefData* find_ref(const std::string& key);  // nullptr if unknown

float bits_to_float(uint32_t bits);

}  // namespace hom
