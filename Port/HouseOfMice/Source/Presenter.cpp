// House of Mice: visual and audio layer (see Presenter.h). Section numbers refer to SourceTruth/visual_spec_20261111.md.
#include "UiUtil.h"
#include "Presenter.h"
#include "Ribbon.h"

#include <cmath>
#include <cstdio>
#include <cstring>

#include "Audio.h"
#include "hom/sprite_sizes.h"

using namespace ax;
namespace {
constexpr int kShakeTag = 0x5a4b;  // SimpleObj decreaseHP shake (one per sprite)
}
using hom::ActiveAction;
using hom::EntityKind;

namespace {
void setFrame(ax::Sprite* s, ax::SpriteFrame* f)
{
    if (s && f) s->setSpriteFrame(f);
}
const ActiveAction* find_anim(const std::vector<hom::ActiveAction>& a, const char* what)
{
    for (const auto& x : a)
        if (x.what == what)
            return &x;
    return nullptr;
}
// CCAnimate update: frame index = (unsigned)(t * n), clamped to n - 1
int anim_index(float t, int n)
{
    int i = static_cast<int>(t * static_cast<float>(n));
    return i >= n ? n - 1 : (i < 0 ? 0 : i);
}
// cocos2d 1.0 CCEaseElasticIn / Out (period 0.3)
float elastic_in(float t)
{
    if (t == 0.0f || t == 1.0f) return t;
    const float s = 0.3f / 4.0f;
    t = t - 1.0f;
    return -powf(2.0f, 10.0f * t) * sinf((t - s) * 6.2831853f / 0.3f);
}
// cocos2d 1.0 CCEaseBackOut (overshoot 1.70158)
float back_out(float t)
{
    const float s = 1.70158f;
    t -= 1.0f;
    return t * t * ((s + 1.0f) * t + s) + 1.0f;
}
float elastic_out(float t)
{
    if (t == 0.0f || t == 1.0f) return t;
    const float s = 0.3f / 4.0f;
    return powf(2.0f, -10.0f * t) * sinf((t - s) * 6.2831853f / 0.3f) + 1.0f;
}
}  // namespace

Presenter::Presenter(Node* world) : _world(world)
{
    // spr_BombBurst: a child of Layer_Game at z 100 (§0); here in map space, placed at the bomb's last position
    _burst = Sprite::createWithSpriteFrame(frame("effect_bomb_boom0001.png"));
    _burst->setVisible(false);
    _world->addChild(_burst, 100);
    // §15 Trace init 0x27c44: child CCSprite "uii_aim_trace.png" (uii_inner atlas), scale 0.7,
    // opacity (int)((10 - idx) / 10 * 235 + 10); the pool lives on the map (BombPathManager, z 1)
    SpriteFrameCache::getInstance()->addSpriteFramesWithFile("uii_inner-hd.plist");
    for (int i = 0; i < 10; ++i)
    {
        auto t = Node::create();
        if (auto s = frame("uii_aim_trace.png"))
        {
            auto c = Sprite::createWithSpriteFrame(s);
            c->setScale(0.7f);
            c->setOpacity(static_cast<uint8_t>(static_cast<int>((10 - i) / 10.0f * 235.0f + 10.0f)));
            t->addChild(c);
        }
        t->setVisible(false);
        _world->addChild(t, 1);
        _aim.push_back(t);
    }
    _trackLayer = Node::create();
    _world->addChild(_trackLayer, 1);
    // -[Layer_Game init] 0x11bba stopBackgroundMusic, 0x11bce play. A level change in place (Next) does not rebuild
    // Layer_Game in the original, so the track keeps playing when the port rebuilds the scene for it.
    Audio::playMusic("bgm_game_01.mp3", /*restartIfSame=*/false);
}

Presenter::~Presenter()
{
    stopAllSounds();
}

void Presenter::stopAllSounds()
{
    Audio::stopAllSfx();
    _sources.clear();
}

SpriteFrame* Presenter::frame(const std::string& name)
{
    return SpriteFrameCache::getInstance()->getSpriteFrameByName(name);
}

std::string Presenter::seqFrame(const std::string& prefix, int index1)
{
    return StringUtils::format("%s%04d.png", prefix.c_str(), index1);
}

void Presenter::playSound(const std::string& name, bool loop)
{
    Audio::sfx(name, loop);
}

// -[Cat callback_BeginStateMachine] 0x19108 (after the level opening and after every laugh): [self stopAllActions] (the
// Cat object, not its sprite) and [spr_Body stopAllActions] (0x19164, 0x1917a; the face's actions are NOT stopped), body frame idle_body0001, body and face
// visible, the breathing body loop again (ani_Default in CCRepeatForeverHoM), face rotation -14 then RotateTo(0.25, -5) and
// callback_DoFaceAnimation -> doFaceAni_Idle: 0x18fc4, a new breathing MoveTo loop from the face position at that moment
// (an older loop keeps running; the newer one sets the position last). Review 2026-11-30 (scene-graph sweep: after a laugh
// the port only made the parts visible again, so the face sat up to 14 px off).
void Presenter::catBeginStateMachine(Visual* pv)
{
    setFrame(pv->main, frame("obj_cat_idle_body0001.png"));  // [self stopAllActions]: the Cat object runs none here
    pv->catBody->stopAllActions();
    pv->catBody->setVisible(true);
    pv->catFace->setVisible(true);
    Vector<SpriteFrame*> br;
    for (int k : {2, 3, 4, 5, 6, 6, 5, 4, 3, 2}) br.pushBack(frame(seqFrame("obj_cat_idle_body", k)));
    pv->catBody->runAction(ui_util::RepeatForever10::create(Animate::create(Animation::createWithSpriteFrames(br, 0.15f))));
    pv->catFace->setRotation(-14.0f);
    pv->catFace->runAction(Sequence::create(RotateTo::create(0.25f, -5.0f), CallFunc::create([pv] {
                                                const Vec2 p = pv->catFace->getPosition();
                                                pv->catFace->runAction(ui_util::RepeatForever10::create(Sequence::create(
                                                    ui_util::MoveTo10::create(0.75f, Vec2(p.x, p.y + 2.5f)),
                                                    ui_util::MoveTo10::create(0.75f, Vec2(p.x, p.y - 2.5f)), nullptr)));
                                            }),
                                            nullptr));
    pv->catBusy = false;
}

void Presenter::setAim(bool on, float bx, float by, float cx, float cy)
{
    // window points (y down) -> map space
    setAimMap(on, Vec2(bx, 1024.0f - by) - _world->getPosition(), Vec2(cx, 1024.0f - cy) - _world->getPosition());
}

void Presenter::setAimMap(bool on, const Vec2& start, const Vec2& end)
{
    // aim trace (§15) -[BombPath buildPath:endPos:] 0x28060, run on each move: reset the pool (stopAllActions, scale 1,
    // hidden), len = min(|end - start|, 264), step = len / 9, trace i at start + dir * step * i, then activateTrace:
    // Seq(Delay(i * 0.1), callback_OlokBolok = RepeatForever(Seq(ScaleTo(0.05, 1.5), ScaleTo(0.25, 1.0), Delay(1.0)))).
    // Removed at touch end / cancel / swipe timeout (hidden here). start and end in map space.
    const Vec2 d = end - start;
    const float len = d.length();
    if (!on || len <= 0.0f)
    {
        if (_aimOn)
            for (auto t : _aim)
            {
                t->stopAllActions();
                t->setVisible(false);
            }
        _aimOn = false;
        return;
    }
    if (_aimOn && _aimKey[0] == start.x && _aimKey[1] == start.y && _aimKey[2] == end.x && _aimKey[3] == end.y) return;  // no move
    _aimOn = true;
    _aimKey[0] = start.x, _aimKey[1] = start.y, _aimKey[2] = end.x, _aimKey[3] = end.y;
    const Vec2 dir = d / len;
    const float step = std::min(len, 264.0f) / 9.0f;
    for (int i = 0; i < 10; ++i)
    {
        auto t = _aim[i];
        t->stopAllActions();
        t->setScale(1.0f);
        t->setPosition(start + dir * (step * static_cast<float>(i)));
        t->setVisible(true);
        t->runAction(Sequence::create(
            DelayTime::create(static_cast<float>(i) * 0.1f), CallFunc::create([t] {
                t->runAction(ui_util::RepeatForever10::create(Sequence::create(ScaleTo::create(0.05f, 1.5f), ScaleTo::create(0.25f, 1.0f),
                                                                    DelayTime::create(1.0f), nullptr)));
            }),
            nullptr));
    }
}

void Presenter::layoutAim(const Vec2& start, const Vec2& end, const std::function<void(Node*, const Vec2&)>& put) const
{
    // setAimMap's layout, positions only
    const Vec2 d    = end - start;
    const float len = d.length();
    if (!_aimOn || len <= 0.0f) return;
    const Vec2 dir   = d / len;
    const float step = std::min(len, 264.0f) / 9.0f;
    for (int i = 0; i < 10 && i < static_cast<int>(_aim.size()); ++i) put(_aim[i], start + dir * (step * static_cast<float>(i)));
}

const std::vector<ActiveAction>& Presenter::animsOf(uint64_t viewId) const
{
    static const std::vector<ActiveAction> none;
    auto it = _viewIndex.find(viewId);
    return it == _viewIndex.end() ? none : _views[it->second].anims;
}

Node* Presenter::bombSprite(const hom::Game& game) const
{
    for (const auto& en : game.entities())
        if (en->kind == EntityKind::Bomb && !en->destroyed)
        {
            auto it = _vis.find(en->serial);
            if (it != _vis.end() && it->second.main) return it->second.main;
        }
    return nullptr;
}

void Presenter::bombNodes(const hom::Game& game, std::unordered_set<Node*>* out) const
{
    for (const auto& en : game.entities())
        if (en->kind == EntityKind::Bomb && !en->destroyed)
        {
            auto it = _vis.find(en->serial);
            if (it == _vis.end()) continue;
            for (Node* n : {static_cast<Node*>(it->second.root), static_cast<Node*>(it->second.main),
                            static_cast<Node*>(it->second.shadow), static_cast<Node*>(it->second.extra1),
                            static_cast<Node*>(it->second.extra2)})
                if (n) out->insert(n);
        }
}

Presenter::Visual& Presenter::build(hom::Game& game, const hom::Entity& e)
{
    Visual& v = _vis[e.serial];
    v.kind    = e.kind;
    v.root    = Node::create();
    int z     = 2;
    if (e.kind == EntityKind::Cat || e.kind == EntityKind::Cannon) z = 3;
    if (e.kind == EntityKind::Item) z = 4;
    if (e.kind == EntityKind::Warp) z = 1;
    _world->addChild(v.root, z);
    v.lastHp = e.hp;
    auto addSprite = [&](const std::string& f, int zz) -> Sprite* {
        auto sf = frame(f);
        if (!sf) return nullptr;
        auto s = Sprite::createWithSpriteFrame(sf);
        v.root->addChild(s, zz);
        return s;
    };
    const std::string base = e.ref ? e.ref->sprite : std::string();
    switch (e.kind)
    {
    case EntityKind::Bomb:
        v.main   = addSprite("obj_bomb0001.png", 2);
        v.shadow = addSprite("obj_bomb_shadow.png", 1);
        if (v.shadow) v.shadow->setVisible(false);
        v.extra2 = addSprite("obj_bomb_sweat_0001.png", 3);
        if (v.extra2) v.extra2->setVisible(false);
        break;
    case EntityKind::Cat:
    {
        // §5: body, face (with eyes), breathing body, tail
        v.main    = addSprite("obj_cat_idle_body0001.png", 0);
        v.catBody = addSprite("obj_cat_idle_body0002.png", 0);
        v.catTail = addSprite("obj_cat_idle_tail_0001.png", 0);
        v.catFace = Node::create();
        v.catFace->setPosition(e.spr_x - 54.0f, e.spr_y - 8.0f);  // sprite.position + (sf*-27, sf*-4)
        v.root->addChild(v.catFace, 1);
        v.catFaceSpr = Sprite::createWithSpriteFrame(frame("obj_cat_idle_face0001.png"));
        v.catFace->addChild(v.catFaceSpr);
        const Vec2 eyePos[2] = {Vec2(104, 94), Vec2(62, 94)};
        for (int i = 0; i < 2; ++i)
        {
            auto eye = Node::create();
            eye->setPosition(eyePos[i]);
            v.catFaceSpr->addChild(eye);
            v.eyeballs[i] = Sprite::createWithSpriteFrame(frame("obj_cat_idle_eye_yellow.png"));
            v.pupils[i]   = Sprite::createWithSpriteFrame(frame("obj_cat_idle_eye_pupil.png"));
            v.eyelids[i]  = Sprite::createWithSpriteFrame(frame("obj_cat_idle_eye_line0001.png"));
            for (auto s : {v.eyeballs[i], v.pupils[i], v.eyelids[i]})
                s->setFlippedX(i == 1);
            eye->addChild(v.eyeballs[i], 0);
            eye->addChild(v.pupils[i], 1);
            eye->addChild(v.eyelids[i], 2);
            v.eyeballs[i]->setScale(0.9f);
            v.eyelids[i]->setScale(0.9f);
            // CatEye blink: Seq(Delay 0.8, line 1,2,3,4,1 at 0.07 s scaled by 1.3, Delay 0.5) forever
            Vector<SpriteFrame*> fr;
            for (int k : {1, 2, 3, 4, 1}) fr.pushBack(frame(seqFrame("obj_cat_idle_eye_line", k)));
            auto blink = Animate::create(Animation::createWithSpriteFrames(fr, 0.07f * 1.3f));
            v.eyelids[i]->runAction(
                ui_util::RepeatForever10::create(Sequence::create(DelayTime::create(0.8f), blink, DelayTime::create(0.5f), nullptr)));
        }
        // level start: playMocking:NO (laugh x5 = 1 s on the body sprite, face and breathing body hidden)
        v.catFace->setVisible(false);
        v.catBody->setVisible(false);
        v.catBusy = true;
        Vector<SpriteFrame*> laugh;
        for (int k : {1, 2}) laugh.pushBack(frame(seqFrame("obj_cat_laugh", k)));
        auto mock = Repeat::create(Animate::create(Animation::createWithSpriteFrames(laugh, 0.1f)), 5);
        Visual* pv = &v;
        auto opening = Sequence::create(mock, CallFunc::create([pv] { catBeginStateMachine(pv); }), nullptr);
        v.main->runAction(opening);
        break;
    }
    case EntityKind::Item:
    {
        // §6: shadow (+24, -21.33), additive glow, jump loops after a random start delay
        v.main   = addSprite("obj_cheese.png", 2);
        v.shadow = addSprite("obj_cheese_shadow.png", 1);
        v.extra2 = addSprite("effect_paticle_cheese0001.png", 2);
        if (v.extra2) v.extra2->setVisible(false);
        if (v.main)
        {
            v.extra1 = Sprite::createWithSpriteFrame(frame("obj_cheese_alpha.png"));
            v.extra1->setBlendFunc({backend::BlendFactor::SRC_ALPHA, backend::BlendFactor::ONE});
            v.extra1->setOpacity(160);
            v.extra1->setScale(1.2f);
            v.extra1->setPosition(v.main->getContentSize() * 0.5f);
            v.main->addChild(v.extra1, -1);
            // -[Item init...] 0x1aa98..0x1aab8: DelayTime((float)rand() * 2^-31 * 0.7), then callback_start (the
            // core's draw at the same call site, so the same value as the original)
            const float d = static_cast<float>(static_cast<int32_t>(e.item_start_rand)) * 4.65661287e-10f * 0.7f;
            Visual* pv = &v;
            v.main->runAction(Sequence::create(DelayTime::create(d), CallFunc::create([pv] {
                // -[Item callback_start] 0x1a628: [sprite stopAllActions] first (0x1a648): it empties the running target's
                // list inside the action pass, so the sprite's new jump takes its first step next tick, while the glow's and
                // the shadow's (targets added in the pass) step in this one (review 2026-12-01: B24's cause; the earlier
                // deferral of the whole start only imitated it)
                pv->main->stopAllActions();
                pv->extra1->runAction(ui_util::RepeatForever10::create(
                    Sequence::create(ScaleTo::create(0.25f, 1.2f), ScaleTo::create(0.25f, 1.1f), nullptr)));
                pv->main->runAction(ui_util::RepeatForever10::create(JumpBy::create(2.0f, Vec2::ZERO, 5.0f, 4)));
                if (pv->shadow) pv->shadow->runAction(ui_util::RepeatForever10::create(JumpBy::create(2.0f, Vec2::ZERO, -3.0f, 4)));
            }), nullptr));
        }
        break;
    }
    case EntityKind::Cannon:
        v.extra1 = addSprite("obj_cannon_base.png", 1);
        v.main   = addSprite("obj_cannon_empty.png", 2);
        if (v.main)
        {
            // -[Cannon createSprites:] 0x20ff4: sprBombLoading and sprBombAngry, children of sprite at z 3,
            // (cs.w * 0.5, cs.h * 0.5 + sf * -38), opacity 0
            const Size cs = v.main->getContentSize();
            v.bombLoading = Sprite::createWithSpriteFrame(frame("obj_cannon_loading_bomb_0001.png"));
            v.bombAngry   = Sprite::createWithSpriteFrame(frame("obj_cannon_angry_red_0001.png"));
            for (auto o : {v.bombLoading, v.bombAngry})
                if (o) o->setPosition(cs.width * 0.5f, cs.height * 0.5f - 76.0f), o->setOpacity(0), v.main->addChild(o, 3);
            v.extra2 = Sprite::createWithSpriteFrame(frame("obj_cannon_effect_0001.png"));
            v.extra2->setPosition(v.main->getContentSize().width * 0.5f, v.main->getContentSize().height * 0.5f + 86.0f);
            v.extra2->setVisible(false);
            v.main->addChild(v.extra2, 3);
        }
        break;
    case EntityKind::Warp:
        v.main   = addSprite(base + ".png", 2);
        v.extra1 = addSprite("obj_warp_0001.png", 3);
        if (v.extra1) v.extra1->setVisible(false);
        // -[WarpObj initWithWorld:...] 0x1fd70..0x1fe42: spr_Closed[0..1] = "obj_warp_breakdown_01/02.png" at the warp
        // sprite's position and rotation, opacity 0, z 3; -[WarpObj resetPair] fades them in (event warp_closed)
        for (int k = 1; k <= 2; ++k)
            if (auto c = addSprite(StringUtils::format("obj_warp_breakdown_%02d.png", k), 3))
                c->setOpacity(0), v.rail.push_back(c);
        break;
    case EntityKind::Fan:
        v.main = addSprite("obj_fan0001.png", 2);
        if (v.main)
        {
            // -[Entity createSprites:instanceData:] 0x14ce2..0x14d30: sprite runAction CCRepeatForever(CCAnimate(ambient
            // frames)), so each loop lasts whole ticks (review 2026-11-30, scene-graph sweep: a clock formula drifted)
            Vector<SpriteFrame*> fr;
            for (int k = 1; k <= 4; ++k) fr.pushBack(frame(seqFrame("obj_fan", k)));
            v.main->runAction(ui_util::RepeatForever10::create(Animate::create(Animation::createWithSpriteFrames(fr, 0.02f))));
        }
        break;
    case EntityKind::Tesla:
    {
        // §9: beam "obj_teslacoil_light.png", color (60,100,225), additive, hidden; tips "obj_teslacoil_light_tip.png" z 3,
        // opacity 0, color (60,100,225), additive; the lightning node z 1 (below the coils, z 2)
        v.main = addSprite("obj_teslacoil_light.png", 2);
        if (v.main)
        {
            v.main->setBlendFunc({backend::BlendFactor::SRC_ALPHA, backend::BlendFactor::ONE});
            v.main->setColor(Color3B(60, 100, 225));
            v.main->setVisible(false);
        }
        for (auto& tip : v.tips)
        {
            tip.s = addSprite("obj_teslacoil_light_tip.png", 3);
            if (!tip.s) continue;
            tip.s->setBlendFunc({backend::BlendFactor::SRC_ALPHA, backend::BlendFactor::ONE});
            tip.s->setColor(tip.c);
            tip.s->setOpacity(0);
        }
        v.lightning = DrawNode::create();
        v.root->addChild(v.lightning, 1);
        break;
    }
    case EntityKind::Rail:
    {
        v.main = addSprite(base + ".png", 2);
        auto r = addSprite("obj_rail_100.png", 1);
        if (r)
        {
            r->setScaleY(e.inst.scale);
            r->setPosition(e.inst.x, e.inst.y);
            r->setRotation(static_cast<float>(e.inst.rotation));
            v.rail.push_back(r);
        }
        const float half = e.inst.scale * 200.0f * 0.5f;
        for (int k = 0; k < 2; ++k)
        {
            auto t = addSprite("obj_rail_terminal.png", 1);
            if (!t) continue;
            const float s = k == 0 ? 1.0f : -1.0f;
            t->setPosition(e.inst.x + e.dir_x * half * s, e.inst.y + e.dir_y * half * s);
            t->setRotation(k == 0 ? static_cast<float>(e.inst.rotation)
                                  : static_cast<float>((static_cast<int>(e.inst.rotation + 180.0f)) % 360));
            if (k == 1) t->setFlippedX(true);
            v.rail.push_back(t);
        }
        break;
    }
    case EntityKind::Boundary:
        break;
    default:
        v.main = addSprite(hom::entity_frame_name(base, e.ref ? e.ref->frame_count : 1), 2);
        if (!v.main) v.main = addSprite(base + ".png", 2);
        break;
    }
    if (e.kind == EntityKind::Magnet && v.main)
    {
        // -[Forcefield generateForceFieldEffect] 0x22984: "effect_magnet_pull0001.png", hidden, at the sprite's position
        // and rotation, opacity 0x50, blend (SRC_ALPHA, ONE), on the magnet node; its RepeatForever(aniEffectForceField
        // 4 x 0.04) starts at once (0x22c60)
        v.ffEffect = Sprite::createWithSpriteFrame(frame("effect_magnet_pull0001.png"));
        if (v.ffEffect)
        {
            v.ffEffect->setVisible(false);
            v.ffEffect->setOpacity(0x50);
            v.ffEffect->setBlendFunc({backend::BlendFactor::SRC_ALPHA, backend::BlendFactor::ONE});
            v.ffEffect->setPosition(e.spr_x, e.spr_y);
            v.ffEffect->setRotation(e.sprite_rot);
            v.root->addChild(v.ffEffect, 0);
        }
        v.effFresh = !e.born_in_action_pass;  // the init loop's first step: this tick only if built in the action pass
    }
    if (e.kind == EntityKind::Spike && v.main) v.main->setFlippedX(e.flip);
    return v;
}

void Presenter::onEvent(hom::Game& game, const std::string& what, uint64_t serial)
{
    if (what == "guide_load_full" || what == "guide_load_quick")
    {
        // clearStage releases the entities: -[Entity dealloc] 0x15b4c fades every source still held over 0.3 s
        for (const auto& [name, id] : _sources) Audio::fadeOutSfx(id, 0.3f);
        _sources.clear();
        // the bomb tracks are CCMotionStreaks on the tiled map (§4 Track), and clearStage removes the map with cleanup
        // (removeChild:map cleanup:YES): every track ends with the level, retry and Next in place included
        _trackLayer->removeAllChildren();
        _trackBomb = 0;
        _trackNew  = false;
        _streak    = nullptr;
        _streakTwins.clear();
        return;
    }
    if (what == "warp_closed")
    {
        // -[WarpObj resetPair] 0x1f4d0: CCFadeIn 0.3 (0x3e99999a) on spr_Closed[0] and spr_Closed[1]
        auto it = _vis.find(serial);
        if (it != _vis.end())
            for (auto c : it->second.rail) c->runAction(ui_util::FadeIn10::create(0.3f));
        return;
    }
    if (what == "mock_short")
    {
        for (auto& [s, v] : _vis)
            if (v.kind == EntityKind::Cat && v.main)
            {
                // -[Cat callback_playMockingShort] 0x19324 (the core's delay callback, action pass): starts at once
                Visual* pv = &v;
                [this, pv] {
                    if (pv->catBusy) return;
                    pv->catBusy = true;
                    if (pv->catBody) pv->catBody->setVisible(false);  // null when a frame is missing (addSprite)
                    if (pv->catFace) pv->catFace->setVisible(false);
                    Vector<SpriteFrame*> laugh;
                    for (int k : {1, 2}) laugh.pushBack(frame(seqFrame("obj_cat_laugh", k)));
                    pv->main->runAction(Sequence::create(
                        Repeat::create(Animate::create(Animation::createWithSpriteFrames(laugh, 0.1f)), 5),
                        CallFunc::create([pv] { catBeginStateMachine(pv); }),
                        nullptr));
                }();
            }
        return;
    }
    auto it = _vis.find(serial);
    if (it == _vis.end()) return;
    Visual& v = it->second;
    if (!v.main) return;
    if (what == "bounce")
    {
        // §4.5: squash then EaseBackOut back to 1
        v.main->runAction(Sequence::create(ScaleTo::create(0.05f, 0.7f, 1.2f),
                                           EaseBackOut::create(ScaleTo::create(0.3f, 1.0f, 1.0f)), nullptr));
    }
    else if (what == "squash")
    {
        // §7: obstacle squash
        v.main->runAction(Sequence::create(ScaleTo::create(0.05f, 0.6f, 1.3f),
                                           EaseBackOut::create(ScaleTo::create(0.2f, 1.0f, 1.0f)), nullptr));
    }
    else if (what == "eaten")
    {
        // §6: shadow and glow hidden, sprite fades and shrinks, sparkle effect (frames from the core's "effect_cheese")
        if (v.shadow) v.shadow->setVisible(false);
        if (v.extra1) v.extra1->setVisible(false);
        v.main->stopAllActions();
        v.main->runAction(Spawn::create(ui_util::FadeOut10::create(0.2f), ScaleBy::create(0.2f, 0.3f), nullptr));
    }
    else if (what == "cat_die")
    {
        v.catBusy = true;
        if (v.catFace) v.catFace->setVisible(false);
        if (v.catBody) v.catBody->setVisible(false);
        if (v.catTail) v.catTail->setVisible(false);
        v.main->stopAllActions();
        Vector<SpriteFrame*> die;
        for (int k = 1; k <= 6; ++k) die.pushBack(frame(seqFrame("obj_cat_die", k)));
        v.main->runAction(Animate::create(Animation::createWithSpriteFrames(die, 0.08f)));
    }
    else if (what == "roll")
    {
        v.rolledOnce = true;
    }
    else if (what == "stop_moving")
        v.stopMoved = true;
    else if (what == "ff_cone_first" && v.kind == EntityKind::Magnet)
        v.ffEvents.push_back('E');
    else if (what == "ff_cone_empty" && v.kind == EntityKind::Magnet)
        v.ffEvents.push_back('L');
    // addNewTrack (§4 Track): rollBomb: 0x16e8c, a solid bounce 0x176f4, warpNow; the old streak stops getting points
    if (what == "roll" || what == "bounce" || what == "new_track" || what == "track_hit")
    {
        _trackBomb = serial;
        _trackNewCount = _trackNew ? _trackNewCount + 1 : 1;  // addNewTrack calls this tick
        _trackNew  = true;
    }
}

void Presenter::updateEntity(hom::Game& game, const hom::Entity& e, Visual& v, float dt)
{
    float bx = 0, by = 0, ang = 0;
    const bool hasBody = game.body_pose(&e, &bx, &by, &ang);
    const bool movable = e.ref && e.ref->weight > 0.0f;
    // position: movable bodies follow the body; static ones sit at their sprite position
    const float x = movable && hasBody ? bx : e.spr_x;
    const float y = movable && hasBody ? by : e.spr_y;
    auto place = [&](Sprite* s) {
        // an Item never moves: its sprite and shadow run RepeatForever(CCJumpBy) (callback_start 0x1a628), which a
        // per-frame setPosition would fight (cocos2d 1.0 JumpBy is absolute, AX_ENABLE_STACKABLE_ACTIONS=0); placed once at build
        // a static obstacle's decreaseHP shake moves its sprite by actions (the original syncs only movable bodies' sprites)
        if (s && s == v.main && !movable && v.main->getActionByTag(kShakeTag)) return;
        if (s && !(e.kind == EntityKind::Item && v.placed)) s->setPosition(x, y);
    };
    place(v.main);
    place(v.shadow);
    switch (e.kind)
    {
    case EntityKind::Bomb:
    {
        const bool hidden = e.cur_status == 5 || e.cur_status == 6;
        v.main->setVisible(!hidden);
        // readyToWarpIn (status 5) hides sprite and shadow; the cannon's Bomb update (status 6, 0x17b90) hides the sprite only
        // (review 2026-12-01: the shadow stayed under a loaded cannon in the original)
        if (v.shadow) v.shadow->setVisible(e.cur_status != 5 && e.cur_status >= 1);
        // §2 rolling (-[Bomb setRealPos:] 0x17784): frame per 0.12668 m rolled, heading eases 1/5 per tick toward the
        // motion direction; last_realPos starts at (0,0) and only follows a moving bomb, so the first roll jumps.
        // A cannon bomb has no ani_Rolling (nil at 0x17b88): setRealPos returns early and the sprite keeps the
        // cannon's rotation set by launchCannonBomb (0x167b0), with the fire loop started there (0x16808).
        // ani_Rolling keeps running through a warp (status 5): its frame steps and setRealPos (when the body moves) go on
        // (review 2026-12-01: a float32 replay of the original's formula matched the oracle only with them)
        const bool rolling = (e.cur_status == 3 || e.cur_status == 4 || e.cur_status == 5 || e.cur_status == 7) && v.rolledOnce;
        if (e.cannon_launched)
        {
            if (v.fireT < 0.0f)
            {
                v.fireT = 0.0f;
                v.main->setRotation(e.launch_rot);
            }
            else
                v.fireT += dt;
            setFrame(v.main, frame(seqFrame("obj_bomb_fire_", static_cast<int>(v.fireT / 0.01f) % 4 + 1)));
        }
        else if (rolling)
        {
            // one tick, in the original's order (review 2026-11-30): the action manager runs before Layer_Game update:,
            // so -[CCMyAnimate update:] 0x18724 first steps the frames with bomb_speed as it was, then Layer_Game update:
            // 0x11254..0x1126e calls setRealPos: with the body position (metres), only while |linear velocity| > FLT_EPSILON;
            // updateVelocity: 0x1883c adds the step to bomb_speed, or sets bomb_speed = 0 for a step of 0.01 or less
            const int n = static_cast<int>(v.rollDist / 0.126677126f);
            v.rollDist += static_cast<float>(n) * -0.126677126f;
            v.rollFrame = (v.rollFrame + n + 31) % 31;
            setFrame(v.main, frame(seqFrame("obj_bomb", v.rollFrame + 1)));
            float px = 0, py = 0, speed = 0;
            if (game.body_motion(&e, &px, &py, &speed) && speed > 1.1920929e-07f)
            {
                const float ddx = px - v.lastX, ddy = py - v.lastY;
                v.lastX = px;
                v.lastY = py;
                const float len = sqrtf(ddx * ddx + ddy * ddy);
                if (len > 0.01f)
                {
                    float a = atanf(ddx / ddy) * 57.2957802f;
                    if (ddy < 0)
                    {
                        int ai = std::abs(static_cast<int>(a));
                        a      = static_cast<float>(ddx >= 0 ? 180 - ai : ai + 180);
                    }
                    v.rollDist += len;
                    float cur  = fmodf(v.main->getRotation(), v.main->getRotation() <= 0 ? -360.0f : 360.0f);
                    float diff = a - cur;
                    if (diff > 180) diff += -360;
                    if (diff < -180) diff += 360;
                    v.main->setRotation(cur + diff / 5.0f);
                }
                else
                    v.rollDist = 0.0f;
            }
        }
        else
        {
            const std::vector<ActiveAction>& a = animsOf(e.serial * 4);  // the entity's running actions (snapshot)
            if (auto g = find_anim(a, "effect_bomb_gen"))
                setFrame(v.main, frame(seqFrame("effect_bomb_gen", anim_index(g->t, 18) + 1)));
            else if (auto b = find_anim(a, "ani_blinking"))
                setFrame(v.main, frame(seqFrame("obj_bomb_blink_", anim_index(b->t, 4) + 1)));
            else if (e.cur_status >= 1)
                setFrame(v.main, frame("obj_bomb_idle_0001.png"));
        }
        // -[Bomb stopMoving] 0x178b0 (readyToWarpIn at the warp entry, -[Bomb update:] at the warp exit and the cannon
        // load) ends with [ani_Rolling updateVelocity:(0,0)]: a step of 0 sets bomb_speed = 0. At the entry it runs inside
        // the world step (the body is static, so this tick's setRealPos is skipped); at the exit and the load it runs in
        // Bomb update:, after Layer_Game's setRealPos. Either way the next frame step starts from 0 (review 2026-12-01: the
        // rolling frame ran one ahead on scattered ticks after warps; the ~0.005 m remainder was this reset missing)
        if (v.stopMoved)
        {
            v.rollDist  = 0.0f;
            v.stopMoved = false;
        }
        // sweat (§4.6): -[Bomb update_1Sec] 0x17d76 adds spr_Sweat to the Bomb node (z 2) once remainTime <= 3 and
        // starts its RepeatForever(CCAnimate) there (0x17da6); nothing hides it again, so it stays until the bomb goes
        if (v.extra2)
        {
            if (v.sweatT < 0.0f && e.sec_timer && e.remain_time <= 3.0f) v.sweatT = 0.0f;
            else if (v.sweatT >= 0.0f) v.sweatT += dt;
            v.extra2->setVisible(v.sweatT >= 0.0f);
            v.extra2->setPosition(x, y);
            if (v.sweatT >= 0.0f) setFrame(v.extra2, frame(seqFrame("obj_bomb_sweat_", static_cast<int>(v.sweatT / 0.05f) % 3 + 1)));
        }
        break;
    }
    case EntityKind::Cat:
    {
        for (auto s : {v.catBody, v.catTail}) if (s) s->setPosition(x, y);
        // tail: the core's ani_wagging (tail frames 1,2,3,4,5,6,1)
        const std::vector<ActiveAction>& a = animsOf(e.serial * 4);  // the entity's running actions (snapshot)
        if (v.catTail && v.catTail->isVisible())
        {
            static const int tail[7] = {1, 2, 3, 4, 5, 6, 1};
            const ActiveAction* w = find_anim(a, "ani_wagging");
            setFrame(v.catTail, frame(seqFrame("obj_cat_idle_tail_", w ? tail[anim_index(w->t, 7)] : 1)));
        }
        // gaze (§5 gazeMouse / lookAt)
        // b = gameLayer.posBomb, kept after the bomb is gone; (0,0) returns (review 2026-12-01: the port gazed at the live body
        // and stopped when it died, so the pupils kept the tick before the burst)
        float px = 0, py = 0;
        game.pos_bomb(&px, &py);
        const bool bombSeen = !(px == 0.0f && py == 0.0f);
        if (bombSeen && v.catFaceSpr)
        {
            const float maxd = 640.0f;
            float d          = std::min(sqrtf((px - x) * (px - x) + (py - y) * (py - y)), maxd);
            float k          = std::max(0.9f, 1.0f - d / maxd + 0.6f);
            for (int i = 0; i < 2; ++i)
            {
                float dx = px - (x - 120.0f), dy = py - y;
                const float n = sqrtf(dx * dx + dy * dy);
                if (n > 0) dx /= n, dy /= n;
                v.pupils[i]->setPosition(dx * 3.3f * k * 2.4f, dy * 3.3f * k * 2.1333334f);
                v.eyeballs[i]->setScale(k);
                v.eyelids[i]->setScale(k);
            }
            const int s = static_cast<int>(d / ((maxd * 0.5f) / 5.0f));
            const int f = s >= 8 ? 1 : (s == 7 ? 2 : (s == 6 ? 3 : 4));
            setFrame(v.catFaceSpr, frame(seqFrame("obj_cat_idle_face", f)));
        }
        break;
    }
    case EntityKind::Item:
    {
        if (v.shadow && !e.is_eaten && !v.placed) v.shadow->setPosition(x + 24.0f, y - 21.333334f);
        v.placed = true;
        // the snapshot omits an eaten Item, but its sprCheeseEffect runs from that moment (review 2026-11-30: read from the
        // snapshot only, the sparkle never showed)
        std::vector<ActiveAction> a;
        game.entity_actions(e, &a);
        if (v.extra2)
        {
            const ActiveAction* c = find_anim(a, "effect_cheese");
            // collisionDetectedWithSensor: 0x1a952..0x1a960: sprCheeseEffect setVisible YES (first frame) at once, its
            // animation from the next tick; hidden again by callback_remove (review 2026-11-30, scene-graph sweep)
            if (c) v.sparkleSeen = true;
            const bool show = c != nullptr || (e.is_eaten && !v.sparkleSeen);
            v.extra2->setVisible(show);
            v.extra2->setPosition(x, y + 25.0f);
            if (show) setFrame(v.extra2, frame(c ? seqFrame("effect_paticle_cheese", anim_index(c->t, 10) + 1) : std::string("effect_paticle_cheese0001.png")));
        }
        break;
    }
    case EntityKind::Simple:
    case EntityKind::Wall:
    case EntityKind::Fragment:
    case EntityKind::Brick:
    {
        if (!v.main) break;
        if (movable) v.main->setRotation(static_cast<float>(static_cast<int>(ang)));
        else if (!v.main->getActionByTag(kShakeTag)) v.main->setRotation(v.shaken ? 0.0f : static_cast<float>(e.inst.rotation));
        const std::vector<ActiveAction>& a = animsOf(e.serial * 4);  // the entity's running actions (snapshot)
        if (e.kind == EntityKind::Fragment)
        {
            const ActiveAction* f = find_anim(a, "fade_out");
            v.main->setOpacity(f ? static_cast<uint8_t>(255.0f * (1.0f - f->t)) : 255);
        }
        if (e.kind == EntityKind::Simple && e.hp != v.lastHp && e.hp >= 1 && e.ref)
        {
            // decreaseHP (§7): frame "<sprite minus 3 chars>_%02d.png", then a shake back to rotation 0
            const std::string s = e.ref->sprite;
            const std::string nf = StringUtils::format("%s_%02d.png", s.substr(0, s.size() - 3).c_str(), e.hp);
            if (auto sf = frame(nf)) v.main->setSpriteFrame(sf);
            v.lastHp = e.hp;
            // -[SimpleObj decreaseHP] 0x1b82e..0x1ba10, on the new sprite: Seq of five Spawn(MoveTo(0.02, p + o_i), RotateTo(0.02,
            // r_i)), o = (5,5), (-4,-4), (3,3), (-2,-2), (0,0), r = 8, -8, 5, -5, 0, p = the sprite position then. CCMoveTo rounds
            // (RoundedUpdate) and RotateTo is absolute: a static obstacle ends at rotation 0. Started in the update pass
            // (collision), first step next tick. Review 2026-12-01: was interpolated by hand, unrounded (0.5 px off).
            const Vec2 p = Vec2(x, y);
            v.main->stopActionByTag(kShakeTag);
            auto sp = [&](float o, float r) {
                return Spawn::create(ui_util::MoveTo10::create(0.02f, p + Vec2(o, o)), RotateTo::create(0.02f, r), nullptr);
            };
            auto shake = Sequence::create(sp(5, 8), sp(-4, -8), sp(3, 5), sp(-2, -5), sp(0, 0), nullptr);
            shake->setTag(kShakeTag);
            v.main->runAction(shake);
            v.shaken = true;
        }
        if (e.kind == EntityKind::Brick)
        {
            float sx = v.scaleX, sy = v.scaleY;
            if (!find_anim(a, "scale_to")) v.scaleToSeen = false;
            if (auto i = find_anim(a, "elastic_in_scale"))
            {
                const float k = elastic_in(i->t);
                sx = 1 + 0.3f * k, sy = 1 - 0.1f * k;
            }
            else if (auto o = find_anim(a, "elastic_out_scale"))
            {
                const float k = elastic_out(o->t);
                sx = 1.3f - 0.3f * k, sy = 0.9f + 0.1f * k;
            }
            else if (auto h = find_anim(a, "scale_to"))
            {
                // hit 0x1bdb0: ScaleTo(0.05, 0.7, 1.2) from the current (elastic) scale
                if (!v.scaleToSeen) v.scaleToSeen = true, v.scaleFromX = v.scaleX, v.scaleFromY = v.scaleY;
                sx = v.scaleFromX + (0.7f - v.scaleFromX) * h->t, sy = v.scaleFromY + (1.2f - v.scaleFromY) * h->t;
            }
            else if (find_anim(a, "ani_fragged"))
                sx = 0.7f, sy = 1.2f;  // the fracture plays at the ScaleTo's end scale
            else if (!find_anim(a, "elastic_in_scale") && !find_anim(a, "elastic_out_scale"))
                sx = v.scaleX, sy = v.scaleY;
            if (auto fr = find_anim(a, "ani_fragged"))
                setFrame(v.main, frame(seqFrame("obj_fragile_bounce_100x50_01_fracture", anim_index(fr->t, 4) + 1)));
            v.main->setScale(sx, sy);
            v.scaleX = sx, v.scaleY = sy;
        }
        break;
    }
    case EntityKind::Cannon:
    {
        if (v.extra1) v.extra1->setPosition(x, y);
        if (!v.main) break;
        v.main->setRotation(e.sprite_rot);
        std::string f = "obj_cannon_empty.png";
        if (e.cannon_state == 3) f = "obj_cannon_loaded.png";
        const std::vector<ActiveAction>& a = animsOf(e.serial * 4);  // the entity's running actions (snapshot)
        if (auto l = find_anim(a, "obj_cannon_loading")) f = seqFrame("obj_cannon_loading_", anim_index(l->t, 3) + 1);
        // state changes: 3 = callback_Loaded (0x2077c: sprBombAngry Seq(CCFadeIn 5.4, aniBombAngry)); 3 -> 0 = shotBomb
        // (0x20c4a: sprite runs "obj_cannon_launch_" 3 x 0.075 then callback_Launched sets the empty frame;
        // 0x20d08..0x20d3e: both overlays stop at opacity 0)
        if (e.cannon_state != v.lastCannonState)
        {
            if (e.cannon_state == 3) v.angryT = 0.0f, v.ign = Visual::MagAnim{};  // aniIgnition loop starts (new target: steps now)
            if (e.cannon_state == 0 && v.lastCannonState == 3) v.launchT = 0.0f, v.angryT = -1.0f;
            v.lastCannonState = e.cannon_state;
        }
        if (v.launchT >= 0.0f)
        {
            if (v.launchT < 0.225f) f = seqFrame("obj_cannon_launch_", std::min(2, static_cast<int>(v.launchT / 0.075f)) + 1);
            else v.launchT = -1.0f;
            if (v.launchT >= 0.0f) v.launchT += dt;
        }
        setFrame(v.main, frame(f));
        if (v.bombLoading)
        {
            // callback_LoadBomb 0x20978: opacity 255, aniBombLoading (4 x 0.05); callback_Loaded 0x2060c: opacity 0
            const ActiveAction* bl = find_anim(a, "ani_bomb_loading");
            v.bombLoading->setOpacity(bl ? 255 : 0);
            // a CCAnimate restores its original frame when it ends (restoreOriginalFrame YES): back to 0001
            setFrame(v.bombLoading, frame(seqFrame("obj_cannon_loading_bomb_", bl ? anim_index(bl->t, 4) + 1 : 1)));
        }
        if (v.bombAngry)
        {
            if (v.angryT >= 0.0f)
            {
                // CCFadeIn 5.4 (0x40accccd) from 0, then CCAnimate 4 x 0.15 (restoreOriginalFrame: back to frame 1)
                v.bombAngry->setOpacity(static_cast<uint8_t>(static_cast<int>(std::min(1.0f, v.angryT / 5.4f) * 255.0f)));
                const float at = v.angryT - 5.4f;
                const int fi   = (at >= 0.0f && at < 0.6f) ? static_cast<int>(at / 0.15f) + 1 : 1;
                setFrame(v.bombAngry, frame(seqFrame("obj_cannon_angry_red_", fi)));
                v.angryT += dt;
            }
            else
                v.bombAngry->setOpacity(0);
        }
        if (v.extra2)
        {
            v.extra2->setVisible(e.ignition_visible);
            if (e.ignition_visible)
            {
                // RepeatForever(aniIgnition 3 x 0.03) from callback_Loaded, cocos2d 1.0 step rules (firstTick elapsed 0, a
                // finished loop restarts at 0: 6 ticks f1 f1 f2 f2 f3 f3; review 2026-12-01, was a continuous modulo)
                if (v.ign.first) v.ign.first = false, v.ign.e = 0.0f;
                else v.ign.e += dt;
                v.ign.idx = std::min(2, static_cast<int>(std::min(1.0f, v.ign.e / 0.09f) * 3.0f));
                if (v.ign.e >= 0.09f) v.ign.e = 0.0f, v.ign.idx = 0;
                setFrame(v.extra2, frame(seqFrame("obj_cannon_effect_", v.ign.idx + 1)));
            }
        }
        break;
    }
    case EntityKind::Warp:
    {
        if (v.main) v.main->setRotation(static_cast<float>(e.inst.rotation));
        const std::vector<ActiveAction>& a = animsOf(e.serial * 4);  // the entity's running actions (snapshot)
        if (v.extra1)
        {
            const ActiveAction* in  = find_anim(a, "ani_ReadyInOut");
            const ActiveAction* out = find_anim(a, "ani_ReadyInOut reverse");
            v.extra1->setVisible(in || out);
            v.extra1->setPosition(x, y);
            v.extra1->setRotation(static_cast<float>(e.inst.rotation));
            if (in) setFrame(v.extra1, frame(seqFrame("obj_warp_", anim_index(in->t, 7) + 1)));
            if (out) setFrame(v.extra1, frame(seqFrame("obj_warp_", 7 - anim_index(out->t, 7))));
        }
        for (auto c : v.rail)  // spr_Closed[0..1]: the warp sprite's position and rotation
            c->setPosition(x, y), c->setRotation(static_cast<float>(e.inst.rotation));
        break;
    }
    case EntityKind::Fan:
        if (v.main)
        {
            v.main->setRotation(static_cast<float>(e.inst.rotation));  // the spin: the ambient loop started in build
        }
        break;
    case EntityKind::Magnet:
    case EntityKind::Spike:
    case EntityKind::Rail:
        if (v.main) v.main->setRotation(e.kind == EntityKind::Rail ? static_cast<float>(e.inst.rotation) : e.sprite_rot);
        if (e.kind == EntityKind::Magnet && v.main)
        {
            // first object in (0x1b218, object count 1): sprite RepeatForever(aniPulling 4 x 0.02), effect visible +
            // RepeatForever(self->aniEffectForceField) (0x1b2aa: ivar via 0x120700 -> Forcefield.aniEffectForceField), the
            // same CCAnimate the init loop wraps (generateForceFieldEffect 0x22c22); last object out (0x1b110): sprite
            // stopAllActions + "obj_magnet_idle.png", effect hidden + stopAllActions (the init loop too).
            // cocos2d 1.0 semantics, stepped here: a CCAnimate's first step after startWithTarget has elapsed 0 (firstTick),
            // later ones add dt; frame (uint)(t * 4); CCRepeatForever restarts a finished inner action with startWithTarget +
            // step(diff) = elapsed 0 (overshoot dropped), and its own startWithTarget restarts the inner one.
            // One inner action, two loops: while the init loop is alive both step the same CCAnimate each tick (double
            // speed), and the entry loop's start resets it. Once a last-object-out stopped everything, later entries run the
            // entry loop alone (single speed). Review 2026-12-01: ce07 measured single speed (an entry after a last-out);
            // ce15, ce16, ce19 and sw18 the double speed (the level's first entry); one model for both.
            auto stepAnim = [dt](Visual::MagAnim& m, float dur) {
                if (m.first) m.first = false, m.e = 0.0f;
                else m.e += dt;
                const bool done = m.e >= dur;
                m.idx = std::min(3, static_cast<int>(std::min(1.0f, m.e / dur) * 4.0f));
                if (done) m.e = 0.0f, m.idx = 0;  // restarted, update(0)
            };
            // action pass: the loops started before this tick
            if (v.pullOn) stepAnim(v.pull, 0.08f), setFrame(v.main, frame(seqFrame("obj_magnet_action", v.pull.idx + 1)));
            if (v.effFresh) v.effFresh = false;
            else if (v.effInitOn) stepAnim(v.eff, 0.16f), v.effShown = v.eff.idx;
            if (v.effEntryOn) stepAnim(v.eff, 0.16f), v.effShown = v.eff.idx;  // the same CCAnimate, later in the list
            // update pass (contact callbacks in the world step, Forcefield update: after it), in the core's call order:
            // first object in (0x1b218) / a leave that returned 0 (0x1b110, also for a member never in the cone)
            for (char c : v.ffEvents)
                if (c == 'E')
                {
                    v.pullOn = true, v.pull = Visual::MagAnim{};  // sprite RepeatForever(aniPulling): first step next tick
                    v.effEntryOn = true, v.eff.first = true, v.eff.e = 0.0f;  // restarts the shared CCAnimate; first step next tick
                    v.ffActive = true;
                }
                else
                {
                    v.pullOn = false;
                    setFrame(v.main, frame("obj_magnet_idle.png"));
                    v.effInitOn = v.effEntryOn = false;  // effect stopAllActions: the init loop too
                    v.ffActive = false;
                }
            v.ffEvents.clear();
            const bool active = v.ffActive;
            if (v.ffEffect)
            {
                v.ffEffect->setVisible(active);
                setFrame(v.ffEffect, frame(seqFrame("effect_magnet_pull", v.effShown + 1)));
            }
        }
        if (e.kind == EntityKind::Spike && v.main)
        {
            // hit 0x217e6: scale 0.93 (0x3f6e147b), then EaseBackOut(CCScaleToHoM 0.2, 1.0) (the core's spike_scale)
            const std::vector<ActiveAction>& a = animsOf(e.serial * 4);  // the entity's running actions (snapshot)
            const ActiveAction* sc = find_anim(a, "spike_scale");
            v.main->setScale(sc ? 0.93f + (1.0f - 0.93f) * back_out(sc->t) : 1.0f);
        }
        break;
    case EntityKind::Tesla:
    {
        // §9: coils at their fixtures (snapshot; view k 1 = coil 0 = GetCoilPosition p0), rotation coil 0:
        // ((int)rot + 180) % 360, coil 1: rot (0x1e5c8..0x1e636)
        const hom::EntityView* coilView[2] = {nullptr, nullptr};
        for (const auto& vw : _views)
        {
            if (vw.id == e.serial * 4 + 1 || vw.id == e.serial * 4 + 2)
            {
                const int k = static_cast<int>(vw.id - e.serial * 4);
                coilView[k - 1] = &vw;
                if (static_cast<int>(v.rail.size()) < k)
                {
                    auto c = Sprite::createWithSpriteFrame(frame("obj_teslacoil.png"));
                    v.root->addChild(c, 2);
                    v.rail.push_back(c);
                }
                v.rail[k - 1]->setPosition(vw.x, vw.y);
                // -[TeslaCoil initWithWorld:] 0x1e5ba: the Tesla sprite's own rotation (the level integer), not the body
                // angle's round trip (that truncates 31, 62, 117 ... to one degree less; review 2026-11-30)
                v.rail[k - 1]->setRotation(k == 1 ? static_cast<float>((static_cast<int>(e.sprite_rot) + 180) % 360) : e.sprite_rot);
            }
        }
        const bool emitStart = e.tesla_visible && !v.teslaOn;
        v.teslaOn = e.tesla_visible;
        // tips: chargeTesla Spawn(TintTo 0.12 (70,115,255), FadeOut 0.12, ScaleTo(0.12, 0.5)), then [Delay], Spawn(TintTo
        // white, CCBlink(dur, (uint)(dur * 15)), FadeIn dur, ScaleTo(dur, 1.2)); emitTesla: stop, white, opacity 255, visible
        for (int i = 0; i < 2; ++i)
        {
            auto& tip = v.tips[i];
            if (!tip.s) continue;
            // chargeTesla runs two actions on each tip: Spawn(TintTo, FadeOut, ScaleTo 0.5) over 0.12 s and Seq([Delay], CallFunc,
            // Spawn(TintTo white, Blink, FadeIn, ScaleTo 1.2)). Both step every tick in the order they were run (the ramp's
            // last); each TintTo / ScaleTo takes its start value when it starts (review 2026-12-01: only the last-listed action
            // was applied, so during a ramp's delay the 0.12 s fade-out never showed)
            const hom::ActiveAction *aOut = nullptr, *aIn = nullptr;
            if (coilView[i])
                for (const auto& x : coilView[i]->anims)
                {
                    if (x.what == "tip_spawn_out") aOut = &x;
                    if (x.what == "tip_spawn_in") aIn = &x;
                }
            auto lerpC = [](Color3B from, Color3B to, float t) {
                return Color3B(static_cast<uint8_t>(from.r + (to.r - from.r) * t), static_cast<uint8_t>(from.g + (to.g - from.g) * t),
                               static_cast<uint8_t>(from.b + (to.b - from.b) * t));
            };
            auto applyOut = [&](float t) {
                tip.c  = lerpC(tip.outC0, Color3B(70, 115, 255), t);
                tip.op = 255.0f * (1.0f - t);
                tip.sc = tip.outSc0 + (0.5f - tip.outSc0) * t;
            };
            auto applyIn = [&](float t, float duration) {
                tip.c                = lerpC(tip.inC0, Color3B(255, 255, 255), t);
                const unsigned times = static_cast<unsigned>(duration * 15.0f);
                const float slice    = 1.0f / static_cast<float>(times);
                tip.vis              = fmodf(t, slice) > slice / 2.0f;  // cocos2d 1.0 CCBlink update:
                tip.op               = 255.0f * t;
                tip.sc               = tip.inSc0 + (1.2f - tip.inSc0) * t;
            };
            if (aOut)
            {
                if (!tip.outOn || aOut->t < tip.outT) tip.outC0 = tip.c, tip.outSc0 = tip.sc;  // started (again)
                tip.outOn = true;
                tip.outT  = aOut->t;
                applyOut(aOut->t);
            }
            else if (tip.outOn)
            {
                tip.outOn = false;  // ended between two frames: its update(1)
                if (!emitStart) applyOut(1.0f);
            }
            if (aIn)
            {
                if (!tip.inOn || aIn->t < tip.inT) tip.inC0 = tip.c, tip.inSc0 = tip.sc;
                tip.inOn  = true;
                tip.inT   = aIn->t;
                tip.inDur = aIn->duration;
                applyIn(aIn->t, aIn->duration);
            }
            else if (tip.inOn)
            {
                // gone: it ended (its update(1)), or emitTesla (update pass) stopped it after this tick's step in the action pass
                tip.inOn = false;
                applyIn(emitStart ? std::min(1.0f, tip.inT + dt / tip.inDur) : 1.0f, tip.inDur);
            }
            if (emitStart)
            {
                tip.c   = Color3B::WHITE;
                tip.op  = 255.0f;
                tip.vis = true;
            }
            if (coilView[i]) tip.s->setPosition(coilView[i]->x, coilView[i]->y);
            tip.s->setColor(tip.c);
            tip.s->setOpacity(static_cast<uint8_t>(tip.op));
            tip.s->setScale(tip.sc);
            tip.s->setVisible(tip.vis);
        }
        // beam: emitTesla visible YES + RepeatForever(CCBlink(1.0, 15)); chargeTesla hides it
        // emitTesla sets visible YES and runs the blink from Tesla's update (update pass): its first step is the next tick, with
        // elapsed 0 (firstTick); CCRepeatForever 1.0 restarts a finished CCBlink with step(diff), which firstTick turns into
        // elapsed 0 again (the overshoot is dropped) and update(0) hides the beam that tick (review 2026-12-01)
        if (v.main)
        {
            const float slice = 1.0f / 15.0f;
            bool vis = false;
            if (emitStart)
                vis = true, v.beamStarted = false;
            else if (e.tesla_visible)
            {
                if (!v.beamStarted) v.beamStarted = true, v.beamTime = 0.0f;
                else v.beamTime += dt;
                const float t = std::min(1.0f, v.beamTime / 1.0f);
                vis = fmodf(t, slice) > slice / 2.0f;
                if (v.beamTime >= 1.0f) v.beamTime = 0.0f, vis = false;  // done: restarted, update(0)
            }
            v.main->setVisible(vis);
            v.main->setRotation(static_cast<float>(e.inst.rotation));
            v.main->setScale(e.inst.scale * 2.3f, 2.0f * (100.0f / 50.0f) * e.inst.scale * 2.0f);
        }
        // lightning: -[Tesla draw] / -[Lightning drawLightning] 0x1d2e0 from p0 to p1 with this frame's rand() seed,
        // displacement (int)(scale * sf * 30), min 4, detail 35; each leaf a 5 px (70,115,255,196) and a 2 px white line
        v.lightning->clear();
        v.lightning->setVisible(e.tesla_visible);  // the tag-100 Tesla node: visible NO at init and in chargeTesla, YES in emitTesla
        if (e.tesla_visible && coilView[0] && coilView[1])
        {
            std::function<void(Vec2, Vec2, float, float, uint32_t)> bolt = [&](Vec2 a, Vec2 b, float disp, float detail, uint32_t seed) {
                Vec2 mid = (a + b) * 0.5f;
                if (disp < 4.0f)
                {
                    v.lightning->drawLine(a, b, Color4F(70 / 255.0f, 115 / 255.0f, 1.0f, 196 / 255.0f), 5.0f);
                    v.lightning->drawLine(a, b, Color4F::WHITE, 2.0f);
                    return;
                }
                const uint32_t s1 = seed * 1103515245u + 12345u, s2 = s1 * 1103515245u + 12345u;
                mid.x += (static_cast<float>(((s1 >> 16) & 0x7fff) % 101) / 100.0f - 0.5f) * detail;
                mid.y += (static_cast<float>(((s2 >> 16) & 0x7fff) % 101) / 100.0f - 0.5f) * detail;
                bolt(a, mid, disp / 2.0f, detail * 0.5f, s2);
                bolt(b, mid, disp / 2.0f, detail * 0.5f, s2);
            };
            bolt(Vec2(coilView[0]->x, coilView[0]->y), Vec2(coilView[1]->x, coilView[1]->y),
                 static_cast<float>(static_cast<int>(e.inst.scale * 2.0f * 30.0f)), 35.0f, e.lightning_seed);
        }
        break;
    }
    default:
        break;
    }
}

void Presenter::update(hom::Game& game, float dt, bool stepAlso)
{
    _time += dt;
    game.snapshot(&_views);
    _viewIndex.clear();  // id -> view, built once per tick (audit 2026-12-01: each entity scanned and copied every view)
    for (size_t i = 0; i < _views.size(); ++i) _viewIndex[_views[i].id] = i;
    // generateFragments: 0xc4a4..0xc5c4: CCRipple3D(position (bomb.x, bomb.y + map.position.y): the map's x offset is
    // not added, radius 180 * csf, waves 1, amplitude 80 * csf, grid 16 x 12, 0.3 s), then CCStopGrid, on Layer_Game
    for (const auto& r : game.take_ripples())
        if (auto grid = dynamic_cast<NodeGrid*>(_world->getParent()))
            grid->runAction(Sequence::create(Ripple3D::create(0.3f, Size(16, 12), Vec2(r.first, r.second + _world->getPositionY()),
                                                              180.0f, 1, 80.0f),
                                             StopGrid::create(), nullptr));
    auto handle = [&](const hom::Game::VisualEvent& ev) {
        if (ev.what == "track_stop" && ev.serial == _trackBomb)
        {
            // streak_Track = nil: the old streak gets no more points and fades out where it is
            _trackBomb = 0;
            _trackNew  = false;
            _streak    = nullptr;
        _streakTwins.clear();
        }
        if (ev.what == "new_track") _trackStart = Vec2(ev.x, ev.y), _trackStartSet = true;
        if (ev.what == "sprite_rot")  // -[Entity SetRotation:applyToBody:] on a bomb: its sprite takes the core's rotation
        {
            auto vit = _vis.find(ev.serial);
            if (vit != _vis.end() && vit->second.main)
                for (const auto& en : game.entities())
                    if (en->serial == ev.serial)
                    {
                        vit->second.main->setRotation(en->sprite_rot);
                        // ...and the shadow (0x159e2: if (sprite_shadow) sprite_shadow.rotation = r); nothing turns it back
                        // (review 2026-12-01: after a warp the original's shadow offset turns with it)
                        if (vit->second.shadow) vit->second.shadow->setRotation(en->sprite_rot);
                    }
        }
        onEvent(game, ev.what, ev.serial);
        if (eventHook) eventHook(game, ev.what, ev.serial);
    };
    // The pass an action starts in decides its first step (cocos2d 1.0: CCActionManager runs before Layer_Game update:
    // and visits targets added during its pass): started before or inside the action pass (touch handling, action
    // callbacks such as the level build, callback_spawnBomb, callback_playMockingShort) -> first step this tick; started
    // in the update pass (world step, entity updates) -> next tick. The port starts every action after Axmol's pass, so
    // what the original starts early is handled first and given one zero-time step (it re-applies the same time to
    // actions already running). Measured on the oracle (scene-graph trace, 2026-11-30, B24/B25).
    auto events = game.take_events();
    size_t ei   = 0;
    bool step   = stepAlso;
    for (; ei < events.size() && !events[ei].update_pass; ++ei) handle(events[ei]), step = true;
    for (const auto& e : game.entities())
        if (!e->destroyed && e->kind != EntityKind::Boundary && e->born_in_action_pass && !_vis.count(e->serial))
            build(game, *e), step = true;
    if (step) Director::getInstance()->getActionManager()->update(0.0f);
    // fireworks the core emitted this tick, built as the original builds them (cannon_spec 5, 6), on the tiled map. Both come
    // from scheduled update: methods (Cannon 0x203a2, Bomb), the update pass: built after the zero step, first step next tick
    // (review 2026-12-01: they faded one step ahead)
    for (const auto& f : game.take_fireworks())
    {
        const float k2p31 = 4.65661287e-10f;  // 0x30000000
        if (f.ignition)
        {
            // -[Cannon generateFirework_Ignition:] 0x1ffe0
            const int k = f.r[0] % 3;
            auto s      = Sprite::createWithSpriteFrame(frame(k == 0 ? "obj_cannon_effect_0001.png" : k == 1 ? "obj_cannon_effect_0002.png" : "obj_cannon_effect_0003.png"));
            if (!s) continue;
            const Vec2 pos(f.x + f.dir_x * -43.0f * 2.0f, f.y + f.dir_y * -43.0f * 2.0f);  // sprite.pos + dir * -43 * sf
            s->setPosition(pos);
            s->setScale(0.2f);                                                         // 0x3e4ccccd
            s->setRotation(static_cast<float>(f.r[1] % 360));
            _world->addChild(s, 5);                                                    // tiledMap z 5
            float ax = static_cast<float>(f.r[2]) * k2p31, ay = static_cast<float>(f.r[3]) * k2p31;
            if ((f.r[4] & 1) == 0) ax = -ax;
            if ((f.r[5] & 1) == 0) ay = -ay;
            const float u   = static_cast<float>(f.r[6]) * k2p31;
            const float dur = u * 0.200000018f + 0.1f;
            const float sc  = (u + u) + 1.5f;
            s->runAction(Sequence::create(Spawn::create(ui_util::FadeOut10::create(dur), ScaleBy::create(dur, sc),
                                                        ui_util::MoveTo10::create(dur, pos + Vec2(ax * 25.0f, ay * 25.0f)), nullptr),
                                          RemoveSelf::create(), nullptr));
        }
        else
        {
            // -[Bomb generateFirework_BombTail:] 0x16384
            auto s = Sprite::createWithSpriteFrame(frame((f.r[0] & 1) ? "obj_bomb_fire_effect_02.png" : "obj_bomb_fire_effect_01.png"));
            if (!s) continue;
            s->setPosition(f.x, f.y);
            s->setScale(1.0f);
            s->setRotation(static_cast<float>(f.r[1] % 360));
            _world->addChild(s, 1);                                                    // tiledMap z 1
            const float u     = static_cast<float>(f.r[2]) * k2p31;
            const float dur   = u * 0.3f + 0.3f;                                       // 0x3e99999a
            const float sc    = u * 0.70000005f + 1.8f;                                // 0x3f333334, 0x3fe66666
            const float angle = ((f.r[3] & 1) ? 1.0f : -1.0f) * static_cast<float>(f.r[4] % 100);
            s->runAction(Sequence::create(Spawn::create(ui_util::FadeOut10::create(dur), ScaleBy::create(dur, sc),
                                                        TintTo::create(dur, 0, 0, 0), RotateBy::create(dur, angle), nullptr),
                                          RemoveSelf::create(), nullptr));
        }
    }
    for (; ei < events.size(); ++ei) handle(events[ei]);
    std::unordered_map<uint64_t, bool> live;
    for (const auto& e : game.entities())
    {
        if (e->destroyed) continue;
        if (e->kind == EntityKind::Boundary) continue;
        live[e->serial] = true;
        auto it = _vis.find(e->serial);
        Visual& v = it == _vis.end() ? build(game, *e) : it->second;
        updateEntity(game, *e, v, dt);
    }
    for (auto it = _vis.begin(); it != _vis.end();)
    {
        if (!live.count(it->first))
        {
            it->second.root->removeFromParent();
            it = _vis.erase(it);
        }
        else
            ++it;
    }
    // the burst / shock on spr_BombBurst (§16)
    std::vector<ActiveAction> b;
    game.node_actions("burst", &b);
    if (auto boom = find_anim(b, "effect_bomb_boom"))
    {
        _burst->setVisible(true);
        setFrame(_burst, frame(seqFrame("effect_bomb_boom", anim_index(boom->t, 9) + 1)));
    }
    else if (auto shock = find_anim(b, "effect_mouse_shock x3"))
    {
        _burst->setVisible(true);
        setFrame(_burst, frame(seqFrame("effect_mouse_shock", anim_index(fmodf(shock->t * 3.0f, 1.0f), 2) + 1)));
    }
    else if (int k = game.burst_kind())
    {
        // showBombDyingAni 0x104e0: setDisplayFrame (boom0001 / mouse_shock0001) and setVisible YES at once, in the update
        // pass; its animation takes the first step next tick (review 2026-11-30, scene-graph sweep: one tick late before)
        _burst->setVisible(true);
        setFrame(_burst, frame(k == 2 ? "effect_mouse_shock0001.png" : "effect_bomb_boom0001.png"));
    }
    else
        _burst->setVisible(false), _burstPlaced = false;
    for (const auto& vw : _views)
        if (vw.frame == "effect_bomb_boom0001.png")
        {
            // showBombDyingAni 0x108ea..0x10990: spr_BombBurst is a Layer_Game child placed once at tiledMap.position +
            // bomb.sprite.position, so it stays put on screen if the camera moves during its 0.63 s
            Vec2 screen;
            game.burst_screen(&screen.x, &screen.y);
            if (!_burstPlaced) _burstScreen = screen, _burstPlaced = true;
            _burst->setPosition(_burstScreen - _world->getPosition());
        }
    // the bomb track (§4 Track): the game's CCMotionStreak / CCRibbon, ported natively (Ribbon.cpp). The current
    // bomb's streak follows its sprite (Bomb update, 0x17bc4..0x17be4), then every streak runs its update (points in map
    // space, 0x62f50); an old streak gets no more points and fades out over 13 s.
    if (_trackBomb != 0)
    {
        const hom::Entity* bomb = nullptr;
        for (const auto& e : game.entities())
            if (e->serial == _trackBomb && !e->destroyed) bomb = e.get();
        float x, y, a;
        if (!bomb || !game.body_pose(bomb, &x, &y, &a))
        {
            // a collision that ended the bomb still made a new track (BeginCollision 0x176dc..0x176f4) at sprite.position;
            // the bomb is gone, so the streak only gets that first point (review 2026-12-01)
            auto prev = _bombPrev.find(_trackBomb);
            for (int k = 0; _trackNew && prev != _bombPrev.end() && k < _trackNewCount; ++k)
            {
                static const Color4B kWhite(255, 255, 255, 255);
                auto s = RibbonStreak::create(13.0f, 3.0f, Director::getInstance()->getTextureCache()->addImage("uii_mouse_track.png"),
                                              80.0f, 80.0f, kWhite);
                s->setPosition(prev->second);
                _trackLayer->addChild(s);
                s->streakUpdate(0.0f);
                // the Bomb's update then moves streak_Track to sprite.position, synced after the step, before the removal
                // (0x17bc4; review 2026-12-01: the original's streak ends at the post-step position)
                for (const auto& e : game.entities())
                    if (e->serial == _trackBomb) s->setPosition(Vec2(e->spr_x, e->spr_y));
            }
            _trackNew      = false;
            _trackStartSet = false;
            _streak        = nullptr;
            _streakTwins.clear();
            _trackBomb     = 0;
        }
        else if (_trackNew)
        {
            // addNewTrack (inside the tick: rollBomb at touch-up, a bounce inside the world step) creates the streak at
            // sprite.position, which still holds the previous tick's position; its first update records that point
            _trackNew = false;
            auto prev = _bombPrev.find(_trackBomb);
            const Vec2 start = _trackStartSet ? _trackStart : prev != _bombPrev.end() ? prev->second : Vec2(x, y);
            _trackStartSet = false;
            static const Color4B kWhite(255, 255, 255, 255);
            _streak = RibbonStreak::create(13.0f, 3.0f, Director::getInstance()->getTextureCache()->addImage("uii_mouse_track.png"),
                                           80.0f, 80.0f, kWhite);  // 0x182c0: fade 13, minSeg 3, 40*csf*sf = 80
            _streak->setPosition(start);
            _trackLayer->addChild(_streak);
            _streak->streakUpdate(0.0f);
            _streak->setPosition(Vec2(x, y));
            // several addNewTrack calls in one tick (a corner: two solid contacts in one step) leave that many streaks, and the
            // oracle shows all of them following the bomb until the next one (kc08 tick 319, 2026-12-01; mechanism not read)
            _streakTwins.clear();
            for (int k = 1; k < _trackNewCount; ++k)
            {
                auto t = RibbonStreak::create(13.0f, 3.0f, Director::getInstance()->getTextureCache()->addImage("uii_mouse_track.png"),
                                              80.0f, 80.0f, kWhite);
                t->setPosition(start);
                _trackLayer->addChild(t);
                t->streakUpdate(0.0f);
                t->setPosition(Vec2(x, y));
                _streakTwins.push_back(t);
            }
        }
        else if (_streak)
        {
            _streak->setPosition(Vec2(x, y));
            for (auto t : _streakTwins) t->setPosition(Vec2(x, y));
        }
    }
    // the streaks are children of the tiled map: -[Layer_Game pause] stops their scheduled update too
    if (!game.layer_paused())
        for (auto c : _trackLayer->getChildren())
            if (auto s = dynamic_cast<RibbonStreak*>(c)) s->streakUpdate(dt);
    _bombPrev.clear();
    for (const auto& e : game.entities())
    {
        float x, y, a;
        if (e->kind == EntityKind::Bomb && !e->destroyed && game.body_pose(e.get(), &x, &y, &a))
            _bombPrev[e->serial] = Vec2(x, y);
    }
    // sounds queued by the core; loops keyed on state (cannon fuse, fan / magnet field)
    // every sound call comes from the core at the original's call site (sound_map; Tools/port/sound_diff.py)
    for (const auto& s : game.take_sounds())
    {
        char name[64] = {0};
        int loop = 0;
        unsigned fade = 0, discard = 0;
        if (s.compare(0, 7, "effect ") == 0)
            playSound(s.substr(7));
        else if (std::sscanf(s.c_str(), "source %63s %d %x", name, &loop, &fade) == 3)
            _sources.emplace_back(name, Audio::sfx(name, loop != 0));  // CDSoundSource: fade-in from gain 1 is inaudible
        else if (std::sscanf(s.c_str(), "stop %63s %x %u", name, &fade, &discard) == 3)
        {
            // stopSound:fadeoutDur:: the newest source of that file (the entity ivar it was stored in)
            for (auto it = _sources.rbegin(); it != _sources.rend(); ++it)
                if (it->first == name)
                {
                    float d;
                    std::memcpy(&d, &fade, 4);
                    Audio::fadeOutSfx(it->second, d);
                    _sources.erase(std::next(it).base());
                    break;
                }
        }
    }
}
