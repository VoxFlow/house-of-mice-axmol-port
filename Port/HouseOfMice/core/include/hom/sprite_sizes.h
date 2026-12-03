// House of Mice port: entity sprite frame sizes (contentSize in points on the oracle device, content
// scale factor 1). Generated data: core/generated/sprite_sizes.inc from the shipped HD atlases by
// Tools/port/gen_sprite_sizes.py; no size is typed by hand.
#pragma once
#include <string>

namespace hom {

// Frame name as -[Entity createSprites:instanceData:] builds it: "<sprite>.png" when the SpriteInfo
// frame count is 1, else "<sprite>0001.png".
std::string entity_frame_name(const std::string& sprite, int frame_count);
// false if the frame is not in any shipped format-2 atlas
bool find_sprite_size(const std::string& frame, float* w, float* h);
// frame rect size (CCSprite textureRect) and whether the atlas stores the frame rotated
bool find_sprite_rect(const std::string& frame, float* w, float* h, bool* rotated);

}  // namespace hom
