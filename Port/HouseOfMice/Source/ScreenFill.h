// House of Mice: filling a screen that is not 3:4 (user decision 2026-12-02, COMPAT_DEBT P2). The original only ever drew
// the iPad's 768x1024 canvas; no version has art for other screen shapes.
// - Default (blur): the view takes the whole screen (FIXED_WIDTH on a screen taller than 3:4, FIXED_HEIGHT on a wider
//   one) with the 768x1024 canvas centred and unchanged; the bars around it show a blurred, darkened, enlarged copy of
//   the canvas. A port addition: it shows nothing the canvas does not, and layout, HUD and camera limits are unchanged.
// - Letterbox: the original's canvas with black bars (ResolutionPolicy::SHOW_ALL). PC: --letterbox on the command line;
//   any platform: the HOM_SCREEN_FILL=letterbox environment variable (the process's environment: on Android nothing sets
//   it for an app started from the launcher).
// The canvas offset is applied by moving the scene's default camera, and touches through ui_util::screenOff().
#pragma once

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "axmol.h"
#include "UiUtil.h"

namespace screen_fill
{
inline bool blur()
{
    static const bool on = [] {
        if (const char* v = std::getenv("HOM_SCREEN_FILL")) return std::strcmp(v, "letterbox") != 0;
#if defined(_WIN32)
        for (int i = 1; i < __argc; ++i)
            if (__argv[i] && std::strcmp(__argv[i], "--letterbox") == 0) return false;
#endif
        return true;
    }();
    return on;
}

// The policy for the frame: the whole screen, the canvas fitting inside
inline ResolutionPolicy policy(const ax::Size& frame)
{
    if (!blur()) return ResolutionPolicy::SHOW_ALL;
    return frame.height * 768.0f > frame.width * 1024.0f ? ResolutionPolicy::FIXED_WIDTH : ResolutionPolicy::FIXED_HEIGHT;
}

struct VisitingCamera : ax::Camera
{
    static void set(ax::Camera* c) { _visitingCamera = c; }
};

// The bars: every frame the scene is drawn into a 768x1024 texture (the canvas), halved four times to 48x64 (each step
// a 2x2 average with linear filtering: no shimmer when the canvas scrolls), blurred there (a 5-tap pass across, then
// down), then drawn enlarged with linear filtering to cover the screen, darkened, clipped to the bars.
class BlurBars : public ax::Node
{
public:
    static BlurBars* create()
    {
        auto n = new BlurBars();
        n->init();
        n->autorelease();
        return n;
    }
    ax::RefPtr<ax::Node> _inner;
    ~BlurBars() override
    {
        for (auto rt : _chain) rt->release();
        for (auto s : _hops) s->release();
        if (_tmp) _tmp->release();
        for (auto s : _taps) s->release();
    }
    void visit(ax::Renderer* r, const ax::Mat4& t, uint32_t flags) override
    {
        auto d = ax::Director::getInstance();
        auto scene = d->getRunningScene();
        const ax::Size ws = d->getWinSize();
        const float ox = (ws.width - 768.0f) / 2.0f, oy = (ws.height - 1024.0f) / 2.0f;
        if (scene && (ox >= 1.0f || oy >= 1.0f))
        {
            if (_chain.empty() || _size.width != ws.width || _size.height != ws.height) rebuild(ws, ox, oy);
            capture(r, scene, ws);
            Node::visit(r, t, flags);
        }
        if (_inner) _inner->visit(r, t, flags);  // a notification node set before this one
    }

private:
    static constexpr int kSmallW = 48, kSmallH = 64;

    // a sprite showing a render texture's texture upright, anchored at the origin, linear filtering
    static ax::Sprite* rtSprite(ax::RenderTexture* rt)
    {
        auto s = ax::Sprite::createWithTexture(rt->getSprite()->getTexture());
        s->getTexture()->setAntiAliasTexParameters();
        s->setFlippedY(true);
        s->setAnchorPoint(ax::Vec2::ZERO);
        s->retain();
        return s;
    }
    void capture(ax::Renderer* r, ax::Scene* scene, const ax::Size& ws)
    {
        // 1. the canvas at full size. A render texture draws world points 1:1 from its origin with its own projection
        //    (the camera's position plays no part), so the canvas [0,768]x[0,1024] fills it. Nodes that cull read the
        //    visiting camera (Scene::render sets it): the default camera, left where the frame's draw has it (384,512),
        //    sees the window around the canvas, which contains it. (Moving it here made FastTMXLayer rebuild its tiles
        //    twice per frame: its cache follows the camera's position. Audit 2026-12-02.)
        auto cam = scene->getDefaultCamera();
        _chain[0]->beginWithClear(0, 0, 0, 1);
        VisitingCamera::set(cam);
        scene->visit(r, ax::Mat4::IDENTITY, 0);
        VisitingCamera::set(nullptr);
        _chain[0]->end();
        // 2. halved down to 48x64
        for (size_t i = 0; i < _hops.size(); ++i)
        {
            _chain[i + 1]->beginWithClear(0, 0, 0, 1);
            _hops[i]->visit(r, ax::Mat4::IDENTITY, FLAGS_TRANSFORM_DIRTY);
            _chain[i + 1]->end();
        }
        // 3. blurred: 5 taps across into _tmp, 5 taps down back into the last texture. Tap k is drawn with opacity 1/k
        //    over the k-1 before it, so the result is their average.
        auto pass = [&](ax::RenderTexture* dst, size_t first) {
            dst->beginWithClear(0, 0, 0, 1);
            for (size_t k = 0; k < 5; ++k) _taps[first + k]->visit(r, ax::Mat4::IDENTITY, FLAGS_TRANSFORM_DIRTY);
            dst->end();
        };
        pass(_tmp, 0);
        pass(_chain.back(), 5);
        // (the render textures move the camera to the window's centre when they run: install() re-centres it after the draw)
    }
    void rebuild(const ax::Size& ws, float ox, float oy)
    {
        removeAllChildren();
        _size = ws;
        if (_chain.empty())
        {
            for (int w = 768, h = 1024; w >= kSmallW; w /= 2, h /= 2)
            {
                auto rt = ax::RenderTexture::create(w, h);
                rt->retain();
                rt->getSprite()->getTexture()->setAntiAliasTexParameters();
                _chain.push_back(rt);
            }
            for (size_t i = 0; i + 1 < _chain.size(); ++i)
            {
                auto s = rtSprite(_chain[i]);
                s->setScale(0.5f);
                _hops.push_back(s);
            }
            _tmp = ax::RenderTexture::create(kSmallW, kSmallH);
            _tmp->retain();
            _tmp->getSprite()->getTexture()->setAntiAliasTexParameters();
            const float off[5] = {0.0f, -1.0f, 1.0f, -2.0f, 2.0f};  // the centre first: it covers every pixel
            for (int dir = 0; dir < 2; ++dir)
                for (int k = 0; k < 5; ++k)
                {
                    auto s = rtSprite(dir == 0 ? _chain.back() : _tmp);
                    s->setPosition(dir == 0 ? off[k] : 0.0f, dir == 0 ? 0.0f : off[k]);
                    s->setOpacity(static_cast<uint8_t>(255 / (k + 1)));
                    _taps.push_back(s);
                }
        }
        const float cover = std::max(ws.width / 768.0f, ws.height / 1024.0f);
        auto bar = [&](const ax::Rect& clip) {
            auto c = ax::ClippingRectangleNode::create(clip);
            auto s = ax::Sprite::createWithTexture(_chain.back()->getSprite()->getTexture());
            s->setFlippedY(true);
            s->setScale(cover * 768.0f / kSmallW);
            s->setPosition(ws.width / 2.0f, ws.height / 2.0f);
            c->addChild(s);
            c->addChild(ax::LayerColor::create(ax::Color4B(0, 0, 0, 90), ws.width, ws.height));
            addChild(c);
        };
        if (oy >= 1.0f)
        {
            bar(ax::Rect(0, 0, ws.width, oy));
            bar(ax::Rect(0, oy + 1024.0f, ws.width, oy));
        }
        if (ox >= 1.0f)
        {
            bar(ax::Rect(0, 0, ox, ws.height));
            bar(ax::Rect(ox + 768.0f, 0, ox, ws.height));
        }
    }
    std::vector<ax::RenderTexture*> _chain;  // 768x1024 .. 48x64
    std::vector<ax::Sprite*> _hops;          // _chain[i] at half size, drawn into _chain[i + 1]
    ax::RenderTexture* _tmp = nullptr;       // 48x64, the blur's first pass
    std::vector<ax::Sprite*> _taps;          // 5 across (from the last texture), 5 down (from _tmp)
    ax::Size _size;
};

// Fit the view to the window: at start and whenever the window changes size (PC: resizing, F11 / Alt+Enter)
inline void fit()
{
    auto v = ax::Director::getInstance()->getRenderView();
    if (!v) return;  // (Android: a surface change before the view exists)
    const ax::Size f = v->getFrameSize();
    v->setDesignResolutionSize(768.0f, 1024.0f, policy(f));
    const ax::Size ws = ax::Director::getInstance()->getWinSize();
    ui_util::canvasOffset() = blur() ? ax::Vec2((ws.width - 768.0f) / 2.0f, (ws.height - 1024.0f) / 2.0f) : ax::Vec2::ZERO;
}

inline void install()
{
    auto d = ax::Director::getInstance();
    fit();
    if (!blur()) return;
    // every frame: centre the canvas by moving the scene's default camera. The next scene too: Director::drawScene makes
    // it the running scene after this event, and it would draw one frame uncentred (seen at the end of a transition).
    // After the draw too: RenderTexture::onBegin (run by the renderer, after every node's visit) calls
    // Director::setProjection, whose projection-changed event re-inits every scene's default camera on the window's centre
    // (Scene::onProjectionChanged). Touches arrive between frames and hit-test through that camera (Menu::onTouchBegan):
    // left there, every menu tap missed by the canvas offset.
    auto centre = [d](ax::EventCustom*) {
        for (auto scene : {d->getRunningScene(), d->getNextScene()})
            if (scene) scene->getDefaultCamera()->setPosition(384.0f, 512.0f);
    };
    d->getEventDispatcher()->addCustomEventListener(ax::Director::EVENT_BEFORE_DRAW, centre);
    d->getEventDispatcher()->addCustomEventListener(ax::Director::EVENT_AFTER_DRAW, centre);
    d->getEventDispatcher()->addCustomEventListener("glview_window_resized", [](ax::EventCustom*) { fit(); });  // RenderViewImpl::EVENT_WINDOW_RESIZED (desktop; Android: AppDelegate::applicationScreenSizeChanged)
    auto bars = BlurBars::create();
    bars->_inner = d->getNotificationNode();
    d->setNotificationNode(bars);  // (it retains it)
}
}  // namespace screen_fill
