// House of Mice: out-of-game screens. Section numbers refer to SourceTruth/menus_spec_20261111.md.
#include "Menus.h"
#include <limits>

#include <chrono>
#include <cmath>
#include <memory>
#include <ctime>
#include <random>

#include "AimHint.h"
#include "Audio.h"
#include "Document.h"
#include "PlayScene.h"
#include "UiUtil.h"
#include "ui/UIMediaPlayer.h"

using namespace ax;

namespace
{
constexpr float wf = 2.4f, hf = 2.1333334f;
Vec2 cp(float x, float y) { return Vec2(x * wf, y * hf); }

}  // namespace
int32_t hom_shared_rand();  // PlayScene.cpp: the one rand() stream (Apple rand, srand(time(0)) at launch)
namespace
{
float rand01() { return static_cast<float>(hom_shared_rand()) / 2147483648.0f; }  // rand()/2^31
bool randBit() { return (hom_shared_rand() & 1) != 0; }

void loadFrames()
{
    auto c = SpriteFrameCache::getInstance();
    c->addSpriteFramesWithFile("uio_mainmenu-hd.plist");
    c->addSpriteFramesWithFile("uio_shadow-hd.plist");
}
using ui_util::anim;
using ui_util::button;
using ui_util::fr;
using ui_util::spr;
void menuMusic()
{
    if (!Audio::musicPlaying()) Audio::playMusic("bgm_mainmenu.mp3");
}
// NSNumberFormatterDecimalStyle, en_US grouping
std::string grouped(int64_t v)
{
    const bool neg = v < 0;
    std::string d  = std::to_string(neg ? -v : v), out;
    for (size_t i = 0; i < d.size(); ++i)
    {
        if (i && (d.size() - i) % 3 == 0) out += ',';
        out += d[i];
    }
    return neg ? "-" + out : out;
}

// §2.2 CCLayer_Lit: the wandering search light
class Light
{
public:
    static Sprite* add(Node* layer, bool intro)
    {
        auto s = spr("uio_stagesel_light.png");
        s->setPosition(cp(160, 270));
        s->setScale(3.6f);
        layer->addChild(s, 5, 54321);
        if (intro)
            s->runAction(Sequence::create(EaseBackOut::create(ScaleTo::create(3.0f, 3.96f)),
                                          EaseBackOut::create(ScaleTo::create(3.0f, 3.6f)),
                                          CallFunc::create([s] { wander(s); }), nullptr));
        else
        {
            s->setScale(3.7f);
            wander(s);
        }
        return s;
    }
    static void wander(Sprite* s)
    {
        (void)hom_shared_rand();  // rand() 0x23a8c, result discarded by the original
        const float rA = rand01(), rB = rand01();
        const float sx = randBit() ? -1.0f : 1.0f, sy = randBit() ? -1.0f : 1.0f;
        const Vec2 t = cp(160.0f + 20.0f * rA * sx, 240.0f + 20.0f * rB * sy);
        const float d = t.distance(s->getPosition()) / 30.0f * 3.0f;
        s->runAction(Sequence::create(EaseInOut::create(ui_util::MoveTo10::create(d, t), 1.0f), CallFunc::create([s] { wander(s); }),
                                      nullptr));
    }
    static void show(Node* layer, float d)
    {
        auto s = layer->getChildByTag(54321);
        if (!s) return;
        if (d <= 0) s->setOpacity(255);
        else s->runAction(ui_util::FadeIn10::create(d));
    }
    static void hide(Node* layer, float d)
    {
        auto s = layer->getChildByTag(54321);
        if (!s) return;
        if (d <= 0) s->setOpacity(0);
        else s->runAction(ui_util::FadeOut10::create(d));
    }
};

// wall + logo (+ iPad logo overlay) shared by the main menu, options and extra layers
// returns the logo (the iPad overlay is a sibling at the same position and z)
Node* addWallAndLogo(Node* layer)
{
    auto wall = Sprite::create("uio_mainsel_wall_ipad-hd.jpg");
    wall->setPosition(cp(160, 240));
    layer->addChild(wall, 0);
    auto logo = spr("uio_mainsel_logo.png");
    logo->setPosition(cp(160, 380));
    layer->addChild(logo, 100);
    auto logoPad = spr("uio_mainsel_logo_ipad.png");
    logoPad->setPosition(cp(160, 380));
    layer->addChild(logoPad, 100);
    return logo;
}

// the aim-path hint's switch on the Options screen (AimHint.h): five taps on the logo, each less than a second after the
// last; the logo and its iPad overlay give a small bounce and the tap sound plays
void addHintSwitch(Node* layer, Node* logo)
{
    if (!hint::active()) return;  // oracle comparisons: the screen as the original's
    auto count = std::make_shared<int>(0);
    auto last  = std::make_shared<std::chrono::steady_clock::time_point>();
    auto l     = EventListenerTouchOneByOne::create();
    l->onTouchBegan = [layer, logo, count, last](Touch* t, Event*) {
        if (!logo->getBoundingBox().containsPoint(layer->convertToNodeSpace(ui_util::touchGL(t)))) return false;
        const auto now = std::chrono::steady_clock::now();
        *count = now - *last < std::chrono::seconds(1) ? *count + 1 : 1;
        *last  = now;
        if (*count < 5) return false;
        *count = 0;
        hint::toggle();
        for (auto n : layer->getChildren())
            if (n->getPosition() == logo->getPosition() && n->getLocalZOrder() == 100)  // the logo and its iPad overlay
            {
                n->stopActionByTag(0x48494e54);
                n->setScale(1.0f);
                auto a = Sequence::create(ScaleTo::create(0.08f, 1.08f), ScaleTo::create(0.15f, 1.0f), nullptr);
                a->setTag(0x48494e54);
                n->runAction(a);
            }
        return false;
    };
    layer->getEventDispatcher()->addEventListenerWithSceneGraphPriority(l, layer);
}

// §2.4 GCScoreWindow (showRank NO: Game Center is not available in the port)
Node* scoreWindow(const std::string& frame, const std::string& icon, int64_t score)
{
    const bool main = frame == "uio_mainsel_totalscore_window.png";
    auto w          = Node::create();
    auto bg         = spr(frame);
    bg->setPosition(main ? cp(-12, 11) : cp(-0.3f, 0));
    w->addChild(bg, 0);
    if (!icon.empty())
    {
        auto i = spr(icon);
        i->setPosition(0, 0);
        w->addChild(i, 0);
    }
    // CCLabelTTF HelveticaNeue-Bold, 25.4 / 28 px (prepare_assets extracts it from a Mac's HelveticaNeue.ttc; without
    // that file, system Arial bold stands in: COMPAT_DEBT A2)
    const std::string text = StringUtils::format("%s %s", main ? "Grand Total:" : "Area Total:", grouped(score).c_str());
    const float size       = main ? 25.4f : 28.0f;
    Label* label           = nullptr;
    if (FileUtils::getInstance()->isFileExist("HelveticaNeue-Bold.ttf"))
        label = Label::createWithTTF(text, "HelveticaNeue-Bold.ttf", size);
    if (!label)
    {
        label = Label::createWithSystemFont(text, "Arial", size);
        label->enableBold();
    }
    label->setTextColor(Color4B::WHITE);
    label->setPosition(main ? cp(40, 0) : cp(30, 0));
    if (main) label->setAnchorPoint(Vec2(1.0f, 0.5f));
    w->addChild(label, 1);
    return w;
}

// §2.5 CCSprite(QuadSkew) skewQuad:trapezoidicAdder: on the sprite's quad (tl, bl, tr, br)
void skewQuad(Sprite* s, float skew, float adder)
{
    auto& q          = const_cast<V3F_C4B_T2F_Quad&>(s->getQuad());
    q.bl.vertices.x  = q.tl.vertices.x + skew - adder;
    q.br.vertices.x  = q.tr.vertices.x + skew + adder;
    q.bl.colors.a    = 0;
    q.br.colors.a    = 0;
}

// ---------------------------------------------------------------------------------------------------------------
// §2.3 Layer_MainMenu
class MainMenuLayer : public Layer
{
public:
    std::function<void(int)> switchTo;
    static MainMenuLayer* create()
    {
        auto l = new MainMenuLayer();
        l->init();
        l->autorelease();
        return l;
    }
    bool init() override
    {
        Layer::init();
        addWallAndLogo(this);
        Light::add(this, true);
        for (int i = 0; i < 5; ++i)
        {
            auto head = spr("uio_mainsel_mouse_shadow0001.png");
            head->setPosition(-100, 99);
            addChild(head, 1);
            head->runAction(ui_util::RepeatForever10::create(Animate::create(anim("uio_mainsel_mouse_shadow", 4, 0.06f))));
            auto body = spr("uio_mainsel_mouse_shadow_skew.png");
            const Vec2 hs = head->getContentSize();
            body->setPosition(hs.x * 0.5f, -hs.y * 0.5f + 6.0f);
            head->addChild(body, 1);
            _mouseHead[i] = head;
            _mouseBody[i] = body;
        }
        _catHead = spr("uio_mainsel_cat_shadow0001.png");
        _catHead->setPosition(-_catHead->getContentSize().width, 157);
        addChild(_catHead, 1);
        _catHead->runAction(ui_util::RepeatForever10::create(Animate::create(anim("uio_mainsel_cat_shadow", 15, 0.05f))));
        _catBody = spr("uio_mainsel_cat_shadow_skew_0001.png");
        _catBody->setPosition(_catHead->getContentSize().width * 0.5f, -_catBody->getContentSize().height * 0.5f + 0.7f);
        _catHead->addChild(_catBody, 1);
        _catBody->runAction(ui_util::RepeatForever10::create(Animate::create(anim("uio_mainsel_cat_shadow_skew_", 15, 0.05f))));

        auto play = button("uio_mainsel_button_playgame", [](Object*) {
            Menus::tapSound();
            auto& doc = Document::get();
            if (doc.firstRun)
            {
                doc.firstRun = false;
                Director::getInstance()->replaceScene(Menus::movie("intro-hd", 0.0f, [] { return Menus::levelSel(0, 0); }));
            }
            else
                Director::getInstance()->replaceScene(Menus::fade(0.25f, Menus::levelSel(0, 0)));
        });
        play->setPosition(cp(0, 20));
        auto options = button("uio_mainsel_button_options", [this](Object*) {
            Menus::tapSound();
            if (switchTo) switchTo(1);
        });
        options->setPosition(cp(0, -25));
        auto extra = button("uio_mainsel_button_extra", [](Object*) {
            Menus::tapSound();
            Director::getInstance()->replaceScene(Menus::extra());
        });
        extra->setPosition(cp(0, -70));
        auto menu = Menu::create(play, options, extra, nullptr);
        menu->setPosition(384, 512);
        addChild(menu, 5);
        auto score = scoreWindow("uio_mainsel_totalscore_window.png", "", Document::get().totalScore());
        score->setPosition(cp(230, 22));
        addChild(score, 5);
        marchStarring();
        scheduleUpdate();
        return true;
    }
    void update(float) override
    {
        auto apply = [](Node* head, Sprite* body) { skewQuad(body, 0.75f * (head->getPositionX() - 384.0f), 38.4f); };
        for (int i = 0; i < 5; ++i) apply(_mouseHead[i], _mouseBody[i]);
        apply(_catHead, _catBody);
    }

private:
    Sprite* _mouseHead[5]{};
    Sprite* _mouseBody[5]{};
    Sprite* _catHead = nullptr;
    Sprite* _catBody = nullptr;
    int _orderToggle = 0, _direction = 0, _outOfScreen = 0;

    void spawnShadow(Sprite* head, Sprite* body, Vec2 b, Vec2 e, float d, float delay, bool mice)
    {
        head->setPosition(b);
        head->setFlippedX(e.x > b.x);
        body->setFlippedX(e.x > b.x);
        head->runAction(Sequence::create(DelayTime::create(delay), ui_util::MoveTo10::create(d, e), CallFuncN::create([this, mice](Node* n) {
            if (mice) mouseDone(static_cast<Sprite*>(n));
            else runAction(Sequence::create(DelayTime::create(0.5f), CallFunc::create([this] { marchStarring(); }), nullptr));
        }), nullptr));
    }
    void marchMice()
    {
        _outOfScreen = 0;
        float acc    = 0.0f;
        for (int i = 0; i < 5; ++i)
        {
            float bx = -40.0f * wf, ex = 360.0f * wf;
            if (_direction < 0) std::swap(bx, ex);
            acc += 0.25f + 0.2f * rand01();
            spawnShadow(_mouseHead[i], _mouseBody[i], Vec2(bx, 99.0f * hf), Vec2(ex, 99.0f * hf), 3.0f, acc, true);
        }
    }
    void marchCat()
    {
        const float w = _catHead->getContentSize().width;
        float bx = -w, ex = 320.0f * wf + w;
        if (_direction < 0) std::swap(bx, ex);
        const float y = 157.0f * hf - 13.0f;
        spawnShadow(_catHead, _catBody, Vec2(bx, y), Vec2(ex, y), 10.0f, 0.0f, false);
    }
    // -[Layer_MainMenu marchStarring] 0x5dac: the mice, or (next call) the cat and a direction flip; the mice branch
    // returns at 0x5dd2, so the two marches alternate (oracle scr_menu_idle: mice L->R, cat L->R, mice R->L, cat R->L)
    void marchStarring()
    {
        if (_orderToggle == 0)
        {
            marchMice();
            _orderToggle = 1;
            return;
        }
        marchCat();
        _orderToggle = 0;
        _direction   = _direction < 0 ? 1 : -1;
    }
    void mouseDone(Sprite* head)
    {
        ++_outOfScreen;
        head->stopAllActions();
        head->runAction(ui_util::RepeatForever10::create(Animate::create(anim("uio_mainsel_mouse_shadow", 4, 0.06f))));
        if (_outOfScreen == 5)
            runAction(Sequence::create(DelayTime::create(0.5f + 0.5f * rand01()), CallFunc::create([this] { marchStarring(); }),
                                       nullptr));
    }
};

// §3 Layer_Options
class OptionsLayer : public Layer
{
public:
    std::function<void(int)> switchTo;
    static OptionsLayer* create()
    {
        auto l = new OptionsLayer();
        l->init();
        l->autorelease();
        return l;
    }
    bool init() override
    {
        Layer::init();
        addHintSwitch(this, addWallAndLogo(this));
        Light::add(this, false);
        auto sound = MenuItemToggle::createWithCallback(
            [](Object* o) {
                Menus::tapSound();
                Audio::setEffectsVolume(static_cast<MenuItemToggle*>(o)->getSelectedIndex() == 0 ? 1.0f : 0.0f);
            },
            button("uio_optionsel_button_soundon", nullptr), button("uio_optionsel_button_soundoff", nullptr), nullptr);
        sound->setSelectedIndex(Audio::effectsVolume() > 0.0001f ? 0 : 1);
        sound->setPosition(cp(0, 10));
        auto music = MenuItemToggle::createWithCallback(
            [](Object* o) {
                Menus::tapSound();
                Audio::setMusicVolume(static_cast<MenuItemToggle*>(o)->getSelectedIndex() == 0 ? 1.0f : 0.0f);
            },
            button("uio_optionsel_button_musicon", nullptr), button("uio_optionsel_button_musicoff", nullptr), nullptr);
        music->setSelectedIndex(Audio::musicVolume() > 0.0001f ? 0 : 1);
        music->setPosition(cp(0, -50));
        auto back = button("uio_stagenav_button_back", [this](Object*) {
            Menus::tapSound();
            if (switchTo) switchTo(0);
        });
        back->setPosition(cp(-96, -208));
        auto menu = Menu::create(sound, music, back, nullptr);
        menu->setPosition(384, 512);
        addChild(menu, 5);
        return true;
    }
};

// ---------------------------------------------------------------------------------------------------------------
// §4/§5 SlidingMenuGrid: a paged menu with its own touch handling (priority 0, swallows)
class SlidingMenu : public Layer
{
public:
    std::function<Vec2(int page)> pagePos;        // GetPositionOfCurrentPage
    std::function<void(bool changed, bool bySystem, float d)> moveToPage;
    int page = 0, pageCount = 1;
    float moveDelta = 0.0f;
    bool ignoreInput = false;

    static SlidingMenu* create()
    {
        auto m = new SlidingMenu();
        m->init();
        m->autorelease();
        return m;
    }
    bool init() override
    {
        Layer::init();
        auto l           = EventListenerTouchOneByOne::create();
        l->setSwallowTouches(true);
        l->onTouchBegan  = [this](Touch* t, Event*) { return began(t); };
        l->onTouchMoved  = [this](Touch* t, Event*) { moved(t); };
        l->onTouchEnded  = [this](Touch* t, Event*) { ended(); };
        l->onTouchCancelled = [this](Touch* t, Event*) { cancelled(); };
        l->retain();
        _listener = l;
        return true;
    }
    ~SlidingMenu() override
    {
        if (_listener) _listener->release();
    }
    // cocos2d 1.0: SlidingMenuGrid is a targeted delegate at priority 0 (0x7d72), CCMenu at -128, so the BACK menu and
    // other menus get a touch first. A scene-graph listener here could sit above a menu drawn below the grid and
    // swallow its taps (BACK in level select did nothing). Fixed priority 1 runs after all scene-graph listeners; it is
    // registered while the node is running, like a targeted delegate (onEnter / onExit).
    // CCTouchDispatcher forceAddHandler 0x88890 inserts a handler after those of strictly lower priority only, so a grid
    // registered later (the level grid built by a door tap, showLevelSel: 0xb040) is asked before an older one at the
    // same priority (the stage scroller); Axmol keeps equal fixed priorities in registration order. A grid entering a
    // scene that is already running takes a smaller value (still > 0: after every scene-graph listener), so it is asked
    // first. Grids entering with their scene keep the base value: the port's build order there already gives the
    // original's order (a decreasing value for them put the level grid ahead of the doors and no door opened).
    // Review 2026-11-30; checked on the oracle with Tools/oracle/inputs/menutouch/door_double_tap.txt.
    void onEnter() override
    {
        Layer::onEnter();
        static int next   = (1 << 30) - 1;
        const Scene* s    = getScene();
        const bool rebuilt = s && s->isRunning();
        _eventDispatcher->addEventListenerWithFixedPriority(_listener, rebuilt ? next-- : (1 << 30));
    }
    void onExit() override
    {
        _eventDispatcher->removeEventListener(_listener);
        Layer::onExit();
    }
    void addItem(MenuItem* item) { addChild(item); _items.pushBack(item); }
    const Vector<MenuItem*>& items() const { return _items; }
    // the base moveToCurrentPage 0x7a28: CCEaseBounce (linear) MoveTo
    void moveLinear(float d) { runAction(ui_util::MoveTo10::create(1.0f * d, pagePos(page))); }

private:
    EventListenerTouchOneByOne* _listener = nullptr;  // fixed priority: removed in onExit
    Vector<MenuItem*> _items;
    Vec2 _origin;
    MenuItem* _selected = nullptr;
    bool _moving        = false;
    bool _active        = false;  // SlidingMenuGrid.state (+0xe8): 1 while a touch is tracked

    bool visibleChain() const
    {
        for (const Node* n = this; n; n = n->getParent())
            if (!n->isVisible()) return false;
        return true;
    }
    bool began(Touch* t)
    {
        if (!visibleChain() || ignoreInput) return false;
        _origin = ui_util::touchGL(t);  // touchOrigin is stored before the state test (0x7cb8)
        if (_active) return false;   // state != 0: a touch is already being tracked, refuse others (0x7cc2)
        _active   = true;            // state = 1 (0x7d08)
        _selected = nullptr;
        for (auto it : _items)
        {
            const Vec2 p = convertToNodeSpace(_origin);
            if (it->isVisible() && it->isEnabled() && it->rect().containsPoint(p))
            {
                _selected = it;
                break;
            }
        }
        if (_selected) _selected->selected();
        _moving   = false;
        moveDelta = 0.0f;
        return true;
    }
    void moved(Touch* t)
    {
#if AX_TARGET_PLATFORM == AX_PLATFORM_ANDROID
        // Android touch slop (COMPAT_DEBT P1): Android reports a resting finger's sub-pixel drift as moves, and any move
        // makes the original's grid treat the touch as a drag that never activates (ccTouchMoved sets bMoving, 0x784c), so
        // a real tap on a door or a level did nothing. As Android's own views (ViewConfiguration touch slop, 8 dp), moves
        // count only once the finger has left the slop around where it went down; then the delta is from that point as
        // in the original. The iPad's touch screen did not report such drift; PC and scripted runs are unchanged.
        if (!_moving)
        {
            static const float slop = [] {
                const float px = 8.0f * static_cast<float>(ax::Device::getDPI()) / 160.0f;
                const float scale = ax::Director::getInstance()->getRenderView()->getScaleX();
                return scale > 0.0f ? px / scale : px;
            }();
            if (ui_util::touchGL(t).distance(_origin) < slop) return;
        }
#endif
        moveDelta = ui_util::touchGL(t).x - _origin.x;
        if ((page == 0 && moveDelta > 0) || (page == pageCount - 1 && moveDelta < 0)) moveDelta *= 0.5f;
        setPosition(pagePos(page) + Vec2(std::roundf(moveDelta), 0));
        _moving = true;
    }
    void ended()
    {
        if (_moving)
        {
            bool changed = false;
            if (pageCount >= 2 && std::abs(static_cast<int>(moveDelta)) > 50)
            {
                if (moveDelta < 0 && page + 1 < pageCount) ++page, changed = true;
                else if (moveDelta >= 0 && page >= 1) --page, changed = true;
            }
            if (_selected) _selected->unselected();
            moveToPage(changed, false, 0.3f);
        }
        else if (_selected)
        {
            _selected->unselected();
            _selected->activate();
        }
        _selected = nullptr;
        _active   = false;
    }
    // -[SlidingMenuGrid ccTouchCancelled:] 0x79f8: unselected, state = 0; no activation, no page move, bMoving kept
    void cancelled()
    {
        if (_selected) _selected->unselected();
        _selected = nullptr;
        _active   = false;
    }
};

// ---------------------------------------------------------------------------------------------------------------
// §5 Layer_LevelSel
class LevelSelLayer : public Layer
{
public:
    std::function<void()> backToStageSel;
    static LevelSelLayer* create(int p)
    {
        auto l = new LevelSelLayer();
        l->initWith(p);
        l->autorelease();
        return l;
    }
    void initWith(int p)
    {
        Layer::init();
        Light::add(this, false);
        auto cheese = spr("uio_levelsel_cheese_total.png");
        cheese->setPosition(cp(225, 30));
        cheese->setScale(0.9f);
        addChild(cheese, 6);
        _eaten = Label::createWithBMFont("mice_font-hd.fnt", "0");
        _eaten->setPosition(cp(265, 30));
        _eaten->setAnchorPoint(Vec2(1.0f, 0.5f));
        addChild(_eaten, 6);
        auto slash = spr("uio_slash.png");
        slash->setPosition(cp(272, 30));
        addChild(slash, 6);
        _total = Label::createWithBMFont("mice_font-hd.fnt", "0");
        _total->setPosition(cp(289, 30));
        addChild(_total, 6);
        for (int i = 0; i < Document::kStages; ++i)
        {
            auto map = TMXTiledMap::create(StringUtils::format("levelsel_bg_stage0%d-hd.tmx", i + 1));
            if (!map) continue;
            map->setAnchorPoint(Vec2::ZERO);
            map->setPosition(0, 11);
            map->setScaleX(1.2f);
            map->setScaleY(1.0666667f);
            map->setVisible(false);
            auto deco = spr(StringUtils::format("uio_levelsel_walldeco_%s.png", Document::stageName(i)));
            deco->setPosition(map->getContentSize() * 0.5f);
            map->addChild(deco, 1);
            addChild(map, 0, i);
        }
        auto back = button("uio_stagenav_button_back", [this](Object*) {
            Menus::tapSound();
            if (_grid)
            {
                _grid->ignoreInput = true;
                dismiss(0.25f);
            }
            if (backToStageSel) backToStageSel();
            Light::hide(this, 0.3f);
        });
        back->setPosition(cp(-96, -208));
        auto menu = Menu::create(back, nullptr);
        menu->setPosition(384, 512);
        addChild(menu, 6);
        if (p <= 3) showLevelSel(p);
    }
    // §5.2 showLevelSel: 0xb040
    void showLevelSel(int s)
    {
        Light::show(this, 0.3f);
        if (_cur != -1)
            if (auto m = getChildByTag(_cur)) m->setVisible(false);
        if (auto m = getChildByTag(s)) m->setVisible(true);
        _cur = s;
        if (_window) _window->removeFromParent();
        const auto& doc = Document::get();
        _window = scoreWindow("uio_levelsel_score_window.png",
                              StringUtils::format("uio_levelsel_score_%s.png", Document::stageName(s)), doc.stageTotal(s));
        _window->setPosition(cp(160, 445));
        addChild(_window, 6);
        const int cleared = doc.recordCount(s);
        if (_grid) _grid->removeFromParent();
        _grid    = SlidingMenu::create();
        int eaten = 0;
        for (int n = 0; n < Document::kLevels; ++n)
        {
            int c = n < cleared ? doc.record(s, n)->cheeses : -1;
            if (n == cleared && c == -1) c = 0;
            Sprite* img = spr(c == -1 ? "uio_levelsel_veiled.png" : "uio_levelsel_unveiled.png");
            if (c > -1)
            {
                auto num = Label::createWithBMFont("mice_font-hd.fnt", std::to_string(n + 1));
                num->setPosition(img->getContentSize() * 0.5f);
                img->addChild(num);
            }
            if (c > 0)
            {
                auto mark = spr(StringUtils::format("uio_levelsel_cheese_eaten_0%d.png", c));
                mark->setPosition(38, 8);
                img->addChild(mark);
                eaten += c;
            }
            auto item = MenuItemSprite::create(img, nullptr, nullptr, [this, s, c](Object* o) {
                // LaunchLevel: 0xaeac (no sound; a locked level does nothing)
                if (c < 0) return;
                const int level = static_cast<MenuItem*>(o)->getTag();
                Menus::go(1, [s, level] { return PlayScene::create(Document::stageName(s), level + 1); });
            });
            item->setTag(n);
            item->setPosition(cp((n % 4) * 63.0f, 0).x, -(n / 4) * 72.0f * hf);
            _home.push_back(item->getPosition());
            _grid->addItem(item);
        }
        _grid->pagePos    = [](int pg) { return Vec2(cp(71, 380).x - pg * 768.0f, cp(71, 380).y); };
        _grid->moveToPage = [g = _grid](bool, bool, float d) { g->moveLinear(d); };
        _grid->setPosition(_grid->pagePos(0));
        addChild(_grid, 6, 5000);
        // dismiss:0 then muster:0.25
        const Vec2 c = cp(94.5f, -192.0f);
        for (size_t i = 0; i < _home.size(); ++i)
        {
            auto it = _grid->items().at(i);
            it->setPosition(6.0f * (_home[i] - c) + Vec2(2.0f * 63.0f, -72.0f));
            it->setOpacity(0);
            it->runAction(Spawn::create(ui_util::FadeIn10::create(0.25f), ui_util::MoveTo10::create(0.25f, _home[i]), nullptr));
        }
        _home.clear();
        _eaten->setString(std::to_string(eaten));
        _total->setString(std::to_string(Document::kLevels * 3));
    }

private:
    int _cur            = -1;
    SlidingMenu* _grid  = nullptr;
    Node* _window       = nullptr;
    Label* _eaten       = nullptr;
    Label* _total       = nullptr;
    std::vector<Vec2> _home;

    void dismiss(float d)
    {
        const Vec2 c = cp(94.5f, -192.0f);
        for (auto it : _grid->items())
            it->runAction(Spawn::create(ui_util::FadeOut10::create(d), ui_util::MoveBy10::create(d, 6.0f * (it->getPosition() - c)), nullptr));
    }
};

// §4.2 Layer_StageSel
std::vector<int>& prevVeil()
{
    static std::vector<int> v(Document::kStages, 1);  // sPrevStageVeilStatus, filled with 1 the first time
    return v;
}

class StageSelLayer : public Layer
{
public:
    LevelSelLayer* levelSel = nullptr;
    static StageSelLayer* create(int p, int mode, LevelSelLayer* ls)
    {
        auto l      = new StageSelLayer();
        l->levelSel = ls;
        l->initWith(p, mode);
        l->autorelease();
        return l;
    }
    void initWith(int p, int mode)
    {
        Layer::init();
        Light::add(this, false);
        auto floor = Sprite::create("uio_stagesel_floor_ipad-hd.jpg");
        floor->setPosition(cp(160, 84));
        addChild(floor, 0, 101);
        _scroller = SlidingMenu::create();
        const int last = Document::get().lastPlayableStage();
        for (int i = 0; i < Document::kStages; ++i)
        {
            const std::string name = Document::stageName(i);
            auto mini              = spr("uio_stagesel_wall_" + name + "_mini.png");
            auto item = MenuItemSprite::create(mini, nullptr, nullptr, [this](Object* o) { showLevelSelFor(static_cast<MenuItemSprite*>(o)); });
            // after the item is built (setNormalImage resets the anchor to (0,0)): 0x9792..0x97ce
            mini->setAnchorPoint(Vec2(0.085f, 0.0f));
            mini->setScaleX(1.2f);
            mini->setScaleY(1.0666667f);
            item->setTag(i);
            const float W  = mini->getContentSize().width;
            bool playable  = i <= last;
            if (mode == 2 && prevVeil()[i] == 0) playable = false;
            if (playable)
                prevVeil()[i] = 1;
            else
            {
                auto lock = spr("uio_levelsel_wall_disable.png");
                lock->setPosition(W * 0.5f, 87.0f * hf);
                item->addChild(lock, 1, 0x400);
                prevVeil()[i] = 0;
            }
            item->setUserData(reinterpret_cast<void*>(static_cast<intptr_t>(playable ? 1 : 0)));
            auto paper = spr("uio_stagesel_wallpaper_full_ipad.png");
            paper->setPosition(W * 0.5f, 148.0f * hf);
            item->addChild(paper, 2, 0x4D2);
            auto title = spr("uio_stagesel_title_" + name + ".png");
            title->setPosition(W * 0.5f, 230.0f * hf);
            title->setOpacity(i == 0 ? 255 : 0);
            item->addChild(title, 3, 0x4D3);
            for (int k = 0; k < 4 && (i == 0 || i == 3); ++k)
            {
                auto side = spr("uio_stagesel_wallpaper_side_ipad.png");
                if (i == 0) side->setPosition(-(146.0f * (k + 0.5f)) + (k + 1), 170.5f * hf - 6.7f);
                else side->setPosition(384.0f + 73.0f + 146.0f * k - (k + 1), 170.5f * hf - 6.5f);
                paper->addChild(side, 2);
            }
            item->setPosition(382.0f * i, 0);
            _scroller->addItem(item);
        }
        _scroller->pageCount  = Document::kStages;
        _scroller->pagePos    = [](int pg) { return Vec2(cp(160, 242).x - pg * 382.0f, cp(160, 242).y); };
        _scroller->moveToPage = [this](bool changed, bool sys, float d) { moveToCurrentPage(changed, sys, d); };
        _scroller->setPosition(_scroller->pagePos(0));
        addChild(_scroller, 2, 100);
        auto back = button("uio_stagenav_button_back", [](Object*) {
            Menus::tapSound();
            Director::getInstance()->replaceScene(Menus::fade(0.25f, Menus::mainMenu()));
        });
        back->setPosition(cp(-96, -208));
        _back = Menu::create(back, nullptr);
        _back->setPosition(384, 512);
        addChild(_back, 5, 102);

        if (mode == 1)
        {
            setActivePage(p);
            showStageSel(false);
        }
        else if (mode == 2)
        {
            Audio::sfx("sfx_stage_next");
            _scroller->page = p;
            moveToCurrentPage(true, true, 1.5f);
        }
    }
    // -[Layer_StageSel showStageSel:] 0x9238
    void showStageSel(bool show)
    {
        const float x = _scroller->getPositionX();
        auto floor    = getChildByTag(101);
        if (show)
        {
            Light::show(this, 0.25f);
            _scroller->setVisible(true);
            _scroller->runAction(Sequence::create(ui_util::MoveTo10::create(0.25f, Vec2(x, 242.0f * hf)), CallFunc::create([this] {
                _back->setOpacity(0);
                _back->setVisible(true);
                _back->runAction(ui_util::FadeIn10::create(0.3f));
            }), nullptr));
            floor->runAction(ui_util::MoveTo10::create(0.25f, cp(160, 84)));
        }
        else
        {
            Light::hide(this, 0.25f);
            _scroller->runAction(Sequence::create(ui_util::MoveTo10::create(0.25f, Vec2(x, 800.0f * hf)), CallFunc::create([this] {
                _scroller->setVisible(false);
                _back->setVisible(false);
            }), nullptr));
            floor->runAction(ui_util::MoveTo10::create(0.25f, cp(160, -397)));
        }
    }

private:
    SlidingMenu* _scroller = nullptr;
    Menu* _back            = nullptr;

    Node* title(int i)
    {
        if (i < 0 || i >= _scroller->pageCount) return nullptr;
        return _scroller->items().at(i)->getChildByTag(0x4D3);
    }
    // -[SlidingMenuStages setActivePage:] 0xb8f4: only page p's title becomes opaque (0xb928 tag 0x4d3, 0xb936 255); the
    // other titles keep their opacity (stage 0's is 255 from init, 0x9ad6..0x9aec)
    void setActivePage(int p)
    {
        if (auto t = title(p)) t->setOpacity(255);
        _scroller->page = p;
        _scroller->setPosition(_scroller->pagePos(p));
    }
    // -[SlidingMenuStages moveToCurrentPage:bySystem:dur:] 0xb674
    void moveToCurrentPage(bool changed, bool sys, float d)
    {
        const int page = _scroller->page;
        auto move      = EaseBackOut::create(ui_util::MoveTo10::create(1.0f * d, _scroller->pagePos(page)));
        if (sys)
        {
            auto item = static_cast<MenuItemSprite*>(_scroller->items().at(page));
            _scroller->runAction(Sequence::create(move, CallFunc::create([this, item] { openSesame(item); }), nullptr));
        }
        else
            _scroller->runAction(move);
        if (changed)
        {
            // 0xb796..0xb7a6: r1 = 1, -1 when fMoveDelta < 0; the faded title is page + r1 (the page left behind)
            if (auto t = title(_scroller->moveDelta < 0 ? page - 1 : page + 1)) t->runAction(ui_util::FadeOut10::create(1.0f * d));
            if (auto t = title(page)) t->runAction(ui_util::FadeIn10::create(1.0f * d));
        }
    }
    // callback_OpenSesame:data: 0x8e80
    void openSesame(MenuItemSprite* item)
    {
        prevVeil()[item->getTag()] = 1;
        item->setUserData(reinterpret_cast<void*>(static_cast<intptr_t>(1)));
        if (auto lock = item->getChildByTag(0x400))
            lock->runAction(Sequence::create(Spawn::create(ui_util::FadeOut10::create(0.3f), ScaleTo::create(0.3f, 1.5f), nullptr),
                                             RemoveSelf::create(true), nullptr));
    }
    // Callback_ShowLevelSel: 0x8fbc
    void showLevelSelFor(MenuItemSprite* item)
    {
        if (item->getUserData() == nullptr) return;
        for (auto it : _scroller->items()) static_cast<MenuItemSprite*>(it)->getNormalImage()->setOpacity(255);
        item->getNormalImage()->setOpacity(0);
        Audio::sfx("sfx_stage_tap");
        levelSel->showLevelSel(item->getTag());
        showStageSel(false);
    }
};

// §7 Layer_Extra
class ExtraLayer : public Layer
{
public:
    static ExtraLayer* create()
    {
        auto l = new ExtraLayer();
        l->init();
        l->autorelease();
        return l;
    }
    bool init() override
    {
        Layer::init();
        addWallAndLogo(this);
        Light::add(this, false);
        auto movieTo = [](const char* name, float t) {
            Audio::stopMusic();
            Menus::tapSound();
            Director::getInstance()->replaceScene(Menus::movie(name, t, [] { return Menus::extra(); }));  // no fade: see movie()
        };
        auto intro = button("uio_extrasel_button_intro", [movieTo](Object*) { movieTo("intro-hd", 0.0f); });
        intro->setPosition(cp(0, 20));
        auto ending = button("uio_extrasel_button_ending", [movieTo](Object*) { movieTo("ending_credits-hd", 0.0f); }, true);
        ending->setPosition(cp(0, -25));
        ending->setEnabled(Document::get().allLevelsCleared());
        auto credits = button("uio_extrasel_button_credits", [movieTo](Object*) { movieTo("ending_credits-hd", 18.0f); });
        credits->setPosition(cp(0, -70));
        auto back = button("uio_stagenav_button_back", [](Object*) {
            Menus::tapSound();
            Director::getInstance()->replaceScene(Menus::mainMenu());
        });
        back->setPosition(cp(-96, -208));
        auto menu = Menu::create(intro, ending, credits, back, nullptr);
        menu->setPosition(384, 512);
        addChild(menu, 5);
        return true;
    }
};
}  // namespace

namespace
{
// §6 textures each loading mode waits for (port file names of the original's .pvr.ccz / .jpg)
std::vector<std::string> loadingTextures(int mode)
{
    std::vector<std::string> v;
    if (mode == 1) v = {"objects-hd.png", "uii_inner-hd.png"};
    if (mode == 2) v = {"uio_mainmenu-hd.png", "uio_shadow-hd.png"};
    // 0x23fe2..0x2401c: the tiles only when the cache has no texture for them (textureForKey); the pair above always
    for (const char* t : {"tile_0002-hd.jpg", "tile_0001-hd.jpg"})
        if (Director::getInstance()->getTextureCache()->getTextureForKey(FileUtils::getInstance()->fullPathForFilename(t)) == nullptr)
            v.push_back(t);
    return v;
}
bool cached(const std::string& file)
{
    return Director::getInstance()->getTextureCache()->getTextureForKey(FileUtils::getInstance()->fullPathForFilename(file)) != nullptr;
}

// Layer_Loading 0x23d50 and its two subclasses
Scene* loadingScene(int mode, std::function<Scene*()> next)
{
    // Scene_Loading init loads only uio_mainmenu.plist (0x23c7a); uio_shadow comes in under the bar (mode 2 lists it)
    SpriteFrameCache::getInstance()->addSpriteFramesWithFile("uio_mainmenu-hd.plist");
    auto s  = Scene::create();
    auto bg = LayerColor::create(Color4B(160, 203, 193, 255));
    s->addChild(bg);
    auto bar = spr("uio_loading_bar.png");
    const float w = bar->getContentSize().width;
    if (mode == 0)
    {
        auto def = Sprite::create("Default-Portrait.png");
        def->setPosition(384, 512);
        bg->addChild(def, 0);
        auto frame = spr("uio_loading_frame_ipad.png");
        frame->setPosition(cp(160, 180));
        bg->addChild(frame, 2);
        bar->setPosition(cp(0, 180));
    }
    else
    {
        for (int i = 0; i < 12; ++i)
        {
            auto strip = spr("uio_loading_wall_ingame.png");
            strip->setPosition(32.0f + 64.0f * i, 240.0f * hf);
            strip->setScaleY(1.2f);
            bg->addChild(strip, 0);
        }
        auto logo = spr("uio_mainsel_logo.png");
        logo->setPosition(cp(160, 273));
        bg->addChild(logo, 100);
        auto frame = spr("uio_loading_frame_ingame_ipad.png");
        frame->setPosition(cp(159.5f, 180));
        bg->addChild(frame, 2);
        bar->setPosition(cp(160, 180).x - w, cp(160, 180).y);
    }
    bg->addChild(bar, 1);
    auto launched = std::make_shared<bool>(false);
    auto launch   = [mode, next, launched] {
        if (*launched) return;
        *launched = true;
        // launchNextScene: 0x23da4 (initial: always Scene_Logo), 0x24128 (mode 1 stops the music first)
        if (mode == 1) Audio::stopMusic();
        Director::getInstance()->replaceScene(Menus::fade(0.25f, mode == 0 ? Menus::logo() : next()));
    };
    // schedule:loadResources: interval:0.01, then addImageAsync per texture; imageLoaded: moves the bar
    bg->runAction(Sequence::create(DelayTime::create(0.01f), CallFunc::create([mode, bar, w, launch, bg] {
        // -[Layer_Loading_InterScene loadResources:] / -[CCTextureCache addImageAsync:target:selector:] (cocos2d 1.0):
        // a texture already in the cache calls imageLoaded: at once; another loads on the loader thread and calls back on
        // the main thread, the next frame on the oracle. Here: loaded now, imageLoaded: on the next frame, so the scene
        // switch is on the same frame on every machine (review 2026-12-01, scene-graph trace: Axmol's async loader
        // finished within the frame on this PC and the whole menu timeline ran one frame early).
        const std::vector<std::string> todo = loadingTextures(mode);
        auto loaded = std::make_shared<int>(0);
        const int n = static_cast<int>(todo.size());
        auto imageLoaded = [bar, w, loaded, n, launch] {
            ++*loaded;
            bar->setPositionX(cp(160, 180).x - w + w * static_cast<float>(*loaded) / static_cast<float>(n));
            if (*loaded >= n) launch();
        };
        if (n == 0) launch();
        int k = 0;
        for (const auto& t : todo)
        {
            if (cached(t))
            {
                imageLoaded();
                continue;
            }
            Director::getInstance()->getTextureCache()->addImage(t);
            if (t == "uio_shadow-hd.png") SpriteFrameCache::getInstance()->addSpriteFramesWithFile("uio_shadow-hd.plist");
            Director::getInstance()->getScheduler()->schedule([imageLoaded](float) { imageLoaded(); }, bg, 0.0f, 0, 0.0f, false,
                                                             StringUtils::format("imageLoaded_%d", k++));
        }
    }), nullptr));
    return s;
}
}  // namespace

namespace Menus
{
// CCTransitionScene onEnter (cocos2d 1.0 CCTransition.m:80) turns off touch dispatch only; Axmol's TransitionScene turns off
// the whole event dispatcher, which also silenced the per-frame events (the scripted action clock, the scene trace) for
// every transition frame (review 2026-12-01). Touches are blocked here by a swallowing listener ahead of all others.
class Fade10 : public TransitionFade
{
public:
    static Fade10* create(float d, Scene* s)
    {
        auto t = new Fade10();
        if (t->initWithDuration(d, s, Color3B::BLACK))
        {
            t->autorelease();
            return t;
        }
        delete t;
        return nullptr;
    }
    void onEnter() override
    {
        TransitionFade::onEnter();
        _eventDispatcher->setEnabled(true);
        _block = EventListenerTouchOneByOne::create();
        _block->setSwallowTouches(true);
        _block->onTouchBegan = [](Touch*, Event*) { return true; };
        _eventDispatcher->addEventListenerWithFixedPriority(_block, std::numeric_limits<int>::min() + 1);
    }
    void onExit() override
    {
        if (_block) _eventDispatcher->removeEventListener(_block), _block = nullptr;
        TransitionFade::onExit();
    }

private:
    EventListenerTouchOneByOne* _block = nullptr;
};
TransitionFade* fade(float d, Scene* s) { return Fade10::create(d, s); }

Scene* initialLoading() { return loadingScene(0, nullptr); }

void go(int mode, std::function<Scene*()> next)
{
    // +DoWeHaveToShowLoadingScene: 0x243a0: a missing tile texture, or objects (mode 1) / uio_mainmenu (mode 2)
    bool show = !cached("tile_0002-hd.jpg") || !cached("tile_0001-hd.jpg");
    if (!show) show = !cached(mode == 1 ? "objects-hd.png" : "uio_mainmenu-hd.png");
    if (show)
        Director::getInstance()->replaceScene(loadingScene(mode, std::move(next)));
    else
    {
        if (mode == 1) Audio::stopMusic();
        Director::getInstance()->replaceScene(fade(0.25f, next()));
    }
}

void tapSound() { Audio::sfx("sfx_button_tap"); }

Scene* logo()
{
    loadFrames();
    auto s     = Scene::create();
    auto layer = LayerColor::create(Color4B(0, 0, 0, 255));
    auto l     = spr("uio_mainsel_company_logo.png");
    l->setPosition(384, 512);
    layer->addChild(l);
    s->addChild(layer);
    // schedule:enterGame: interval:1.0 -> CCTransitionFade_SplashToMainMenu 0.2 s
    layer->runAction(Sequence::create(DelayTime::create(1.0f), CallFunc::create([] {
        Director::getInstance()->replaceScene(fade(0.2f, mainMenu()));
    }), nullptr));
    return s;
}

Scene* mainMenu()
{
    loadFrames();
    auto s    = Scene::create();
    auto main = MainMenuLayer::create();
    auto opts = OptionsLayer::create();
    // CCMultiplexLayerKeepAlive: only the active layer is in the tree; the other is kept alive
    main->retain();
    opts->retain();
    s->addChild(main);
    auto switchTo = [s, main, opts](int i) {
        Layer* from = i == 0 ? static_cast<Layer*>(opts) : main;
        Layer* to   = i == 0 ? static_cast<Layer*>(main) : opts;
        from->removeFromParentAndCleanup(false);
        s->addChild(to);
    };
    main->switchTo = switchTo;
    opts->switchTo = switchTo;
    // released with the scene
    s->setOnExitCallback([main, opts] {
        Director::getInstance()->getScheduler()->runOnAxmolThread([main, opts] {
            main->release();
            opts->release();
        });
    });
    menuMusic();
    return s;
}

Scene* levelSel(int stage, int openMode)
{
    loadFrames();
    auto s  = Scene::create();
    // -[Scene_LevelSel initWithParam:openMode:] 0x8c70 / 0x8c9a: Layer_StageSel first, then Layer_LevelSel. Their lights'
    // wander draws rand() at init, so the order decides which light takes which path (review 2026-12-01, scene-graph
    // trace: the paths were swapped)
    auto ss       = StageSelLayer::create(stage, openMode, nullptr);
    auto ls       = LevelSelLayer::create(stage);
    ss->levelSel  = ls;
    ls->backToStageSel = [ss] { ss->showStageSel(true); };
    s->addChild(ss, 1, 100);
    s->addChild(ls, 0, 101);
    menuMusic();
    return s;
}

Scene* extra()
{
    loadFrames();
    auto s = Scene::create();
    s->addChild(ExtraLayer::create());
    menuMusic();
    return s;
}

Scene* movie(const std::string& name, float t, std::function<Scene*()> next)
{
    auto s = Scene::create();
    s->addChild(LayerColor::create(Color4B(0, 0, 0, 255)));
    Audio::stopMusic();
    auto done = std::make_shared<bool>(false);
    auto finish = [done, next] {
        if (*done) return;
        *done = true;
        // -[Scene_Movie finishMoviePlay] 0x4a18: removeFromSuperview first, then the 0.25 s fade to the next scene
        if (auto run = Director::getInstance()->getRunningScene())
            if (auto p = run->getChildByTag(0x4d4f56)) p->removeFromParent();
        Director::getInstance()->replaceScene(fade(0.25f, next()));
    };
    std::string path = FileUtils::getInstance()->fullPathForFilename(name + ".mp4");
    // a copy cut at the start time by prepare_assets.py (v5: ending_credits-hd_from18.mp4) plays from 0: frame-exact,
    // no seek (Axmol's seek lands on the previous keyframe, so the original's initialPlaybackTime start was a stutter)
    if (t > 0.0f)
    {
        const std::string cut = FileUtils::getInstance()->fullPathForFilename(
            name + StringUtils::format("_from%d.mp4", static_cast<int>(t)));
        if (!cut.empty() && static_cast<float>(static_cast<int>(t)) == t)
        {
            path = cut;
            t    = 0.0f;
        }
    }
    if (path.empty())
    {
        s->runAction(CallFunc::create(finish));  // movie missing: go on (prepare_assets copies the .mp4 files)
        return s;
    }
    auto player = ui::MediaPlayer::create();
    player->setContentSize(Vec2(768, 1024));
    player->setPosition(Vec2(384, 512));
    player->setStyle(ui::MediaPlayer::StyleType::NONE);
    player->setUserInputEnabled(false);
    player->setFileName(path);
    // initialPlaybackTime (Credits: 18.0 s): MediaPlayer::play() opens the file asynchronously, and a seekTo before the
    // engine is open is ignored, so the seek is made when playback starts. The original's player opens at the start
    // time, so the port pauses at once, seeks, keeps the picture hidden and resumes 0.3 s later: neither the 0 s frames
    // nor their sound play (test-play 2026-11-30: they looked like a stutter; COMPAT_DEBT A2)
    auto seekPending = std::make_shared<bool>(t > 0);
    if (t > 0) player->setVisible(false);
    // the listener runs on the media engine's thread; work it posts to the main thread may arrive after a tap finished the
    // movie, which removed (and freed) the player: such work checks the shared done flag first (lifetime audit 2026-12-01)
    player->addEventListener([finish, player, t, seekPending, done](Object*, ui::MediaPlayer::EventType e) {
        if (e == ui::MediaPlayer::EventType::PLAYING && *seekPending)
        {
            *seekPending = false;
            Director::getInstance()->getScheduler()->runOnAxmolThread([player, t, done] {
                if (*done) return;  // finished (and the player removed) before this ran
                player->pausePlayback();
                player->seekTo(t);
                player->runAction(Sequence::create(DelayTime::create(0.3f), CallFunc::create([player] {
                                                       player->resumePlayback();
                                                       player->setVisible(true);
                                                   }),
                                                   nullptr));
            });
        }
        if (e == ui::MediaPlayer::EventType::COMPLETED || e == ui::MediaPlayer::EventType::ERROR)
            Director::getInstance()->getScheduler()->runOnAxmolThread(finish);
    });
    // -[Scene_Movie initWithMovieName:...] 0x4bf8 adds the player's view above the GL view while the scene is built,
    // before the CCTransitionFade runs: the video shows at once at full brightness over the transition. The
    // Director's notification node is drawn after the scene, transitions included (audit 2026-11-30: as a scene child
    // the video was faded in from black with the scene).
    // The video covers the whole screen from the first frame, so the 0.25 s fade under it is invisible in the original:
    // callers replace the scene WITHOUT a fade, and finish removes the player before fading out.
    // (A notification-node overlay was tried 2026-11-30: Axmol's MediaPlayer did not draw there.)
    s->addChild(player, 1, 0x4d4f56);
    player->play();
    auto touch          = EventListenerTouchOneByOne::create();
    touch->onTouchBegan = [finish](Touch*, Event*) {
        finish();  // any tap skips (ccTouchBegan 0x4998)
        return true;
    };
    s->getEventDispatcher()->addEventListenerWithSceneGraphPriority(touch, s);
    return s;
}
}  // namespace Menus
