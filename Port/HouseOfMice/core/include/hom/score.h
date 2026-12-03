// House of Mice port: CDocument score rules (SourceTruth/ingame_ui_spec_20261111.md section 4), shared by the app's
// save (Source/Document.cpp) and the trace harness (result sounds depend on the top-3 index).
#pragma once
#include <cstdint>

namespace hom {

// CalcScore 0x375b0 (float32 ops, truncation)
inline int32_t calc_score(int32_t cheeses, float elapsed) {
    const int32_t a = static_cast<int32_t>(static_cast<float>(cheeses) * 60000.0f);
    const float b = elapsed < 60.0f ? static_cast<float>(static_cast<int32_t>((60.0f - elapsed) * 1000.0f)) : 0.0f;
    return static_cast<int32_t>((static_cast<float>(a) + 10000.0f) + b);
}

// UpdateIfHighscore 0x39ef4: the index the score enters before the first entry it strictly beats, or -1
inline int32_t top3_index(const int32_t scores[3], int32_t s) {
    for (int32_t i = 0; i < 3; ++i)
        if (scores[i] < s) return i;
    return -1;
}

}  // namespace hom
