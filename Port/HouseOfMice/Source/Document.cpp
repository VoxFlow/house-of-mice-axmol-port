// House of Mice: CDocument port (see Document.h).
#include "Document.h"

#include <charconv>
#include <filesystem>
#include <cstdlib>
#include <cstring>
#include <map>

#include "pugixml/pugixml.hpp"

#include "hom/score.h"

#include "axmol.h"

using namespace ax;

int LevelClearData::updateIfHighscore(int s, int c, float e)
{
    if (cheeses < c) cheeses = c;
    int i = 0;
    for (; i < 3; ++i)
        if (score[i] < s) break;
    if (i == 3) return -1;
    for (int k = 2; k > i; --k)
    {
        score[k]   = score[k - 1];
        elapsed[k] = elapsed[k - 1];
    }
    score[i]   = s;
    elapsed[i] = e;
    return i;
}

Document& Document::get()
{
    static Document d;
    static bool loaded = false;
    if (!loaded)
    {
        loaded = true;
        d.load();
    }
    return d;
}

const char* Document::stageName(int stage)
{
    static const char* n[kStages] = {"livingroom", "kitchen", "sewer", "cellar"};
    return n[stage];
}

std::string Document::path() const
{
    return FileUtils::getInstance()->getWritablePath() + "PlayData.dat";
}

void Document::load()
{
    for (auto& r : _records) r.clear();
    _hasStage.fill(false);
    const std::string p = path();
    if (!FileUtils::getInstance()->isFileExist(p))
    {
        firstRun = true;  // 0x38946
        return;
    }
    // Own XML plist reading (pugixml): Axmol's getValueMapFromFile reads <real> through utils::atof, which keeps 7
    // decimals, so an Elapsed written in full by the original (3.400059700012207) could load as a neighbouring float.
    const std::string text = FileUtils::getInstance()->getStringFromFile(p);
    pugi::xml_document doc;
    if (!doc.load_buffer(text.data(), text.size())) return;
    // <dict>: key -> value element (the element after each <key>)
    auto dict = [](pugi::xml_node d) {
        std::map<std::string, pugi::xml_node> m;
        for (pugi::xml_node k = d.child("key"); k; k = k.next_sibling("key"))
            m[std::string(k.text().get())] = k.next_sibling();
        return m;
    };
    const auto root = dict(doc.child("plist").child("dict"));
    auto v = root.find("Version");
    if (v == root.end() || std::atoi(std::string(v->second.text().get()).c_str()) != 901) return;  // 0x38996: any other version ignores the file
    for (int s = 0; s < kStages; ++s)
    {
        auto it = root.find(stageName(s));
        if (it == root.end() || it->second.name() != std::string_view("dict")) continue;
        const auto stage = dict(it->second);
        const int n      = static_cast<int>(stage.size());
        _records[s].assign(n, LevelClearData{});
        _hasStage[s] = true;
        for (int i = 1; i <= n; ++i)
        {
            auto r = stage.find(std::to_string(i));
            if (r == stage.end() || r->second.name() != std::string_view("dict")) continue;  // a gap reads as zeros
            const auto rec    = dict(r->second);
            LevelClearData& d = _records[s][i - 1];
            auto c            = rec.find("Cheeses");
            if (c != rec.end()) d.cheeses = std::atoi(std::string(c->second.text().get()).c_str());
            auto sc = rec.find("Score");
            if (sc != rec.end())
            {
                int k = 0;
                for (pugi::xml_node e = sc->second.first_child(); e && k < 3; e = e.next_sibling(), ++k)
                    d.score[k] = std::atoi(std::string(e.text().get()).c_str());
            }
            auto el = rec.find("Elapsed");
            if (el != rec.end())
            {
                int k = 0;
                for (pugi::xml_node e = el->second.first_child(); e && k < 3; e = e.next_sibling(), ++k)
                    d.elapsed[k] = static_cast<float>(std::strtod(std::string(e.text().get()).c_str(), nullptr));  // NSNumber floatValue
            }
        }
    }
}

// The original writes PlayData.dat with -[NSDictionary writeToFile:atomically:] (XML plist 1.0, tab indents). Its
// Elapsed values are NSNumber floats, written as the double of the float in full: here the shortest text that reads
// back to that same double (std::to_chars), so a record survives save/load bit for bit in both games. Axmol's
// writeValueMapToFile printed 6 significant digits (3.40006 for 3.4000597f), which reloads as another float.
// Key order: stages in stage order, then Version; record keys Cheeses, Elapsed, Score (NSDictionary order is a
// hash order, and readers do not depend on it).
void Document::save() const
{
    std::string x = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                    "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                    "<plist version=\"1.0\">\n<dict>\n";
    auto real = [](float f) {
        char b[64];
        auto r = std::to_chars(b, b + sizeof b, static_cast<double>(f));
        return std::string(b, r.ptr);
    };
    for (int s = 0; s < kStages; ++s)
    {
        if (_records[s].empty()) continue;  // stages without records are not written
        x += std::string("\t<key>") + stageName(s) + "</key>\n\t<dict>\n";
        for (size_t i = 0; i < _records[s].size(); ++i)
        {
            const auto& d = _records[s][i];
            x += "\t\t<key>" + std::to_string(i + 1) + "</key>\n\t\t<dict>\n";
            x += "\t\t\t<key>Cheeses</key>\n\t\t\t<integer>" + std::to_string(d.cheeses) + "</integer>\n";
            x += "\t\t\t<key>Elapsed</key>\n\t\t\t<array>\n";
            for (int k = 0; k < 3; ++k) x += "\t\t\t\t<real>" + real(d.elapsed[k]) + "</real>\n";
            x += "\t\t\t</array>\n\t\t\t<key>Score</key>\n\t\t\t<array>\n";
            for (int k = 0; k < 3; ++k) x += "\t\t\t\t<integer>" + std::to_string(d.score[k]) + "</integer>\n";
            x += "\t\t\t</array>\n\t\t</dict>\n";
        }
        x += "\t</dict>\n";
    }
    x += "\t<key>Version</key>\n\t<integer>901</integer>\n</dict>\n</plist>\n";
    // CDocument SaveGameData: [dict writeToFile:path atomically:YES] (ingame_ui_spec): write a temporary file, then
    // replace the save with it, so a crash during the write never leaves a truncated PlayData.dat (audit 2026-11-30)
    const std::string tmp = path() + ".tmp";
    if (!FileUtils::getInstance()->writeStringToFile(x, tmp)) return;
    std::error_code ec;
    std::filesystem::rename(std::filesystem::u8path(tmp), std::filesystem::u8path(path()), ec);
    if (ec) FileUtils::getInstance()->writeStringToFile(x, path());  // rename refused: a direct write, as before
}

int Document::calcScore(int cheeses, float elapsed)
{
    return hom::calc_score(cheeses, elapsed);
}

int Document::levelCleared(int stage, int level, int cheeses, float elapsed)
{
    const int s = calcScore(cheeses, elapsed);
    auto& v     = _records[stage];
    int idx;
    // a level beyond the first unplayed one is unreachable in the original (the level select locks it); a dev
    // level switch can open one, and appending would file its record under the wrong level
    if (level > static_cast<int>(v.size())) return -1;
    if (static_cast<int>(v.size()) > level)
        idx = v[level].updateIfHighscore(s, cheeses, elapsed);
    else
    {
        LevelClearData d;
        idx = d.updateIfHighscore(s, cheeses, elapsed);
        v.push_back(d);  // records are appended in order
        _hasStage[stage] = true;
    }
    save();
    return idx;
}

int Document::canPlayNextLevel(int stage, int level, int* outStage, int* outLevel) const
{
    const int n    = recordCount(stage);
    const int next = level + 1;
    if (next > n) return -1;
    if (next < kLevels)
    {
        if (outStage) *outStage = stage;
        if (outLevel) *outLevel = next;
        return 1;
    }
    if (stage >= kStages - 1)
    {
        if (outStage) *outStage = 0;
        if (outLevel) *outLevel = 0;
        return 3;
    }
    if (outStage) *outStage = stage + 1;
    if (outLevel) *outLevel = 0;
    return recordCount(stage + 1) > 0 ? 1 : 2;
}

const LevelClearData* Document::record(int stage, int level) const
{
    return level < recordCount(stage) ? &_records[stage][level] : nullptr;
}

int Document::lastPlayableStage() const
{
    // CDocument::GetLastPlayableStageIdx 0x3944c: k = leading stages with play data (GetStagePlayData != NULL,
    // 0x39462..0x3946a: an empty stage entry counts), then +1 when the last one's record count equals the stage's level
    // count (0x394c4 cmp r0,r2; it eq)
    int c = 0;
    while (c < kStages && _hasStage[c]) ++c;
    if (c == 0) return 0;
    int last = c - 1;
    if (recordCount(last) == kLevels) ++last;
    return std::min(last, kStages - 1);
}

int64_t Document::stageTotal(int stage) const
{
    int64_t t = 0;
    for (const auto& d : _records[stage]) t += d.score[0];
    return t;
}

int64_t Document::totalScore() const
{
    int64_t t = 0;
    for (int s = 0; s < kStages; ++s) t += stageTotal(s);
    return t;
}

int Document::stageCheeses(int stage) const
{
    int c = 0;
    for (const auto& d : _records[stage]) c += d.cheeses;
    return c;
}
