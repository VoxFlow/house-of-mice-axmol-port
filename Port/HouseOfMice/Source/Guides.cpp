// House of Mice: tutorial guides. Section numbers refer to SourceTruth/tutorial_spec_20261111.md.
#include "Guides.h"

#include <cmath>

#include "UiUtil.h"

using namespace ax;
using ui_util::fr;
using ui_util::spr;

namespace
{
constexpr int kGuideZ = 12;

// CCJumpByHoM (§2, update 0x345e4 / 0x346c8): a hop of height h, `jumps` per duration, along one axis with sign s;
// absolute from the start position. delta (0,0) as every caller passes.
class JumpHoM : public ActionInterval
{
public:
    static JumpHoM* create(float d, float h, int jumps, bool horizontal, float s)
    {
        auto a = new JumpHoM();
        a->initWithDuration(d);
        a->_h = h, a->_jumps = jumps, a->_horizontal = horizontal, a->_s = s;
        a->autorelease();
        return a;
    }
    void startWithTarget(Node* t) override
    {
        ActionInterval::startWithTarget(t);
        _start = t->getPosition();
    }
    void update(float t) override
    {
        const float f   = std::fmod(static_cast<float>(_jumps) * t, 1.0f);
        const float hop = _s * (4.0f * _h * f * (1.0f - f));
        _target->setPosition(_horizontal ? Vec2(_start.x + hop, _start.y) : Vec2(_start.x, _start.y + hop));
    }
    JumpHoM* clone() const override { return create(_duration, _h, _jumps, _horizontal, _s); }
    JumpHoM* reverse() const override { return clone(); }

private:
    float _h = 0, _s = 1;
    int _jumps = 1;
    bool _horizontal = false;
    Vec2 _start;
};

// CCJumpBy 1.0.0 with delta (0,0): y = start.y + 4h f(1-f), f = fmod(jumps t, 1), absolute from the start
JumpHoM* jumpUp(float d, float h, int jumps) { return JumpHoM::create(d, h, jumps, false, 1.0f); }

// createAni_Tap 0xedec: mousehand 0001, 0002, CCAnimate 0.2 s (frame 2 from t >= 0.5), no restore
Animate* tap()
{
    Vector<SpriteFrame*> v;
    v.pushBack(fr("uii_gamesel_tutorial_mousehand0001.png"));
    v.pushBack(fr("uii_gamesel_tutorial_mousehand0002.png"));
    return Animate::create(Animation::createWithSpriteFrames(v, 0.1f));
}
// createAni_TapRelease 0xed0c: 0002, 0001, 0.2 s
Animate* tapRelease()
{
    Vector<SpriteFrame*> v;
    v.pushBack(fr("uii_gamesel_tutorial_mousehand0002.png"));
    v.pushBack(fr("uii_gamesel_tutorial_mousehand0001.png"));
    return Animate::create(Animation::createWithSpriteFrames(v, 0.1f));
}

const char* kBubbleFrames[9] = {"uii_gamesel_tutorial_touch.png",  "uii_gamesel_tutorial_swipe.png",  "uii_gamesel_tutorial_touch.png",
                                "uii_gamesel_tutorial_slide.png",  "uii_gamesel_tutorial_hold.png",   "uii_gamesel_tutorial_smash.png",
                                "uii_gamesel_tutorial_bounce.png", "uii_gamesel_tutorial_insert.png", "uii_gamesel_tutorial_load.png"};
}  // namespace

Guides::Guides(Node* world, Node* ui, int stage, int level) : _world(world), _ui(ui), _stage(stage), _level(level)
{
    // loadGuideStuffs: the hand and nine bubbles, retained for the life of the layer, invisible
    _hand = spr("uii_gamesel_tutorial_mousehand0001.png");
    _hand->retain();
    _hand->setVisible(false);
    for (int i = 0; i < 9; ++i)
    {
        _bubble[i] = spr(kBubbleFrames[i]);
        _bubble[i]->retain();
        _bubble[i]->setVisible(false);
    }
}

Guides::~Guides()
{
    for (Node* n : {static_cast<Node*>(_hand), static_cast<Node*>(_aimCaption)})
        if (n) n->removeFromParent();
    _hand->release();
    for (auto b : _bubble)
    {
        b->removeFromParent();
        b->release();
    }
}

const Guides::Entry* Guides::find(const std::string& ref) const
{
    for (const auto& e : _list)
        if (e.ref == ref) return &e;
    return nullptr;
}

void Guides::addToMap(Node* n)
{
    // the original adds without a parent check; a second qualifying entity would add an already-parented node
    // (tutorial_spec 5.3): the node keeps its latest position
    if (!n->getParent()) _world->addChild(n, kGuideZ);
}

void Guides::onEvent(hom::Game& game, const std::string& what, uint64_t serial)
{
    if (what.compare(0, 6, "guide_") != 0) return;
    if (what == "guide_load_full" || what == "guide_load_quick")
    {
        // clearStage removes the old map with cleanup: guide nodes are detached and their actions stopped, their state kept
        for (Node* n : {static_cast<Node*>(_hand), static_cast<Node*>(_aimCaption)})
            if (n && n->getParent()) n->removeFromParentAndCleanup(true);
        for (auto b : _bubble)
            if (b->getParent()) b->removeFromParentAndCleanup(true);
        _aimTrace         = false;
        // InGameGuideManager init 0x257d0 table (stage, level index) -> entity refData, type
        static const struct { int s, l; const char* ref; int type; } table[] = {
            {0, 0, "OBJ_STARRING_BOMB", 1},        {0, 1, "OBJ_STARRING_BOMB", 2},      {0, 2, "OBJ_OBSTACLE_100x100", 5},
            {0, 8, "OBJ_OBSTACLE_WALL", 6},        {0, 9, "OBJ_STARRING_BOMB", 4},      {1, 6, "OBJ_SPECIAL_WARP", 7},
            {2, 8, "OBJ_SPECIAL_RAIL_BOUNCE", 3},  {3, 9, "OBJ_SPECIAL_CANNON_90", 8}};
        _list.clear();
        for (const auto& t : table)
            if (t.s == _stage && t.l == _level) _list.push_back({t.ref, t.type});
        // loadGuideData 0x25714: YouHave3Mice on full loads of living room level 3 (§3)
        if (_stage == 0 && _level == 2 && what == "guide_load_full")
        {
            auto s = spr("uii_gamesel_tutorial_youhave3mice.png");
            s->setPosition(168.0f, 106.666664f);
            s->setOpacity(0);
            _ui->addChild(s, 100);
            s->runAction(Sequence::create(DelayTime::create(2.0f), ui_util::FadeIn10::create(0.2f), Repeat::create(jumpUp(2.0f, 5.0f, 4), 2),
                                          ui_util::FadeOut10::create(0.2f), nullptr));
        }
        return;
    }
    const hom::Entity* e = nullptr;
    for (const auto& x : game.entities())
        if (x->serial == serial) e = x.get();
    if (!e || !e->ref) return;
    const Entry* g = find(e->inst.name);
    if (!g) return;
    const int type = g->type;
    if (what == "guide_bomb_created")
    {
        _traceFrom = Vec2(e->spr_x, e->spr_y);  // BombPathManager bombPos: the bomb generator position
        show(type, game, e);  // onBombCreated: type != -2
    }
    else if (what == "guide_entity_activated")
    {
        // onSimpleObjCreated (walls: sprite x >= 484), onWarpCreated (type 7, y >= 480), onSlideObjCreated (type 3),
        // onCannonCreated (type 8); the bomb is not an activated entity here
        if (e->kind == hom::EntityKind::Simple || e->kind == hom::EntityKind::Wall)
        {
            // InGameGuideManager::onSimpleObjCreated 0x255a0: a wall needs sprite.position.x >= 242*sf = 484 (the stret
            // buffer is r7-0x24, and 0x25620 loads its offset 0, .x; 0x2563c vcmpe, 0x25644 bmi skip). In living room 9
            // only the wall at (484, 772) has x >= 484, which is the one the oracle shows (oracle_lr9_guide, K18).
            if (e->inst.name == "OBJ_OBSTACLE_WALL" && e->spr_x < 484.0f) return;
            show(type, game, e);
        }
        else if (e->kind == hom::EntityKind::Warp && type == 7 && e->spr_y >= 480.0f)
            show(7, game, e);
        else if (e->kind == hom::EntityKind::Rail && type == 3)
            show(3, game, e);
        else if (e->kind == hom::EntityKind::Cannon && type == 8)
            show(8, game, e);
    }
    else if (what == "guide_bomb_touched")
    {
        _aimTrace = false;  // Bomb ccTouchBegan: removeBombPath before onBombTouched
        hide(0.25f);
    }
    else if (what == "guide_bomb_held" && type == 4)
        hide(0.25f);
    else if (what == "guide_obj_bounced" || what == "guide_obj_destroyed")
        hide(0.25f);
    else if (what == "guide_warp_inserted" && type == 7)
        hide(0.25f);
    else if (what == "guide_sliding" && type == 3)
        hide(0.25f);
    else if (what == "guide_cannon_loaded" && type == 8)
    {
        hide(0.0f);
        show(0, game, e);  // the Touch guide on the cannon
    }
    else if (what == "guide_cannon_launched" && type == 8)
        hide(0.25f);
}

// showGuide:entity: 0xf0d0
void Guides::show(int type, const hom::Game&, const hom::Entity* e)
{
    const Vec2 p(e->spr_x, e->spr_y);
    switch (type)
    {
    case 0:  // showGuide_Touch: 0xe238
        showBubble(0, p + Vec2(-30, -50));
        _hand->setVisible(true);
        _hand->setOpacity(255);
        _hand->setPosition(p);
        _hand->setRotation(30);
        addToMap(_hand);
        _hand->runAction(ui_util::RepeatForever10::create(Sequence::create(tap(), tapRelease(), nullptr)));
        break;
    case 1:  // showGuide_Swipe: 0xe76c
    {
        showBubble(1, p);
        const Vec2 A(330, 120), B(330, 260);
        _hand->setOpacity(255);
        _hand->setVisible(true);
        _hand->setPosition(A);
        _hand->setRotation(30);
        addToMap(_hand);
        _hand->runAction(ui_util::RepeatForever10::create(Sequence::create(
            tap(), DelayTime::create(0.3f), Spawn::create(EaseExponentialOut::create(ui_util::MoveTo10::create(0.3f, B)), tapRelease(), nullptr),
            ui_util::FadeOut10::create(0.3f), DelayTime::create(0.3f), Spawn::create(ui_util::MoveTo10::create(0.2f, A), RotateTo::create(0.2f, 30), nullptr),
            ui_util::FadeIn10::create(0.2f), nullptr)));
        break;
    }
    case 2:  // showGuide_Aim: 0xdb78
        addToMap(_hand);
        _aimTrace = false;  // removeBombPath
        aimTouch();
        break;
    case 3:  // showGuide_Slide: 0xe410
    {
        showBubble(3, p);
        _hand->setOpacity(255);
        _hand->setVisible(true);
        _hand->setPosition(p);
        _hand->setRotation(30);
        addToMap(_hand);
        const Vec2 R = p + Vec2(160, 0), L = p + Vec2(-160, 0);
        _hand->runAction(ui_util::RepeatForever10::create(Sequence::create(
            tap(), EaseExponentialOut::create(ui_util::MoveTo10::create(0.3f, R)), DelayTime::create(0.1f),
            EaseExponentialOut::create(ui_util::MoveTo10::create(0.3f, L)), DelayTime::create(0.1f), tapRelease(), ui_util::FadeOut10::create(0.3f),
            DelayTime::create(0.7f), ui_util::MoveTo10::create(0.0f, p), ui_util::FadeIn10::create(0.0f), nullptr)));
        break;
    }
    case 4:  // showGuide_TouchAndHold: 0xebf4
        showBubble(4, p);
        _hand->setVisible(true);
        _hand->setOpacity(255);
        _hand->setPosition(360, 140);
        _hand->setRotation(30);
        addToMap(_hand);
        replayTouchAndHold();
        break;
    case 5: showArrow(5, p + Vec2(-100, -20), -20, 3); break;   // Smash 0xdf94
    case 6: showArrow(6, p + Vec2(-90, -90), -90, 12); break;   // Bounce 0xddc8
    case 7: showArrow(7, p + Vec2(-10, -140), -90, 12); break;  // InsertWarp 0xdef8
    case 8: showArrow(8, p + Vec2(-80, -20), 0, 3); break;      // LoadCannon 0xde60
    default: break;
    }
}

// showGuide_Bubble:pos: 0xefe4 (does not reset opacity or stop earlier actions)
void Guides::showBubble(int i, Vec2 p)
{
    _bubble[i]->setVisible(true);
    _bubble[i]->setPosition(p);
    addToMap(_bubble[i]);
    _bubble[i]->runAction(ui_util::RepeatForever10::create(jumpUp(2.0f, 5.0f, 4)));
}

// showBubble_Arrow:position:rotation:dir: 0xe02c: d 0/12 vertical down, 3 horizontal left, 6 vertical up, 9 horizontal right
void Guides::showArrow(int i, Vec2 p, int rot, int dir)
{
    auto b = _bubble[i];
    b->stopAllActions();
    b->setVisible(true);
    b->setPosition(p);
    b->setRotation(static_cast<float>(rot));
    b->setOpacity(255);
    addToMap(b);
    const bool horizontal = dir == 3 || dir == 9;
    const float s         = (dir == 6 || dir == 9) ? 1.0f : -1.0f;
    b->runAction(ui_util::RepeatForever10::create(JumpHoM::create(2.0f, 5.0f, 4, horizontal, s)));
}

// hideGuide:entity:duration: 0xdc30
void Guides::hide(float d)
{
    if (_hand->isVisible())
    {
        if (d > 0)  // on top of the running loop: the newer FadeOut wins each frame
            _hand->runAction(Sequence::create(ui_util::FadeOut10::create(d), CallFunc::create([this] { hideCallback(); }), nullptr));
        else
            _hand->setVisible(false);
    }
    for (auto b : _bubble)
        if (b->isVisible() && b->getOpacity() == 255)
        {
            if (d > 0) b->runAction(ui_util::FadeOut10::create(d));
            else b->setVisible(false);
        }
}

// hideGuideCallback 0xd1bc
void Guides::hideCallback()
{
    _hand->stopAllActions();
    _hand->setVisible(false);
    _hand->setOpacity(255);
    if (_hand->getParent()) _hand->removeFromParentAndCleanup(true);
    if (_aimCaption && _aimCaption->getParent()) _aimCaption->removeFromParentAndCleanup(true);
    _aimCaption = nullptr;  // freed with its parent's reference: ~Guides must not touch it (crash at quit, event log 2026-12-01)
    for (auto b : _bubble)
    {
        b->stopAllActions();
        b->setVisible(false);
        b->setOpacity(255);
        if (b->getParent()) b->removeFromParentAndCleanup(true);
    }
}

void Guides::newCaption(const std::string& frame, bool zeroOpacity)
{
    if (_aimCaption)
    {
        _aimCaption->stopAllActions();
        _aimCaption->removeFromParentAndCleanup(true);
    }
    _aimCaption = spr(frame);
    _aimCaption->setPosition(300, 90);
    if (zeroOpacity) _aimCaption->setOpacity(0);
    _world->addChild(_aimCaption, kGuideZ);
}

// §4 aim loop
void Guides::aimTouch()
{
    _aimTrace = true;  // removeBombPath, addBombPath:P0
    _hand->stopAllActions();
    _hand->setPosition(330, 100);
    _hand->setVisible(true);
    _hand->setOpacity(0);
    _hand->setRotation(30);
    _hand->runAction(Sequence::create(ui_util::FadeIn10::create(0.2f), DelayTime::create(0.3f), tap(), DelayTime::create(0.3f),
                                      CallFunc::create([this] { aimDrag1(); }), nullptr));
    newCaption("uii_gamesel_tutorial_touch.png", true);
    _aimCaption->runAction(Sequence::create(DelayTime::create(0.55f), ui_util::FadeIn10::create(0.15f), nullptr));
}

void Guides::aimDrag1()
{
    _hand->runAction(Sequence::create(ui_util::MoveTo10::create(0.6f, Vec2(330, 500)), DelayTime::create(0.3f),
                                      CallFunc::create([this] { aimDrag2(); }), nullptr));
    newCaption("uii_gamesel_tutorial_drag.png", false);
    _aimCaption->runAction(ui_util::FadeIn10::create(0.15f));
}

void Guides::aimDrag2()
{
    _hand->runAction(Sequence::create(ui_util::MoveTo10::create(0.4f, Vec2(540, 420)), DelayTime::create(0.4f),
                                      CallFunc::create([this] { aimRelease(); }), nullptr));
}

void Guides::aimRelease()
{
    _hand->runAction(Sequence::create(tapRelease(), DelayTime::create(0.2f), ui_util::FadeOut10::create(0.2f), DelayTime::create(0.2f),
                                      CallFunc::create([this] { aimTouch(); }), nullptr));
    newCaption("uii_gamesel_tutorial_release.png", true);
    _aimCaption->runAction(Sequence::create(DelayTime::create(0.1f), ui_util::FadeIn10::create(0.1f), DelayTime::create(0.4f),
                                            ui_util::FadeOut10::create(0.2f), nullptr));
}

// callback_ReplayTouchAndHold 0xea64
void Guides::replayTouchAndHold()
{
    auto t = tap();
    _hand->setOpacity(255);
    _hand->setSpriteFrame(fr("uii_gamesel_tutorial_mousehand0001.png"));
    _hand->runAction(Sequence::create(ui_util::FadeIn10::create(0.2f), t, DelayTime::create(1.0f), ui_util::FadeOut10::create(0.3f), DelayTime::create(0.3f),
                                      CallFunc::create([this] { replayTouchAndHold(); }), nullptr));
}

bool Guides::aimTrace(Vec2* from, Vec2* to) const
{
    if (!_aimTrace || !_hand->getParent()) return false;
    *from = _traceFrom;
    *to   = _hand->getPosition();  // CCMoveToGuide updateDirectionOfCurPath: every frame; the trace keeps P2 through release
    return true;
}

void Guides::update(hom::Game& game)
{
    // the guide nodes are children of the map, a Layer_Game child: [Layer_Game pause] freezes them (§1)
    if (game.paused() == _paused) return;
    _paused = game.paused();
    for (Node* n : {static_cast<Node*>(_hand), static_cast<Node*>(_aimCaption)})
        if (n) _paused ? n->pause() : n->resume();
    for (auto b : _bubble) _paused ? b->pause() : b->resume();
}
