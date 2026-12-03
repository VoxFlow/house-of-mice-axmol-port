#include "hom/level_file.h"

#include <cctype>
#include <cstdio>

namespace hom {

namespace {
// scanf's "\n" directive: skip any whitespace
const char* skip_ws(const char* p) {
    while (*p && std::isspace(static_cast<unsigned char>(*p))) ++p;
    return p;
}
}  // namespace

// sscanf over the text with the conversions the fscanf version used ("%d %255s %255s %255s %d", "%d\n", then per entity
// "%255s %f %f %d %f %d %d %f %f\n"), so every value converts exactly as before.
bool parse_level_text(const std::string& text, const std::string& name, LevelFile* out, std::string* error) {
    const char* p = text.c_str();
    char area[256], lname[256], map[256];
    LevelFile lf;
    int used = 0;
    int n = std::sscanf(p, "%d %255s %255s %255s %d%n", &lf.id, area, lname, map, &lf.bombs, &used);
    int count = 0;
    if (n == 5) {
        p += used;
        used = 0;
        if (std::sscanf(p, "%d%n", &count, &used) != 1) n = 0;
        p = skip_ws(p + used);
    }
    if (n != 5 || count < 0 || count > 10000) {
        *error = "bad level header in " + name;
        return false;
    }
    lf.area = area;
    lf.name = lname;
    lf.map = map;
    for (int i = 0; i < count; ++i) {
        EntityInstance e;
        char ename[256];
        used = 0;
        int m = std::sscanf(p, "%255s %f %f %d %f %d %d %f %f%n", ename, &e.x, &e.y, &e.rotation, &e.scale, &e.extra_i0,
                            &e.extra_i1, &e.extra_f0, &e.extra_f1, &used);
        if (m != 9) {
            *error = "bad entity line " + std::to_string(i + 1) + " in " + name;
            return false;
        }
        p = skip_ws(p + used);
        e.name = ename;
        lf.entities.push_back(e);
    }
    *out = lf;
    return true;
}

bool load_level_file(const std::string& path, LevelFile* out, std::string* error) {
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) {
        *error = "cannot open " + path;
        return false;
    }
    std::string text;
    char buf[65536];
    size_t got;
    while ((got = std::fread(buf, 1, sizeof buf, f)) > 0) text.append(buf, got);
    std::fclose(f);
    return parse_level_text(text, path, out, error);
}

}  // namespace hom
