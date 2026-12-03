// House of Mice: the aim-path hint (see AimHint.h).
#include "AimHint.h"

#include <chrono>
#include <cmath>
#include <cstdlib>

#include "axmol.h"
#if AX_TARGET_PLATFORM == AX_PLATFORM_ANDROID
#    include <jni.h>
#endif
#include "FrameClock.h"
#include "Menus.h"
#include "UiUtil.h"

namespace hint
{
namespace
{
const char* const kKey = "hom_aim_hint";

const hom::Entity* liveBomb(const hom::Game& g)
{
    for (const auto& e : g.entities())
        if (e->kind == hom::EntityKind::Bomb && !e->destroyed) return e.get();
    return nullptr;
}

Result simulate(const Session& s, const std::vector<Op>& hyp, const std::atomic<bool>& stop)
{
    Result out;
    hom::Game g(*s.level, s.mapW, s.mapH);
    size_t cleared = 0;
    g.set_level_cleared([&](int32_t, float) { return cleared < s.cleared.size() ? s.cleared[cleared++] : 0; });
    if (s.rebase)
    {
        // as hom_rebase_check: the record replaces the rand state and what the empty world keeps at the load, and
        // retry() / next_level() run refresh_cur_level unpaused
        g.set_rebase(s.rebase);
        g.refresh_cur_level(s.quick, /*paused=*/false);
    }
    else
    {
        g.set_carry(s.carry);
        g.create_ui_layers();
        g.refresh_cur_level(false);
    }
    long tick = s.tick0;  // frame_dt depends on the absolute tick
    bool recording = false;  // in the hypothetical part
    std::vector<std::pair<float, float>> seg;
    float lastX = 0.0f, lastY = 0.0f;
    bool have = false, done = false;
    auto apply = [&](const Op& o) {
        switch (o.k)
        {
        case 'D': case 'M': case 'U': case 'C': g.touch(o.k, o.x, o.y); break;
        case 'P': g.pause_game(); break;
        case 'R': g.resume_game(); break;
        case 'Y': g.retry(); break;
        case 'N':
            if (o.n >= 0 && o.n < static_cast<int>(s.nexts.size()))
            {
                const Next& n = s.nexts[o.n];
                g.next_level(*n.level, n.mapW, n.mapH, n.fromResult);
            }
            break;
        case 'T':
            for (int i = 0; i < o.n && !done; ++i)
            {
                if (stop.load(std::memory_order_relaxed))
                {
                    done = true;
                    break;
                }
                ++tick;
                g.tick(frame_clock::frame_dt(tick));
                if (tick == 1) g.enter_scene();
                g.render();
                if (!g.fatal().empty()) done = true;
                if (!recording) continue;
                // the shot is good when the bomb reaches the cat (bomb_dies on the Cat: the win follows its animation)
                for (const auto& m : g.take_marks())
                    if (m.what.rfind("bomb_dies", 0) == 0 && m.cls == "Cat") out.good = true;
                if (g.game_state() == 1) out.good = true;
                const hom::Entity* b = liveBomb(g);
                // the end: the level won, or the bomb gone after it was seen (on the cat, a hazard, off the map); a bomb not
                // there yet (inside a cannon until it fires) is waited for
                if (g.game_state() == 1 || (!b && have))
                {
                    done = true;
                    break;
                }
                if (!b) continue;
                const float x = b->spr_x, y = b->spr_y;
                if (have && std::hypot(x - lastX, y - lastY) > 60.0f && !seg.empty())  // a warp: a new segment
                    out.path.push_back(std::move(seg)), seg.clear();
                if (!have || std::hypot(x - lastX, y - lastY) > 0.5f) seg.emplace_back(x, y);
                lastX = x, lastY = y, have = true;
            }
            break;
        default: break;
        }
    };
    for (const auto& o : s.ops)
    {
        apply(o);
        if (done) break;
    }
    recording = true;
    g.enable_marks(true);  // from the hypothetical on (the marks only report, as in the dev assist's preview)
    for (const auto& o : hyp)
    {
        if (done) break;
        apply(o);
    }
    if (!seg.empty()) out.path.push_back(std::move(seg));
    out.valid = true;
    return out;
}
}  // namespace

bool active()
{
    return true;
}

namespace
{
int& saved()  // -1: not read yet
{
    static int v = -1;
    return v;
}
}  // namespace

bool enabled()
{
    if (!active()) return false;
    if (saved() < 0) saved() = ax::UserDefault::getInstance()->getBoolForKey(kKey, false) ? 1 : 0;
    return saved() == 1;
}

void toggle()
{
    if (!active()) return;
    const bool on = !enabled();
    saved() = on ? 1 : 0;
    ax::UserDefault::getInstance()->setBoolForKey(kKey, on);
    Menus::tapSound();
}

#if AX_TARGET_PLATFORM == AX_PLATFORM_ANDROID
// AppActivity.java: three presses with three fingers (called on the GL thread)
extern "C" JNIEXPORT void JNICALL Java_dev_axmol_app_AppActivity_nativeToggleAimHint(JNIEnv*, jclass)
{
    toggle();
}
#endif

Predictor::Predictor() : _worker([this] { run(); }) {}

Predictor::~Predictor()
{
    _stop = true;
    {
        std::lock_guard<std::mutex> l(_m);
        _quit = true;
    }
    _cv.notify_all();
    _worker.join();
}

void Predictor::request(uint64_t id, std::shared_ptr<const Session> s, std::vector<Op> hyp)
{
    {
        std::lock_guard<std::mutex> l(_m);
        _id = id;
        _session = std::move(s);
        _hyp = std::move(hyp);
        _has = true;
    }
    _cv.notify_all();
}

bool Predictor::idle()
{
    std::lock_guard<std::mutex> l(_m);
    return !_has && !_busy;
}

uint64_t Predictor::latestId()
{
    std::lock_guard<std::mutex> l(_m);
    return _result.valid ? _result.id : 0;
}

Result Predictor::latest()
{
    std::lock_guard<std::mutex> l(_m);
    return _result;
}

void Predictor::run()
{
    for (;;)
    {
        uint64_t id;
        std::shared_ptr<const Session> s;
        std::vector<Op> hyp;
        {
            std::unique_lock<std::mutex> l(_m);
            _cv.wait(l, [this] { return _has || _quit; });
            if (_quit) return;
            id = _id;
            s = std::move(_session);
            hyp = std::move(_hyp);
            _has = false;
            _busy = true;
        }
        const auto t0 = std::chrono::steady_clock::now();
        Result r = simulate(*s, hyp, _stop);
        r.id = id;
        r.ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::lock_guard<std::mutex> l(_m);
        _busy = false;
        if (!_stop) _result = std::move(r);
    }
}
}  // namespace hint
