#include "hom/ref_table.h"

#include <cstring>

namespace hom {

float bits_to_float(uint32_t bits) {
    float f;
    std::memcpy(&f, &bits, sizeof f);
    return f;
}

namespace {

std::vector<float> verts_from_bits(std::initializer_list<Vec2Bits> v) {
    std::vector<float> out;
    for (const auto& p : v) {
        out.push_back(bits_to_float(p.x));
        out.push_back(bits_to_float(p.y));
    }
    return out;
}

std::vector<RefData> build() {
    std::vector<RefData> t;
#define HOM_VERTS(...) std::initializer_list<Vec2Bits>{__VA_ARGS__}
#define HOM_REF(p_key, p_spr, p_shadow, p_frames, p_delay, p_shape, p_hp, p_sensor, p_destruct, p_radius, p_weight, p_resizable, p_frags, p_vcount, p_verts, p_amb, p_col, p_des, p_extra)                                                           \
    {                                                                                                          \
        RefData r;                                                                                             \
        r.key = p_key;                                                                                           \
        r.sprite = p_spr;                                                                                        \
        r.has_shadow = p_shadow;                                                                                 \
        r.frame_count = p_frames;                                                                                \
        r.frame_delay = bits_to_float(p_delay);                                                                  \
        r.shape_type = p_shape;                                                                                  \
        r.hp = p_hp;                                                                                             \
        r.is_sensor = p_sensor;                                                                                  \
        r.destruct_bomb = p_destruct;                                                                            \
        r.radius = bits_to_float(p_radius);                                                                      \
        r.weight = bits_to_float(p_weight);                                                                      \
        r.resizable = (p_resizable) != 0;                                                                        \
        r.gen_fragments = p_frags;                                                                               \
        r.verts = verts_from_bits(p_verts);                                                                      \
        if (r.verts.size() != 2u * (p_vcount)) return {};                                                        \
        r.sfx_ambient = p_amb;                                                                                   \
        r.sfx_collision = p_col;                                                                                 \
        r.sfx_destroy = p_des;                                                                                   \
        const char* e = p_extra;                                                                                 \
        r.extra_hex = e ? e : "";                                                                              \
        t.push_back(std::move(r));                                                                             \
    }
#include "../generated/ref_table.inc"
#undef HOM_REF
#undef HOM_VERTS
    return t;
}

}  // namespace

const std::vector<RefData>& ref_table() {
    static const std::vector<RefData> table = build();
    return table;
}

const RefData* find_ref(const std::string& key) {
    for (const auto& r : ref_table())
        if (r.key == key) return &r;
    return nullptr;
}

}  // namespace hom
