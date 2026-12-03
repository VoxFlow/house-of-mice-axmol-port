// House of Mice: sprite-frame helpers shared by GameUI and Menus (one owner; Presenter keeps its own frame lookup
// because it reports missing frames).
#pragma once

#include <cmath>
#include <cstdlib>
#include <string>

#include "axmol.h"

namespace ui_util
{
// The touch in window points, y down (the UIKit point cocos2d 1.0 got), and in GL points, y up: cocos2d 1.0's convertToGL is
// the exact (x, winHeight - y). Axmol's Touch::getLocation runs the view point through the inverse projection matrix and
// comes back a few ulps off (783 -> 782.99997), which a later truncation turns into a whole point (review 2026-12-01: the
// drag scroll's (int) map position moved one point further per move than the original's on ce05).
// The 768x1024 canvas' offset in the window: (0, 0) when letterboxed; the blurred fill (ScreenFill.h, screen_fill::fit)
// widens the view around the canvas
inline ax::Vec2& canvasOffset()
{
    static ax::Vec2 o;
    return o;
}
inline ax::Vec2 screenOff()
{
    return canvasOffset();
}
inline ax::Vec2 touchView(const ax::Touch* t)
{
    const ax::Vec2 p = t->getLocationInView(), o = screenOff();
    return {p.x - o.x, p.y - o.y};
}
inline ax::Vec2 touchGL(const ax::Touch* t)
{
    const ax::Vec2 p = t->getLocationInView(), o = screenOff();
    return {p.x - o.x, ax::Director::getInstance()->getWinSize().height - p.y - o.y};
}
inline ax::SpriteFrame* fr(const std::string& n)
{
    return ax::SpriteFrameCache::getInstance()->getSpriteFrameByName(n);
}
inline ax::Sprite* spr(const std::string& n)
{
    auto f = fr(n);
    return f ? ax::Sprite::createWithSpriteFrame(f) : ax::Sprite::create();
}
// CCAnimation of <prefix>0001.png .. <prefix>NNNN.png
inline ax::Animation* anim(const std::string& prefix, int n, float delay)
{
    ax::Vector<ax::SpriteFrame*> v;
    for (int i = 1; i <= n; ++i)
        if (auto f = fr(ax::StringUtils::format("%s%04d.png", prefix.c_str(), i))) v.pushBack(f);
    return ax::Animation::createWithSpriteFrames(v, delay);
}
// CCMenuItemSprite from <base>.png / <base>_click.png [/ <base>_disabled.png]
inline ax::MenuItemSprite* button(const std::string& base, const ax::ccMenuCallback& cb, bool withDisabled = false)
{
    return ax::MenuItemSprite::create(spr(base + ".png"), spr(base + "_click.png"),
                                      withDisabled ? spr(base + "_disabled.png") : nullptr, cb);
}
// cocos2d 1.0 CCFadeIn / CCFadeOut: absolute opacity, 255*t and 255*(1-t) (-[CCFadeIn update:] 0x50524,
// -[CCFadeOut update:] 0x505c0), whatever the node's opacity was. Axmol's FadeIn/FadeOut start from the current opacity,
// so a fade-in on an opaque node does nothing there; the game's node snaps to 0 and fades in. Use these for every
// FadeIn/FadeOut the game runs (review 2026-11-12).
class FadeIn10 : public ax::ActionInterval
{
public:
    static FadeIn10* create(float d)
    {
        auto a = new FadeIn10();
        a->initWithDuration(d);
        a->autorelease();
        return a;
    }
    void update(float t) override
    {
        if (_target) _target->setOpacity(static_cast<uint8_t>(static_cast<int>(t * 255.0f)));
    }
    FadeIn10* clone() const override { return create(_duration); }
    ax::ActionInterval* reverse() const override;
};
class FadeOut10 : public ax::ActionInterval
{
public:
    static FadeOut10* create(float d)
    {
        auto a = new FadeOut10();
        a->initWithDuration(d);
        a->autorelease();
        return a;
    }
    void update(float t) override
    {
        if (_target) _target->setOpacity(static_cast<uint8_t>(static_cast<int>((1.0f - t) * 255.0f)));
    }
    FadeOut10* clone() const override { return create(_duration); }
    ax::ActionInterval* reverse() const override { return FadeIn10::create(_duration); }
};
inline ax::ActionInterval* FadeIn10::reverse() const { return FadeOut10::create(_duration); }

// cocos2d 1.0 CCRepeatForever: -[CCRepeatForever step:] 0x494fc restarts the inner action with startWithTarget and
// steps it once with the leftover time (dt + duration - elapsed); the restarted action's first step sets elapsed = 0
// (-[CCActionInterval step:] 0x4f1ec, as Axmol's ActionInterval::step), so the leftover is dropped and each loop
// lasts a whole number of frames. Axmol's RepeatForever adds step(0) first and so keeps the leftover (an exact
// period: 0.62 s instead of the original's 38 frames for the bomb roll). Use this for every loop the game runs.
class RepeatForever10 : public ax::RepeatForever
{
public:
    static RepeatForever10* create(ax::ActionInterval* action)
    {
        auto a = new RepeatForever10();
        if (a->initWithAction(action))
        {
            a->autorelease();
            return a;
        }
        delete a;
        return nullptr;
    }
    void step(float dt) override
    {
        _innerAction->step(dt);
        if (_innerAction->isDone())
        {
            const float diff = dt + _innerAction->getDuration() - _innerAction->getElapsed();
            _innerAction->startWithTarget(_target);
            _innerAction->step(diff);
        }
    }
    RepeatForever10* clone() const override { return create(_innerAction->clone()); }
};

// The game's category -[CCMoveTo(RoundedUpdate) update:] 0x215e0 replaces cocos2d's CCMoveTo update for every CCMoveTo
// and CCMoveBy (CCMoveBy inherits it): setPosition(roundf(start.x + delta.x * t), roundf(start.y + delta.y * t)), so the
// original's moves go in whole points. The core already ports it for the camera scroll (game.cpp scroll_to_bomb_gen_pos);
// the app layer's moves did not (review 2026-11-30, scene-graph trace: the cat's breathing). Use these for every
// MoveTo / MoveBy the game runs (CCMoveToHoM, the rails' class, does not round and is in the core).
inline void roundedMove(ax::Node* target, const ax::Vec3& start, const ax::Vec3& delta, float t)
{
    if (target) target->setPosition(std::roundf(start.x + delta.x * t), std::roundf(start.y + delta.y * t));
}
class MoveTo10 : public ax::MoveTo
{
public:
    static MoveTo10* create(float d, const ax::Vec2& p)
    {
        auto a = new MoveTo10();
        a->initWithDuration(d, p);
        a->autorelease();
        return a;
    }
    void update(float t) override { roundedMove(_target, _startPosition, _positionDelta, t); }
    MoveTo10* clone() const override { return create(_duration, ax::Vec2(_endPosition.x, _endPosition.y)); }
};
class MoveBy10 : public ax::MoveBy
{
public:
    static MoveBy10* create(float d, const ax::Vec2& delta)
    {
        auto a = new MoveBy10();
        a->initWithDuration(d, delta);
        a->autorelease();
        return a;
    }
    void update(float t) override { roundedMove(_target, _startPosition, _positionDelta, t); }
    MoveBy10* clone() const override { return create(_duration, ax::Vec2(_positionDelta.x, _positionDelta.y)); }
};
}  // namespace ui_util
