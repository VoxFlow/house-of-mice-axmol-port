#include "hom/sprite_sizes.h"

#include <cstring>

namespace hom {

namespace {
struct SpriteSize {
    const char* frame;
    int w, h, rw, rh, rotated;
};
const SpriteSize kSizes[] = {
#define HOM_SPRITE(p_frame, p_w, p_h, p_rw, p_rh, p_rot, p_atlas, p_digest) {p_frame, p_w, p_h, p_rw, p_rh, p_rot},
#include "../generated/sprite_sizes.inc"
#undef HOM_SPRITE
};
}  // namespace

std::string entity_frame_name(const std::string& sprite, int frame_count) {
    return sprite + (frame_count == 1 ? ".png" : "0001.png");
}

bool find_sprite_size(const std::string& frame, float* w, float* h) {
    for (const auto& s : kSizes) {
        if (frame == s.frame) {
            *w = static_cast<float>(s.w);
            *h = static_cast<float>(s.h);
            return true;
        }
    }
    return false;
}

bool find_sprite_rect(const std::string& frame, float* w, float* h, bool* rotated) {
    for (const auto& s : kSizes) {
        if (frame == s.frame) {
            *w = static_cast<float>(s.rw);
            *h = static_cast<float>(s.rh);
            *rotated = s.rotated != 0;
            return true;
        }
    }
    return false;
}

}  // namespace hom
