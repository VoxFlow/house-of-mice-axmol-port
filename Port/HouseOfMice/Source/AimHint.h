// House of Mice: the aim-path hint (port addition, a player cheat; COMPAT_DEBT A5). Off by default; the setting is
// saved on the device (UserDefault "hom_aim_hint"), never in the game's save file. Toggles: five taps on the logo in
// Options, H in a level (PC), three presses with three fingers (Android, AppActivity.java).
//
// While the original's aim trace is up (a bomb held and dragged) the hint draws the path the bomb would take if released
// now (the dev assist's line: red, green when the bomb reaches the cat, up to 12 s); while a cannon is loaded, the path
// a tap would fire. The path comes from a shadow hom::Game (the bit-exact core) that replays what this PlayScene's game
// received (touches, ticks, pause, resume, the level-cleared results) plus the hypothetical release or tap, on a worker
// thread. The core cannot be copied (Box2D world), so a prediction replays the session from its start. A session used to
// start at the scene's load and grow with every retry and next level played in place, so the update rate fell the longer
// the game ran (2026-12-02). Now each retry or next level starts a new session from that level load: the live game
// captures the state an empty world keeps (hom::Game::Rebase, verified bit-exact by core/tools/hom_rebase_check.cpp) and
// the shadow game applies it at its own load. The cost is bounded by the time spent in the current level. A new prediction
// is asked for only when the worker is idle, so a slow replay lowers the update rate instead of queueing work.
#pragma once

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

#include "hom/game.h"
#include "hom/level_file.h"

namespace hint
{
bool active();   // the hint can run
bool enabled();  // the saved setting, false when not active
void toggle();   // flips and saves it, plays the tap sound

// what the live game received, in call order
struct Op
{
    char k;   // D M U C: touch; T: `n` ticks; P pause_game; R resume_game; Y retry; N next_level(nexts[n])
    int n;
    float x, y;
};
struct Next
{
    std::shared_ptr<const hom::LevelFile> level;  // shared: every request copies the session
    int mapW, mapH;
    bool fromResult;
};
struct Session
{
    std::shared_ptr<const hom::LevelFile> level;
    int mapW = 0, mapH = 0;
    hom::Game::Carry carry;
    std::vector<Op> ops;
    std::vector<Next> nexts;
    std::vector<int32_t> cleared;  // the level-cleared callback's results, in order
    // a session started at a retry ('Y') or next level ('N') of the live game: the live game's tick then, and the state
    // its world had at that load (null: the session starts at the scene's load, with `carry`)
    long tick0 = 0;
    bool quick = false;  // a retry's quick reload
    std::shared_ptr<const hom::Game::Rebase> rebase;
    void touch(char phase, float x, float y) { ops.push_back({phase, 0, x, y}); }
    void tick()
    {
        if (!ops.empty() && ops.back().k == 'T') ++ops.back().n;
        else ops.push_back({'T', 1, 0.0f, 0.0f});
    }
    void op(char k, int n = 0) { ops.push_back({k, n, 0.0f, 0.0f}); }
};

struct Result
{
    uint64_t id = 0;
    bool valid = false;
    std::vector<std::vector<std::pair<float, float>>> path;  // bomb positions (map points) from the release, split at warps
    bool good = false;  // the bomb reaches the cat (the level is won)
    float ms = 0.0f;
};

class Predictor
{
public:
    Predictor();
    ~Predictor();
    // a copy of the session as it is now (the scene keeps appending to its own) plus the hypothetical ops; the newest
    // request replaces a pending one
    void request(uint64_t id, std::shared_ptr<const Session> s, std::vector<Op> hyp);
    bool idle();               // no request pending or running
    uint64_t latestId();       // the id of the newest result (0: none), without copying it
    Result latest();

private:
    void run();
    std::mutex _m;
    std::condition_variable _cv;
    bool _has = false, _quit = false, _busy = false;
    std::atomic<bool> _stop{false};  // the destructor: the running replay ends at its next tick
    uint64_t _id = 0;
    std::shared_ptr<const Session> _session;
    std::vector<Op> _hyp;
    Result _result;
    std::thread _worker;
};
}  // namespace hint
