// DrawSmoother: draws the world between the last two game ticks at any display refresh rate (COMPAT_DEBT P8, design
// Reports/20261201/frame_pacing_design.md).
//
// The game ticks at 60 Hz (the core's Box2D step must stay 1/60 s). Each tick writes node transforms from the core's
// snapshot. The smoother records, per node under the world and per channel (position, rotation, scale), the value at the
// end of the last two ticks. At draw time it writes lerp(prev, curr, alpha), and after the visit it writes back exactly
// what was there, so ticks, the presenter, hit tests and the scene trace only ever see tick values.
//
// A channel is smoothed only when the tick alone moves it:
// - its value at the start of the tick equals the value the last tick left. Otherwise a display-rate action (shake,
//   JumpBy, breathing, pulse) moved it between ticks, and the action owns it.
// - its value at draw time still equals what the tick left. Otherwise an action took it over in a frame with no tick.
// - the tick's step is no jump (a warp, a respawn, a reload): those show at once (a snap).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "axmol.h"

class DrawSmoother
{
public:
    struct Xf
    {
        float x = 0, y = 0, rx = 0, ry = 0, sx = 1, sy = 1, op = 255;
    };
    static Xf read(const ax::Node* n)
    {
        const auto& p = n->getPosition();
        return {p.x, p.y, n->getRotationSkewX(), n->getRotationSkewY(), n->getScaleX(), n->getScaleY(),
                static_cast<float>(n->getOpacity())};
    }

    float alpha = 1.0f;          // the drawn point between the last two ticks: 0 = prev, 1 = curr
    // points per tick: a bigger step is a snap. Box2D moves a body at most 2 m (128 pt) per step; the 80-level scan
    // (2026-12-01, a dev log of the largest step per tick) found continuous motion up to 130 pt (debris; the sprite sits
    // off the body centre) and everything above 160 was a rebuilt aim trace or a reused sprite
    float jumpLimit = 160.0f;
    float pixelScale = 1.0f;     // physical pixels per point (the view's scale)
    // the world's drawn position, given its smoothed one (the camera drag lead); return false to keep it
    std::function<bool(ax::Vec2*)> cameraLead;
    // more draw-time overrides after the world's drawn position is known (the aim trace at the newest touch)
    std::function<void(const ax::Vec2& worldDrawn)> extraDraw;

    ~DrawSmoother() { uninstall(); }

    void install(ax::Node* root, ax::Node* world)
    {
        _root  = root;
        _world = world;
        auto d  = ax::Director::getInstance()->getEventDispatcher();
        _before = d->addCustomEventListener(ax::Director::EVENT_BEFORE_DRAW, [this](ax::EventCustom*) { apply(); });
        _afterVisit = d->addCustomEventListener(ax::Director::EVENT_AFTER_VISIT, [this](ax::EventCustom*) { restore(); });
        _afterDraw  = d->addCustomEventListener(ax::Director::EVENT_AFTER_DRAW, [this](ax::EventCustom*) { restore(); });
    }
    void uninstall()
    {
        restore();
        if (!_before && !_afterVisit && !_afterDraw) return;  // already removed (onExit), e.g. the destructor at shutdown
        auto d = ax::Director::getInstance()->getEventDispatcher();
        for (auto* l : {_before, _afterVisit, _afterDraw})
            if (l) d->removeEventListener(l);
        _before = _afterVisit = _afterDraw = nullptr;
        _root = _world = nullptr;
        _rec.clear();
    }

    // subtrees left alone (the bomb tracks: their points live in map space) and screen-anchored nodes (they take the
    // inverse of the world's draw offset); set per tick by the scene
    std::unordered_set<ax::Node*> excluded;
    std::vector<ax::Node*> anchored;

    // before the tick writes anything: which channels are still as the last tick left them
    void beginTick()
    {
        if (!_root) return;
        walk(_root, [this](ax::Node* n) {
            auto it = _rec.find(n);
            if (it == _rec.end()) return;
            Rec& r = it->second;
            r.began = _gen;  // in the tree when the tick began: the same node as the last tick's
            const Xf v = read(n);
            r.okPos = v.x == r.curr.x && v.y == r.curr.y;
            r.okRot = v.rx == r.curr.rx && v.ry == r.curr.ry;
            r.okScl = v.sx == r.curr.sx && v.sy == r.curr.sy;
            r.okOp  = v.op == r.curr.op;
        });
    }

    // after the tick wrote everything: the new tick values; snapAll draws this tick as is (a level load, a warp)
    void endTick(bool snapAll, const std::unordered_set<ax::Node*>& snapNodes = {})
    {
        if (!_root) return;
        ++_gen;
        walk(_root, [this, snapAll, &snapNodes](ax::Node* n) {
            const Xf v = read(n);
            auto it = _rec.find(n);
            // no history: a new node, or an address a node removed between ticks left and this tick's new node reused
            // (audit 2026-12-01: a reused sprite slid from the dead one's transform for a tick)
            if (it == _rec.end() || it->second.gen != _gen - 1 || it->second.began != _gen - 1)
            {
                Rec r;
                r.prev = r.curr = v;
                r.gen  = _gen;
                _rec[n] = r;  // new (or reused address): no history, no smoothing
                return;
            }
            Rec& r = it->second;
            r.prev = r.curr;
            r.curr = v;
            r.gen  = _gen;
            const float dx = v.x - r.prev.x, dy = v.y - r.prev.y;
            const bool snap = snapAll || snapNodes.count(n) > 0;
            if (snap || std::sqrt(dx * dx + dy * dy) > jumpLimit) r.okPos = false;
            if (snap || std::fabs(arc(r.prev.rx, v.rx)) > 90.0f || std::fabs(arc(r.prev.ry, v.ry)) > 90.0f) r.okRot = false;
            if (snap) r.okScl = false, r.okOp = false;
            if (std::fabs(v.op - r.prev.op) > 64.0f) r.okOp = false;  // a pop (shown at once), not a fade (a few units a tick)
            if (!r.okPos) r.prev.x = v.x, r.prev.y = v.y;
            if (!r.okRot) r.prev.rx = v.rx, r.prev.ry = v.ry;
            if (!r.okScl) r.prev.sx = v.sx, r.prev.sy = v.sy;
            if (!r.okOp) r.prev.op = v.op;
            r.drawPos = r.okPos, r.drawRot = r.okRot, r.drawScl = r.okScl, r.drawOp = r.okOp;  // this tick's verdict
            r.okPos = r.okRot = r.okScl = r.okOp = true;  // the next tick's: until its beginTick says otherwise
            r.movable = true;
        });
        // forget nodes not seen (removed); their addresses may come back as new nodes
        for (auto it = _rec.begin(); it != _rec.end();)
            it = it->second.gen != _gen ? _rec.erase(it) : std::next(it);
    }

    // a step that ran no tick (the assist hold, a stopped level): nothing moves between ticks
    void hold()
    {
        for (auto& [n, r] : _rec) r.prev = r.curr;
    }

    // a draw-time write the scene makes (restored after the visit like the smoother's own)
    void overridePosition(ax::Node* n, const ax::Vec2& p)
    {
        save(n);
        n->setPosition(p);
    }

    ax::Vec2 worldDrawn() const { return _worldDrawn; }

private:
    struct Rec
    {
        Xf prev, curr;
        bool okPos = true, okRot = true, okScl = true, okOp = true, movable = false;
        bool drawPos = false, drawRot = false, drawScl = false, drawOp = false;
        uint64_t gen = 0, began = 0;
    };

    static float arc(float a, float b)  // shortest signed turn from a to b, degrees
    {
        float d = std::fmod(b - a, 360.0f);
        if (d > 180.0f) d -= 360.0f;
        if (d < -180.0f) d += 360.0f;
        return d;
    }

    template <class F>
    void walk(ax::Node* n, F&& f)
    {
        if (!excluded.empty() && excluded.count(n)) return;
        f(n);
        for (auto c : n->getChildren()) walk(c, f);
    }

    void save(ax::Node* n)
    {
        if (_savedSet.insert(n).second) _saved.push_back({n, read(n)});
    }

    void apply()
    {
        restore();  // a frame whose visit did not run (no running scene) left nothing behind
        if (!_root) return;
        const float a = alpha < 0.0f ? 0.0f : (alpha > 1.0f ? 1.0f : alpha);
        if (!_world) return;
        const Xf worldTick = read(_world);
        walk(_root, [this, a](ax::Node* n) {
            auto it = _rec.find(n);
            if (it == _rec.end() || !it->second.movable) return;
            const Rec& r = it->second;
            const Xf v   = read(n);
            const bool pos = r.drawPos && v.x == r.curr.x && v.y == r.curr.y && (r.prev.x != r.curr.x || r.prev.y != r.curr.y);
            const bool rot = r.drawRot && v.rx == r.curr.rx && v.ry == r.curr.ry && (r.prev.rx != r.curr.rx || r.prev.ry != r.curr.ry);
            const bool scl = r.drawScl && v.sx == r.curr.sx && v.sy == r.curr.sy && (r.prev.sx != r.curr.sx || r.prev.sy != r.curr.sy);
            const bool op  = r.drawOp && v.op == r.curr.op && r.prev.op != r.curr.op;
            if (!pos && !rot && !scl && !op) return;
            save(n);
            const float b = 1.0f - a;  // drawn = curr - (1 - alpha) * (curr - prev)
            if (pos)
            {
                ax::Vec2 p(r.curr.x - b * (r.curr.x - r.prev.x), r.curr.y - b * (r.curr.y - r.prev.y));
                // the map stays on whole physical pixels (tile seams), not whole points: children ride on it with less wobble
                if (n == _world) p = ax::Vec2(std::round(p.x * pixelScale) / pixelScale, std::round(p.y * pixelScale) / pixelScale);
                n->setPosition(p);
            }
            if (rot)
            {
                n->setRotationSkewX(r.curr.rx - b * arc(r.prev.rx, r.curr.rx));
                n->setRotationSkewY(r.curr.ry - b * arc(r.prev.ry, r.curr.ry));
            }
            if (scl) n->setScale(r.curr.sx - b * (r.curr.sx - r.prev.sx), r.curr.sy - b * (r.curr.sy - r.prev.sy));
            if (op) n->setOpacity(static_cast<uint8_t>(std::lround(r.curr.op - b * (r.curr.op - r.prev.op))));
        });
        ax::Vec2 w = _world->getPosition();
        if (cameraLead && cameraLead(&w))
        {
            save(_world);
            _world->setPosition(w);
        }
        _worldDrawn = _world->getPosition();
        const ax::Vec2 off(worldTick.x - _worldDrawn.x, worldTick.y - _worldDrawn.y);
        if (off != ax::Vec2::ZERO)
            for (auto n : anchored)  // children of the world fixed on screen
            {
                save(n);
                n->setPosition(n->getPosition() + off);
            }
        if (extraDraw) extraDraw(_worldDrawn);
    }

    void restore()
    {
        for (auto it = _saved.rbegin(); it != _saved.rend(); ++it)
        {
            ax::Node* n = it->first;
            const Xf& v = it->second;
            n->setPosition(v.x, v.y);
            n->setRotationSkewX(v.rx);
            n->setRotationSkewY(v.ry);
            n->setScale(v.sx, v.sy);
            n->setOpacity(static_cast<uint8_t>(v.op));
        }
        _saved.clear();
        _savedSet.clear();
    }

    ax::Node* _root = nullptr;   // the scene: every node under it is recorded
    ax::Node* _world = nullptr;  // the map node: the camera (lead, pixel rounding, screen-fixed children)
    ax::EventListenerCustom *_before = nullptr, *_afterVisit = nullptr, *_afterDraw = nullptr;
    std::unordered_map<ax::Node*, Rec> _rec;
    uint64_t _gen = 0;
    std::vector<std::pair<ax::Node*, Xf>> _saved;
    std::unordered_set<ax::Node*> _savedSet;
    ax::Vec2 _worldDrawn;
};
