// House of Mice: in-game UI (see GameUI.h). Section numbers refer to SourceTruth/ingame_ui_spec_20261111.md.
#include "GameUI.h"

#include <cstdio>
#include <cstdlib>

#include "Document.h"
#include "UiUtil.h"
#include "Audio.h"

using namespace ax;

namespace {
using ui_util::anim;
using ui_util::button;
using ui_util::fr;
using ui_util::spr;
void sfx(const std::string& n)
{
    Audio::sfx(n);
}

// ScoreWindow (§3.4): placeholders and three mice_font labels
struct ScoreWindow
{
    static Node* create()
    {
        auto w = Node::create();
        const char* icons[3] = {"uii_resultsel_score_clock_placeholder.png", "uii_resultsel_score_newrecord.png",
                                "uii_resultsel_score_overtime.png"};
        for (int i = 0; i < 3; ++i)
        {
            auto s = spr(icons[i]);
            s->setVisible(false);
            w->addChild(s, 0, 10 + i);
        }
        auto p = spr("uii_resultsel_score_placeholder.png");
        p->setVisible(false);
        w->addChild(p, 0, 20);
        struct L { int tag; float x; Vec2 anchor; };
        for (L l : {L{30, -22.0f, Vec2(1, 0.5f)}, L{31, -4.0f, Vec2(0, 0.5f)}, L{32, 180.0f, Vec2(1, 0.5f)}})
        {
            auto lab = Label::createWithBMFont("mice_font-hd.fnt", "00");
            lab->setAnchorPoint(l.anchor);
            lab->setPosition(l.x, 0);
            lab->setScale(0.85f);
            lab->setVisible(false);
            w->addChild(lab, 1, l.tag);
        }
        return w;
    }
    // setValues:score:isNewRecord: 0x28778. ivar timerHolderType (+0xe4) picks the placeholder icon and survives between
    // calls (the windows live on across Next in place): 2 on the > 60 s branch (0x28858), else nr ? 1 : 0
    // (0x28898..0x2889c); an empty slot (s <= 0, 0x287e2) shows the icon of the last type (0x2882c..0x28838).
    static int holderType(Node* w) { return static_cast<int>(reinterpret_cast<intptr_t>(w->getUserData())); }  // 0 at creation
    static void setHolderType(Node* w, int v) { w->setUserData(reinterpret_cast<void*>(static_cast<intptr_t>(v))); }
    static void set(Node* w, float e, int s, bool nr)
    {
        for (int t : {10, 11, 12, 20, 30, 31, 32}) w->getChildByTag(t)->setVisible(false);
        auto sec = static_cast<Label*>(w->getChildByTag(30));
        auto ms  = static_cast<Label*>(w->getChildByTag(31));
        auto sc  = static_cast<Label*>(w->getChildByTag(32));
        if (s <= 0)
        {
            w->getChildByTag(20)->setVisible(true);
            w->getChildByTag(10 + holderType(w))->setVisible(true);
            return;
        }
        sc->setString(StringUtils::format("%02d", s));
        sc->setVisible(true);
        if (e > 60.0f)
        {
            setHolderType(w, 2);
            w->getChildByTag(12)->setVisible(true);
            return;
        }
        const int secs = static_cast<int>(e);
        sec->setString(StringUtils::format("%02d", secs));
        ms->setString(StringUtils::format("%03d", static_cast<int>((e - static_cast<float>(secs)) * 1000.0f)));
        sec->setVisible(true);
        ms->setVisible(true);
        setHolderType(w, nr ? 1 : 0);
        w->getChildByTag(10 + holderType(w))->setVisible(true);
    }
    static void blink(Node* w)
    {
        for (int t : {10, 11, 12, 30, 31, 32})
            if (auto n = w->getChildByTag(t); n && n->isVisible())
                n->runAction(ui_util::RepeatForever10::create(Sequence::create(ui_util::FadeOut10::create(0.25f), ui_util::FadeIn10::create(0.25f), nullptr)));
    }
};

// Layer_Modal (0x24e00 / 0x24e74): UII_MainMenu and UII_Result register at the highest priority and, while visible,
// claim every touch (their own menu, a child drawn above, gets it first): the HUD and the game see nothing.
void makeModal(Node* layer)
{
    auto l = EventListenerTouchOneByOne::create();
    l->setSwallowTouches(true);
    l->onTouchBegan = [layer](Touch*, Event*) { return layer->isVisible(); };
    layer->getEventDispatcher()->addEventListenerWithSceneGraphPriority(l, layer);
}
}  // namespace

GameUI::GameUI(Scene* scene, int stage, int level, Callbacks cb) : _scene(scene), _stage(stage), _level(level), _cb(std::move(cb))
{
    SpriteFrameCache::getInstance()->addSpriteFramesWithFile("uii_inner-hd.plist");
    buildHud();
    buildPause();
    buildResult();
}

// §1 UserInterfaceLayer
void GameUI::buildHud()
{
    auto hud = Layer::create();
    _scene->addChild(hud, 5);
    auto reset = button("uii_gamesel_button_reset", [this](Object*) {
        if (_cb.retry) _cb.retry();
    });
    reset->setPosition(144.0f, 469.33333f);
    reset->setScale(1.2f);  // the original sets 1.2 twice on the reset item (the menu item keeps 1.0)
    auto menuBtn = button("uii_gamesel_button_menu", [this](Object*) { openPause(); });
    menuBtn->setPosition(288.0f, 469.33333f);
    auto m = Menu::create(reset, menuBtn, nullptr);
    m->setPosition(384.0f, 512.0f);
    hud->addChild(m, 0, 0x401);
    for (int i = 0; i < 3; ++i)
    {
        const Vec2 p(55.2f + 60.0f * i, 981.33333f);
        auto empty = spr("uii_gamesel_cheese_eaten_empty.png");
        empty->setScale(0.95f);
        empty->setPosition(p);
        hud->addChild(empty, 0);
        _eaten[i] = spr("uii_gamesel_cheese_eaten.png");
        _eaten[i]->setPosition(p);
        _eaten[i]->setVisible(false);
        hud->addChild(_eaten[i], 1);
        _cheeseFx[i] = spr("effect_paticle_cheese0001.png");
        _cheeseFx[i]->setPosition(p);
        _cheeseFx[i]->setScale(0.5f);
        _cheeseFx[i]->setVisible(false);
        hud->addChild(_cheeseFx[i], 2);
        _bombIcon[i] = spr("uii_remain_bomb_idle.png");
        _bombIcon[i]->setPosition(50.4f + 76.8f * i, 38.4f);
        _bombIcon[i]->setVisible(false);
        hud->addChild(_bombIcon[i], 0, 0x64 + i);
    }
}

// §2 UII_MainMenu
void GameUI::buildPause()
{
    _pause = LayerColor::create(Color4B(0, 0, 0, 128));
    _pause->setVisible(false);
    _scene->addChild(_pause, 6, 3);
    makeModal(_pause);
    auto cont = button("uii_menusel_button_continue", [this](Object*) { closePause(); });
    cont->setPosition(0.0f, 160.0f);
    _nextItem = button("uii_menusel_button_nextlevel", [this](Object*) {
        closePause();
        if (_cb.skip) _cb.skip();
    }, true);
    _nextItem->setPosition(0.0f, 53.33333f);
    auto lsel = button("uii_menusel_button_levelselect", [this](Object*) {
        if (_cb.levelSelect) _cb.levelSelect();
    });
    lsel->setPosition(0.0f, -53.33333f);
    auto main = button("uii_menusel_button_mainmenu", [this](Object*) {
        if (_cb.mainMenu) _cb.mainMenu();
    });
    main->setPosition(0.0f, -160.0f);
    auto m = Menu::create(cont, _nextItem, lsel, main, nullptr);
    m->setPosition(384.0f, 512.0f);
    _pause->addChild(m, 1, 0x3e8);
}

void GameUI::openPause()
{
    if (!_game || _pauseVisible || _resultShown) return;
    _game->pause_game();
    if (_cb.gameOp) _cb.gameOp('P');
    _pause->setVisible(true);
    _pauseVisible = true;
    const int r = Document::get().canPlayNextLevel(_stage, _level, nullptr, nullptr);
    _nextItem->setEnabled(r != -1 && r != 3);
}

void GameUI::closePause()
{
    _pause->setVisible(false);
    _pauseVisible = false;
    if (_game)
    {
        _game->resume_game();
        if (_cb.gameOp) _cb.gameOp('R');
    }
}

// §3.2 UII_Result
void GameUI::buildResult()
{
    _result = Layer::create();
    _result->setVisible(false);
    _scene->addChild(_result, 6, 2);
    makeModal(_result);
    _light = spr("uii_resultsel_light.png");
    _light->setPosition(384.0f, 512.0f);
    _result->addChild(_light, 0, 0x7b);
    struct M { Vec2 p; float s, r; bool flip; };
    const M mice[6] = {{{50, 200}, 1.0f, 7, true},   {{71, 148}, 0.8f, 11, true},  {{123, 135}, 0.8f, -7, true},
                       {{184, 138}, 0.76f, 11, false}, {{250, 146}, 0.88f, -6, false}, {{280, 230}, 0.9f, -17, false}};
    for (int k = 0; k < 6; ++k)
    {
        _mice[k] = spr("result_mouse_excellent_0001.png");
        _mice[k]->setPosition(mice[k].p.x * 2.4f, mice[k].p.y * 2.1333334f);
        _mice[k]->setScale(mice[k].s);
        _mice[k]->setRotation(mice[k].r);
        _mice[k]->setFlippedX(mice[k].flip);
        _mice[k]->setVisible(false);
        _result->addChild(_mice[k], -1, 0x64 + k);
    }
    const char* grades[4] = {"passable", "good", "great", "excellent"};
    for (int i = 0; i < 4; ++i)
    {
        _grade[i] = spr(StringUtils::format("uii_resultsel_font_%s.png", grades[i]));
        _grade[i]->setPosition(384.0f, 836.26666f);
        _grade[i]->setVisible(false);
        _result->addChild(_grade[i], 1);
    }
    const char* titles[3] = {"1st", "2nd", "3rd"};
    for (int i = 0; i < 4; ++i)
    {
        const Vec2 p = i < 3 ? Vec2(384.0f, (245.0f - 28.0f * i) * 2.1333334f) : Vec2(324.0f, 640.0f);
        if (i < 3)
        {
            _titles[i] = spr(StringUtils::format("uii_resultsel_score_%s.png", titles[i]));
            _titles[i]->setPosition(p);
            _titles[i]->setVisible(false);
            _result->addChild(_titles[i], 0);
        }
        _windows[i] = ScoreWindow::create();
        _windows[i]->setPosition(p);
        _windows[i]->setVisible(false);
        _result->addChild(_windows[i], 1);
    }
    for (int i = 0; i < 3; ++i)
    {
        _resultCheese[i] = spr("uii_resultsel_cheese_eaten.png");
        _resultCheese[i]->setVisible(false);
        _result->addChild(_resultCheese[i], 1);
    }
    auto retry = button("uii_resultsel_button_retry", [this](Object*) {
        if (_cb.retry) _cb.retry();
    });
    retry->setPosition(-168.0f, -288.0f);
    auto next = button("uii_resultsel_button_next", [this](Object*) {
        if (_cb.next) _cb.next();
    });
    next->setPosition(168.0f, -288.0f);
    auto exit = button("uii_resultsel_button_exit", [this](Object*) {
        if (_cb.levelSelect) _cb.levelSelect();
    });
    exit->setPosition(0.0f, -373.33333f);
    // Facebook (§3.3): the original posts the new best score through Facebook's 2011 REST API (shut down); the port
    // opens the game's page, linked from the same binary (COMPAT_DEBT A2). No selected sprite, created disabled.
    _facebook = MenuItemSprite::create(spr("uii_gamesel_button_facebook.png"), nullptr, nullptr, [](Object*) {
        const char* url = "https://www.facebook.com/houseofmice";
        Application::getInstance()->openURL(url);
    });
    _facebook->setPosition(-210.0f, 10.666667f);
    _facebook->setEnabled(false);
    _facebook->setVisible(false);
    _resultMenu = Menu::create(retry, next, exit, _facebook, nullptr);
    _resultMenu->setPosition(384.0f, 512.0f);
    _resultMenu->setVisible(false);
    _result->addChild(_resultMenu, 1, 0x3e8);
}

void GameUI::showResult(hom::Game& game)
{
    _resultShown = true;
    _cheeses = game.eaten_cheese();
    const float elapsed = game.time_elapsed();
    _highIdx = game.result_top3();  // CDocument::LevelCleared ran in the core at showResultScreen (PlayScene answers)
    _facebook->setEnabled(_highIdx == 0);  // 0x13490: only for a new best score
    _facebook->setVisible(_highIdx == 0);
    _result->setVisible(true);
    _light->stopAllActions();
    _light->setScale(4.0f);
    _light->setOpacity(255);
    if (auto rec = Document::get().record(_stage, _level))
        for (int i = 0; i < 3; ++i) ScoreWindow::set(_windows[i], rec->elapsed[i], rec->score[i], false);
    ScoreWindow::set(_windows[3], elapsed, Document::calcScore(_cheeses, elapsed), _highIdx != -1);
    _light->runAction(Sequence::create(ScaleTo::create(0.3f, 2.5f), CallFunc::create([this] { showResultUI(); }), nullptr));
}

// callback_ShowUI 0x12fb0 and showScoreEffect 0x12e78
void GameUI::showResultUI()
{
    _resultMenu->setVisible(true);
    const float y = 725.33333f;
    const float xs[3][3] = {{384, 0, 0}, {336, 432, 0}, {276, 384, 492}};
    for (int i = 0; i < _cheeses && i < 3; ++i)
    {
        _resultCheese[i]->setVisible(true);
        _resultCheese[i]->setPosition(xs[_cheeses - 1][i], y);
    }
    _grade[std::min(_cheeses, 3)]->setVisible(true);
    for (auto t : _titles) t->setVisible(true);
    for (auto w : _windows) w->setVisible(true);
    if (_cheeses == 3)
    {
        for (auto m : _mice)
        {
            m->setVisible(true);
            m->runAction(ui_util::RepeatForever10::create(Animate::create(anim("result_mouse_excellent_", 4, 0.07f))));
        }
    }
    // [gameLayer pause] (0x13268) is the core's, in its own callback_ShowUI (Game::show_result_screen), stepped in the
    // core's action pass after the earlier targets (a rail thumb's move). Calling it from here paused the core before its
    // tick, one rail step early (review 2026-12-01, scene-graph sweep: the thumb stopped 2.8 px short under the result).
    _windows[3]->setScale(3.0f);
    _windows[3]->runAction(Sequence::create(EaseBounceOut::create(ScaleTo::create(0.4f, 1.2f)), CallFunc::create([this] {
        if (_highIdx >= 0 && _highIdx < 3) ScoreWindow::blink(_windows[_highIdx]);
    }), nullptr));
}

// -[UII_Result refreshGame:] 0x12c9c (Retry, Next): the light (tag 0x7b) runs Sequence(Spawn(ScaleBy(0.3, 4.0),
// FadeOut 0.3), callback_HideUI) and resetUI:1 hides everything else at once; the layer stays visible (and modal) until
// callback_HideUI hides it, so the light zooms out over the white reload flash.
void GameUI::hideResult()
{
    _resultShown   = false;
    _resultClosing = true;
    _light->stopAllActions();
    _light->runAction(Sequence::create(Spawn::create(ScaleBy::create(0.3f, 4.0f), ui_util::FadeOut10::create(0.3f), nullptr),
                                       CallFunc::create([this] {
                                           _result->setVisible(false);  // callback_HideUI
                                           _resultClosing = false;
                                       }),
                                       nullptr));
    _resultMenu->setVisible(false);
    for (auto c : _resultCheese) c->setVisible(false);
    for (auto g : _grade) g->setVisible(false);
    for (auto ti : _titles) ti->setVisible(false);  // resetUI:1 hides the 3 rank titles too
    for (auto m : _mice) m->stopAllActions(), m->setVisible(false);
    for (auto w : _windows)
    {
        w->setVisible(false);
        for (auto c : w->getChildren()) c->stopAllActions(), c->setOpacity(255);
    }
}

// resetUI (§1.4): all three bomb icons stop, show the idle frame and become visible; the cheese icons clear. Every level
// build calls it (PlayScene's event hook on guide_load_full / guide_load_quick), also a Reset before the first launch.
void GameUI::resetUI()
{
    for (auto b : _bombIcon) b->stopAllActions(), b->setSpriteFrame(fr("uii_remain_bomb_idle.png")), b->setVisible(true);
    for (int i = 0; i < 3; ++i) _eaten[i]->setVisible(false), _cheeseFx[i]->setVisible(false);
    _shownEaten = 0;
    _lastBomb   = 0;
}

bool GameUI::updatePre(hom::Game& game)
{
    _game = &game;
    bool started = false;
    // a bomb spawned: updateUI_RemainBombCount:(RemainCount - 1): icons from there up play the delete animation and hide
    uint64_t newest = 0;
    for (const auto& e : game.entities())
        if (e->kind == hom::EntityKind::Bomb && !e->destroyed) newest = std::max(newest, e->serial);
    if (newest != 0 && newest != _lastBomb)
    {
        _lastBomb = newest;
        for (int i = 2; i >= game.remain_count() - 1 && i >= 0; --i)
            if (_bombIcon[i]->isVisible())  // 0xf212: if visible, stopAllActions and (re)run the delete animation
            {
                auto icon = _bombIcon[i];
                icon->stopAllActions();
                icon->runAction(Sequence::create(Animate::create(anim("uii_remain_bomb_", 12, 0.04f)), CallFunc::create([icon] {
                    icon->setVisible(false);
                }), nullptr));
                started = true;
            }
    }
    // the win sets gameState 1; a retry keeps it 1 until the fade's loadLevel, so only the edge opens the screen
    if (game.game_state() == 1 && _lastState != 1 && !_resultShown) showResult(game), started = true;
    _lastState = game.game_state();
    return started;
}

void GameUI::updatePost(hom::Game& game)
{
    _game = &game;
    // updateUI_EatenCheeseCount:
    while (_shownEaten < game.eaten_cheese() && _shownEaten < 3)
    {
        const int i = _shownEaten++;
        _eaten[i]->setVisible(true);
        _cheeseFx[i]->setVisible(true);
        auto fx = _cheeseFx[i];
        fx->runAction(Sequence::create(Animate::create(anim("effect_paticle_cheese", 10, 0.04f)), CallFunc::create([fx] {
            fx->setVisible(false);
        }), nullptr));
    }
}
