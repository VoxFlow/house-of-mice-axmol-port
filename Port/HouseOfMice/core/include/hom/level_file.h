// House of Mice port: the shipped .lvl text format, read with the original's scanf formats.
// Contract C019 (SourceTruth/source_contract_registry.json):
//   header  "%d %s %s %s %d"   level id, area, level name, map name, bomb count
//   count   "%d"
//   entity  "%s %f %f %d %f %d %d %f %f"   name, x, y (level pixels at 1x), rotation in degrees (int),
//           scale, two ints and two floats of class-specific extras
// Positions stay in the file's 1x pixel units here; the game multiplies them by getSizeFactor()
// (2.0 on iPad) when it builds the instance, see game.cpp.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace hom {

struct EntityInstance {
    std::string name;
    float x = 160.0f, y = 240.0f;  // defaults the original sets before scanning
    int32_t rotation = 0;
    float scale = 1.0f;
    int32_t extra_i0 = 0, extra_i1 = 0;
    float extra_f0 = 0.0f, extra_f1 = 0.0f;
};

struct LevelFile {
    int32_t id = 0;
    std::string area, name, map;
    int32_t bombs = 0;
    std::vector<EntityInstance> entities;
};

// Returns false and sets *error on a malformed file. Never guesses missing fields.
bool load_level_file(const std::string& path, LevelFile* out, std::string* error);

// The same parse from the file's text (Android: assets live inside the APK and are read through Axmol's FileUtils, not
// fopen). name is only used in error messages.
bool parse_level_text(const std::string& text, const std::string& name, LevelFile* out, std::string* error);

}  // namespace hom
