// House of Mice: CDocument (SourceTruth/ingame_ui_spec_20261111.md section 4): play records, the PlayData.dat save file
// (XML plist, "Version" 901, same layout as the original so its save files load), unlock rules and scores.
#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

struct LevelClearData
{
    int cheeses = 0;
    std::array<int, 3> score{0, 0, 0};
    std::array<float, 3> elapsed{0.0f, 0.0f, 0.0f};
    // UpdateIfHighscore 0x39ef4: best cheese count; the score enters before the first entry it strictly beats
    int updateIfHighscore(int s, int c, float e);
};

class Document
{
public:
    static Document& get();
    static const char* stageName(int stage);   // livingroom, kitchen, sewer, cellar
    static constexpr int kStages = 4, kLevels = 20;

    void load();
    void save() const;
    // CalcScore 0x375b0 (float32 ops, truncation)
    static int calcScore(int cheeses, float elapsed);
    // LevelCleared 0x38f6c: returns the top-3 index or -1; always saves
    int levelCleared(int stage, int level, int cheeses, float elapsed);
    // CanPlayNextLevel 0x394e4: -1 locked, 1 next level, 2 next stage (first visit), 3 the ending
    int canPlayNextLevel(int stage, int level, int* outStage, int* outLevel) const;
    int recordCount(int stage) const { return static_cast<int>(_records[stage].size()); }
    const LevelClearData* record(int stage, int level) const;
    bool levelPlayable(int stage, int level) const { return level <= recordCount(stage); }
    int lastPlayableStage() const;  // GetLastPlayableStageIdx 0x3944c
    int64_t stageTotal(int stage) const;  // "Area Total": sum of the best scores
    int stageCheeses(int stage) const;
    int64_t totalScore() const;  // RefreshTotalScore 0x38064: "Grand Total" on the main menu
    // CDocument::AllLevelsCleared 0x395dc: every stage has play data and no fewer records than levels (review 2026-11-30:
    // the last stage alone was checked)
    bool allLevelsCleared() const
    {
        for (int s = 0; s < kStages; ++s)
            if (!_hasStage[s] || recordCount(s) < kLevels) return false;
        return true;
    }
    // doc+0x64: set by LoadGameData when PlayData.dat does not exist; the first PLAY clears it and shows the intro
    bool firstRun = false;

private:
    std::array<std::vector<LevelClearData>, kStages> _records;
    // GetStagePlayData(s) != NULL: the stage has a play-data entry (from the save, or a first clear), even if empty
    std::array<bool, kStages> _hasStage{};
    std::string path() const;
};
