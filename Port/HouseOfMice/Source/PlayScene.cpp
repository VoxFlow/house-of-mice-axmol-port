// House of Mice play scene. The frame loop is the one the verification trace runner uses, checked bit-exact against
// the original: touches of the frame, one scheduler tick with the oracle's virtual-clock dt, enter_scene after the
// first tick, then render(). Drawing only reads Game::snapshot().
// Anything the core has not ported stops the level with its reason instead of guessing.
#include "UiUtil.h"
#include "HomActionManager.h"
#include "PlayScene.h"
#include "FrameClock.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include "Document.h"
#include "Audio.h"
#include "Menus.h"
#include "hom/level_file.h"

using namespace ax;

using frame_clock::frame_dt;  // FrameClock.h: the one definition

// the current level tick (PlayScene::stepFrame); before any level 0, after a level its last tick.
long hom_scene_tick = 0;
// the dt the original's CCDirector gives the frame about to run
float hom_next_frame_dt()
{
    return frame_dt(hom_scene_tick + 1);
}

namespace {
// the process-wide state the original keeps across levels (COMPAT_DEBT P7): rand() seeded once with srand(time(0))
// at launch (-[HoMAppDelegate applicationDidFinishLaunching:] 0x2bfc), and the firework accumulators
hom::Game::Carry& sharedCarry()
{
    static hom::Game::Carry c = [] {
        hom::Game::Carry k;
        k.rand_state = static_cast<uint32_t>(std::time(nullptr));
        return k;
    }();
    return c;
}
Node* mapsNode(TMXTiledMap* playMap, const std::string& map);  // below restart()
}  // namespace

// rand() for the menus: the original has one rand() stream, seeded once at launch (srand(time(0)) 0x2bfc), shared by
// the menus' draws (march delays, -[Layer_MainMenu spawnShadow] 0x5bca ...) and the game (review 2026-12-01: the menus
// drew from their own std::mt19937, so their timing differed and they did not advance the game's stream)
int32_t hom_shared_rand()
{
    return hom::AppleRand::step(sharedCarry().rand_state);
}

PlayScene* PlayScene::create(const std::string& stage, int number)
{
    auto s = new PlayScene();
    if (s->initWith(stage, number))
    {
        s->autorelease();
        return s;
    }
    delete s;
    return nullptr;
}

bool PlayScene::initWith(const std::string& stage, int number)
{
    if (!Scene::init())
        return false;
    _stage  = stage;
    _number = number;
    SpriteFrameCache::getInstance()->addSpriteFramesWithFile("objects-hd.plist");

    addChild(LayerColor::create(Color4B(0, 0, 0, 255)), -10);
    _message = Label::createWithSystemFont("", "Arial", 30);
    _message->setPosition(384, 512);
    _message->setDimensions(700, 0);
    _message->setHorizontalAlignment(TextHAlignment::CENTER);
    addChild(_message, 10);
    // Scene_Game's white flash layer: CCLayerColor ccc4(255,255,255,255), z 100, tag 0x400 (ingame_ui_spec 0), above the
    // game and every UI layer; refreshCurLevel: runs FadeIn 1/12 s, the reload, FadeOut 1/12 s on it (core "fade" node)
    _flash = LayerColor::create(Color4B(255, 255, 255, 255));
    addChild(_flash, 100, 0x400);

    auto touch = EventListenerTouchOneByOne::create();
    // one finger, as the original's single-touch view delivered (the first touch only; others ignored until it ends):
    // Android also turns multi-touch off in AppActivity; this guards every platform (audit 2026-12-01, P1)
    touch->onTouchBegan = [this](Touch* t, Event*) {
        if (_input.other_finger(t->getID())) return false;  // a second finger while one is down
        if (_ui && (_ui->menuOpen() || _ui->resultOpen())) return false;  // the menu layers own the touch
        _input.claim(t->getID());
        const float x = ui_util::touchView(t).x, y = ui_util::touchView(t).y;
        _touches.push_back({'D', x, y});
        return true;
    };
    touch->onTouchMoved = [this](Touch* t, Event*) {
        _touches.push_back({'M', ui_util::touchView(t).x, ui_util::touchView(t).y});
    };
    touch->onTouchEnded = [this](Touch* t, Event*) {
        _input.release();  // (Axmol's one-by-one listener only sends the claimed touch's moves and end)
        _touches.push_back({'U', ui_util::touchView(t).x, ui_util::touchView(t).y});
    };
    // a system interruption (Android gesture, call): the original's ccTouchCancelled path
    touch->onTouchCancelled = [this](Touch* t, Event*) {
        _input.release();
        _touches.push_back({'C', ui_util::touchView(t).x, ui_util::touchView(t).y});
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(touch, this);

    auto keys = EventListenerKeyboard::create();
    keys->onKeyPressed = [this](EventKeyboard::KeyCode code, Event*) {
        // Esc / Android back: the pause menu's "Level select" (the original has no back key)
        if (code == EventKeyboard::KeyCode::KEY_ESCAPE || code == EventKeyboard::KeyCode::KEY_BACK)
            toLevelSelect();
        if (code == EventKeyboard::KeyCode::KEY_H && _hint) hint::toggle();  // the aim-path hint (AimHint.h)
    };
    _eventDispatcher->addEventListenerWithSceneGraphPriority(keys, this);

    for (int i = 0; i < Document::kStages; ++i)
        if (_stage == Document::stageName(i)) _stageIdx = i;
    restart();
    GameUI::Callbacks cb;
    cb.retry = [this] {
        if (!_game) return;
        if (_stopped)  // an unported path stopped the level
        {
            Director::getInstance()->replaceScene(PlayScene::create(_stage, _number));
            return;
        }
        // the result's Retry closes the result (refreshGame: 0x12c9c); the HUD Reset (menuCallbackReset: 0xd00c) only
        // reloads, so it must not start the result's modal close (it swallowed touches for 0.3 s; review 2026-11-30)
        if (_ui->resultOpen()) _ui->hideResult();
        if (_hint)
        {
            const hint::Next* n = _hint->nexts.empty() ? nullptr : &_hint->nexts.back();
            hintBoundary('Y', n ? n->level : _hint->level, n ? n->mapW : _hint->mapW, n ? n->mapH : _hint->mapH);
        }
        _game->retry();
    };
    cb.next        = [this] { goNext(true); };
    cb.skip        = [this] { goNext(false); };
    cb.levelSelect = [this] { toLevelSelect(); };
    cb.gameOp      = [this](char k) {
        hintEach([k](hint::Session& h) { h.op(k); });
    };
    cb.mainMenu    = [] {
        // UII_MainMenu menuCallBack_MainMenu: 0x14264
        Audio::stopMusic();
        Menus::go(2, [] { return Menus::mainMenu(); });
    };
    _ui = std::make_unique<GameUI>(this, _stageIdx, _number - 1, cb);
    if (_world && _presenter)
    {
        // tutorial guides: map nodes on the world, YouHave3Mice on the UI layer (under the pause and result layers)
        auto uiNode = Node::create();
        addChild(uiNode, 5);
        _guides = std::make_unique<Guides>(_world, uiNode, _stageIdx, _number - 1);
        _presenter->eventHook = [this](hom::Game& g, const std::string& w, uint64_t s) {
            if (w == "guide_load_full" && _pendingMaps)  // next level in place: buildMap: swaps the map at the reload
            {
                _maps->removeFromParent();
                _maps = _pendingMaps.get();
                _world->addChild(_maps, -2);
                _pendingMaps = nullptr;
            }
            if ((w == "guide_load_full" || w == "guide_load_quick") && _ui) _ui->resetUI();  // buildLevel 0x1214e
            // drawn at once, not slid into (DrawSmoother): a warp turns the bomb (sprite_rot), a reload moves everything
            if (w == "sprite_rot") _snapBomb = true;  // a warp turns the bomb: its nodes only (audit 2026-12-01)
            if (w == "guide_load_full" || w == "guide_load_quick") _snapNext = true;  // a reload moves everything
            _guides->onEvent(g, w, s);
        };
    }
    scheduleUpdate();
    return true;
}

// UII_Result menuCallBack_Next 0x129c8 (fromResult) / UII_MainMenu menuCallBack_SkipLevel: 0x1475c: CanPlayNextLevel
// decides. 1 (and 2 from the pause menu): CDocument::LoadLevel and the level reload in place, same Layer_Game and
// b2World (hom::Game::next_level, oracle-verified: nxr_lr01, nxs_lr01); the music keeps running.
void PlayScene::goNext(bool fromResult)
{
    int s = 0, l = 0;
    const int r = Document::get().canPlayNextLevel(_stageIdx, _number - 1, &s, &l);
    if (r == 1 || (r == 2 && !fromResult))
        nextInPlace(s, l + 1, fromResult);
    else if (r == 2)  // the next stage was just unlocked: its level select, with the unlock animation
        Menus::go(2, [s] { return Menus::levelSel(s, 2); });
    else if (r == 3 && fromResult)
        Director::getInstance()->replaceScene(
            Menus::movie("ending_credits-hd", 0.0f, [] { return Menus::mainMenu(); }));  // no fade: see Menus::movie
}

void PlayScene::nextInPlace(int stageIdx, int number, bool fromResult)
{
    const std::string stage = Document::stageName(stageIdx);
    char name[64];
    std::snprintf(name, sizeof name, "%s_%04d.lvl", stage.c_str(), number);
    const std::string path = FileUtils::getInstance()->fullPathForFilename(name);
    hom::LevelFile level;
    std::string err;
    // FileUtils, not fopen: on Android the level files are assets inside the APK (an fopen failure fell back to a new scene)
    auto playMap = path.empty() || !hom::parse_level_text(FileUtils::getInstance()->getStringFromFile(path), name, &level, &err)
                       ? nullptr
                       : TMXTiledMap::create(level.map + "-hd.tmx");
    if (!_game || _stopped || !playMap)  // nothing to reload in place
    {
        Director::getInstance()->replaceScene(PlayScene::create(stage, number));
        return;
    }
    const int mapW = static_cast<int>(playMap->getMapSize().width * playMap->getTileSize().width);
    const int mapH = static_cast<int>(playMap->getMapSize().height * playMap->getTileSize().height);
    _pendingMaps = mapsNode(playMap, level.map);
    _stage = stage;
    _stageIdx = stageIdx;
    _number = number;
    if (_ui)
    {
        if (fromResult) _ui->hideResult();
        _ui->setLevel(_stageIdx, _number - 1);
    }
    if (_guides) _guides->setLevel(_stageIdx, _number - 1);
    if (_hint)
    {
        auto lf = std::make_shared<const hom::LevelFile>(level);
        // the current session's own record (nexts: the level the session plays now, for a retry's new session)
        _hint->nexts.push_back({lf, mapW, mapH, fromResult});
        hintBoundary('N', lf, mapW, mapH);
    }
    _game->next_level(std::move(level), mapW, mapH, fromResult);
}

// UII_Result menuCallBack_LevelSelect: 0x12874 / UII_MainMenu 0x14144: stop the music, level select of this stage
void PlayScene::toLevelSelect()
{
    Audio::stopMusic();
    Menus::go(2, [s = _stageIdx] { return Menus::levelSel(s, 1); });
}

// Play: the action pass runs per tick while this scene is on screen (HomActionManager::tickDriven); a transition in or out
// runs it per frame (its own actions).
void PlayScene::onEnterTransitionDidFinish()
{
    Scene::onEnterTransitionDidFinish();
    setTickDriven(true);
}
void PlayScene::onExitTransitionDidStart()
{
    setTickDriven(false);
    Scene::onExitTransitionDidStart();
}
void PlayScene::setTickDriven(bool on)
{
    if (auto am = dynamic_cast<HomActionManager*>(Director::getInstance()->getActionManager())) am->tickDriven = on;
}
void PlayScene::tick()
{
    auto am = dynamic_cast<HomActionManager*>(Director::getInstance()->getActionManager());
    if (am && am->tickDriven) am->tickPass(hom_next_frame_dt());  // the action pass, then the tick (cocos2d 1.0 order)
    {
        HomActionManager::TickScope scope(am && am->tickDriven ? am : nullptr);
        stepFrame();
    }
}

void PlayScene::onExit()
{
    setTickDriven(false);
    if (_game) sharedCarry() = _game->carry();
    if (_smooth) _smooth->uninstall();  // the next scene draws without this one's world
    Scene::onExit();
}

void PlayScene::showMessage(const std::string& text)
{
    _message->setString(text);
}

namespace
{
// the play map and, behind its tile layers, the iPad frame map (two tiles wider), under the entities.
// -[Layer_Game buildMap:] 0x11f14..0x11f36: the frame map is a child of the play map at z -1, position (-64, 0), so it is
// drawn before the play map's layers (z >= 0); review 2026-11-30 (scene-graph trace): it was a sibling drawn on top.
Node* mapsNode(TMXTiledMap* playMap, const std::string& map)
{
    auto maps = Node::create();
    maps->addChild(playMap, -2);
    if (auto frameMap = TMXTiledMap::create(map + "-ipad_frame-hd.tmx"))
    {
        frameMap->setPosition(-64.0f, 0.0f);
        playMap->addChild(frameMap, -1);
    }
    return maps;
}
}  // namespace

void PlayScene::restart()
{
    char name[64];
    std::snprintf(name, sizeof name, "%s_%04d.lvl", _stage.c_str(), _number);
    const std::string path = FileUtils::getInstance()->fullPathForFilename(name);
    hom::LevelFile level;
    std::string err;
    // FileUtils, not fopen: on Android the level files are assets inside the APK
    if (path.empty() || !hom::parse_level_text(FileUtils::getInstance()->getStringFromFile(path), name, &level, &err))
    {
        _stopped = true;
        showMessage(std::string("Cannot load ") + name + "\n" + err + "\nRun Tools/prepare_assets.py");
        return;
    }
    // Layer_Game.tileMapWidth/HeightInPixels from <map>-hd.tmx; the iPad build draws <map>-ipad_frame-hd.tmx
    // (two tiles wider) behind it.
    auto playMap = TMXTiledMap::create(level.map + "-hd.tmx");
    if (!playMap)
    {
        _stopped = true;
        showMessage("Cannot load map " + level.map + "-hd.tmx");
        return;
    }
    const int mapW = static_cast<int>(playMap->getMapSize().width * playMap->getTileSize().width);
    const int mapH = static_cast<int>(playMap->getMapSize().height * playMap->getTileSize().height);
    // Layer_Game: a NodeGrid, so a CCRipple3D can run on the whole game layer (generateFragments 0xc5bc)
    auto gameLayer = NodeGrid::create();
    addChild(gameLayer, 0);
    _world = Node::create();
    gameLayer->addChild(_world, 0);
    _maps = mapsNode(playMap, level.map);
    _world->addChild(_maps, -2);

    _presenter.reset();
    _presenter = std::make_unique<Presenter>(_world);
    _game = std::make_unique<hom::Game>(level, mapW, mapH);
    _hint.reset();
    _hintNext.reset();
    _hintPred.reset();
    _hintLine = nullptr;  // (a child of the old world)
    _hintKind = 0;
    if (hint::active())
    {
        _hint = std::make_shared<hint::Session>();
        _hint->level = std::make_shared<const hom::LevelFile>(level);
        _hint->mapW = mapW, _hint->mapH = mapH;
        _hint->carry = sharedCarry();
        _game->capture_rebases(true);
    }
    _game->set_carry(sharedCarry());
    _game->set_level_cleared([this](int32_t cheeses, float elapsed) {
        const int32_t r = Document::get().levelCleared(_stageIdx, _number - 1, cheeses, elapsed);  // saves
        // not into _hintNext: a result before the live load is the old level's (the new session switches in at the load
        // tick, before any win of its own level)
        if (_hint) _hint->cleared.push_back(r);
        return r;
    });
    _game->create_ui_layers();
    _game->refresh_cur_level(false);
    _tick = 0;
    installSmoother();
}

void PlayScene::installSmoother()
{
    _smooth.reset();
    if (!_world) return;
    _smooth = std::make_unique<DrawSmoother>();
    _smooth->install(this, _world);  // the whole scene (HUD and pause layers included); the map is the camera
    if (auto rv = Director::getInstance()->getRenderView()) _smooth->pixelScale = std::max(1e-3f, rv->getScaleX());
    _snapNext       = true;
    _lastBombStatus = -1;
    // camera drag: -[Layer_Game ccTouchesMoved:] moves the map by each move, through camera_lookat:dt:-1 (clipped, truncated
    // to whole points per move). While the layer owns a drag the camera is drawn where the core is plus the moves not yet
    // delivered (the touches wait for the next tick), replayed move by move in the core's float order (core Game::touch,
    // camera_lookat), so the drawn camera is the position the core reaches at the tick. Audit 2026-12-01: drawing the
    // interpolated camera on frames with no pending move jumped it back a tick on every tick frame, and one summed move
    // truncated once differed from the per-move truncation. Draw only: hit tests and the game use the core's map position.
    _smooth->cameraLead = [this](Vec2* w) {
        if (!_game || !_game->layer_dragging()) return false;
        constexpr float H = 1024.0f;  // the core's win_height_points (iPad portrait)
        const float lo = static_cast<float>(1024 - _game->map_h_px());
        float x = _game->map_x(), y = _game->map_y(), prev = _game->layer_prev_y();
        for (const auto& t : _touches)
        {
            if (t.phase != 'M') break;  // an end or a new touch: the drag's pending part stops there
            const float ty = std::round(t.y);  // the core gets whole points (stepFrame)
            const float target = (y + ((H - ty) - (H - prev))) - 512.0f;
            float c = target + 512.0f;
            if (c > 0.0f) c = 0.0f;
            else if (!(c >= lo)) c = lo;
            x    = 64.0f;
            y    = static_cast<float>(static_cast<int32_t>(c));
            prev = ty;
        }
        *w = Vec2(x, y);
        return true;
    };
    // aim trace: drawn to the newest touch every frame (positions only; the per-move rebuild and its pulse stay per tick)
    _smooth->extraDraw = [this](const Vec2& wd) {
        if (!_game || !_aimMoved || _game->cur_status_of_bomb() != 2 || !_presenter->aimShown()) return;
        const PendingTouch* last = nullptr;
        for (const auto& t : _touches)
            if (t.phase == 'M') last = &t;
        if (!last) return;
        Vec2 gen;
        if (!_game->bomb_gen_pos(&gen.x, &gen.y)) return;
        _presenter->layoutAim(gen, Vec2(last->x - wd.x, (1024.0f - last->y) - wd.y),
                              [this](Node* n, const Vec2& p) { _smooth->overridePosition(n, p); });
    };
}

// The frame time snapped to a whole number of display refreshes when it is within 0.3 ms of one: the OS's timer noise
// would otherwise show as speed wobble. The refresh period is measured (vsync paces the frames), so 59.94 or 74.97 Hz
// need no table; the snapped time never drifts from real time by more than 2 ms (the debt is paid back at once).
float PlayScene::pacedDelta(float delta)
{
    if (delta <= 0.0f) return delta;
    if (_period <= 0.0f) _period = delta;
    else if (std::fabs(delta - _period) < 0.15f * _period) _period += 0.05f * (delta - _period), _periodMiss = 0;
    else if (++_periodMiss >= 30) _period = delta, _periodMiss = 0;  // a seed from a hitch, or the display changed
    float used = delta;
    for (int k = 1; k <= 3; ++k)
        if (std::fabs(delta - k * _period) < 0.0003f)
        {
            used = k * _period;
            break;
        }
    _paceDebt += delta - used;
    if (std::fabs(_paceDebt) > 0.002f) used += _paceDebt, _paceDebt = 0.0f;
    return used;
}


// The original advances one scheduler tick per frame of a 60 Hz iPad (C001: Box2D step 0.03 per tick; actions and the
// level clock on the frame dt). The port steps its game by real time at the same 60 ticks per second, whatever the
// display's refresh: a tick whenever half a tick or more of real time has built up (60 Hz: exactly one per frame, no
// 0/2 alternation; 75 Hz: four in five frames), at most 4 per frame (a stall drops the backlog). Without this the game
// ran one tick per rendered frame, and vsync on a 75 Hz display held frames to two refreshes (audit
// 2026-11-30).
void PlayScene::update(float delta)
{
    constexpr float kTick = 1.0f / 60.0f;
    _clock += std::min(_smooth ? pacedDelta(delta) : delta, 0.25f);
    int n = 0;
    while (_clock >= 0.5f * kTick && n < 4)
    {
        _clock -= kTick;
        tick();
        ++n;
    }
    if (n == 4 && _clock > 0.5f * kTick) _clock = 0.0f;
    // the drawn point between the last two ticks: _clock is in [-0.5, 0.5) ticks past the last tick's due time, so the
    // drawing runs a constant half tick behind the rounding clock (one tick behind real time)
    // A 60 Hz display (59.94 included) ticks once per frame: draw the newest tick, as the original did, instead of half a
    // tick behind for nothing (audit 2026-12-01: about 8 ms of added latency at 60 Hz)
    if (_smooth) _smooth->alpha = std::fabs(_period - kTick) < 0.0001f ? 1.0f : _clock / kTick + 0.5f;
}

void PlayScene::stepFrame()
{
    if (!_game || _stopped) _flash->setOpacity(0);  // keep a stop message readable
    if (_smooth && (!_game || _stopped)) _smooth->hold();
    if (!_game)
        return;
    if (_stopped)
    {
        return;
    }
    if (_smooth) _smooth->beginTick();
    ++_tick;
    hom_scene_tick = _tick;  // the level tick of the frame being drawn (hom_next_frame_dt)
    // aim trace: -[Bomb ccTouchMoved:] 0x1714c, while curStatus is 2, takes the touch in map space (convertTouchToNodeSpace)
    // and builds the trace from BombPathManager.bombPos to it (first addBombPath:, then updateDirectionOfCurPath:)
    auto aimMove = [this](char phase, float x, float y) {
        if (phase == 'M' && _game->cur_status_of_bomb() == 2)
        {
            _aimMoved  = true;
            _aimEndMap = Vec2(x - _game->map_x(), (1024.0f - y) - _game->map_y());
        }
    };
    for (const auto& t : _touches)
    {
        if (t.phase == 'D') _aimBX = _aimCX = t.x, _aimBY = _aimCY = t.y;
        else _aimCX = t.x, _aimCY = t.y;
        // whole points, as the iPad delivered them (UITouch locations on a non-retina iPad are whole points, and the oracle
        // input files carry whole points). A scaled PC window gives fractional points, and the camera drag truncates to
        // whole points after every move (camera_lookat), so fractions were lost on each move and drags ran behind the
        // finger (audit 2026-12-01: a 200 pt drag moved the map 144 pt at 144 moves). Replays and the dev driver are whole
        // points already, so scripted runs are unchanged.
        // UIKit sends touchesMoved only when the touch's location changed, so the original never saw a move to the point
        // it already had. Its handlers divide by that distance: -[RailObj ccTouchMoved:] 0x1ea20 normalises the delta
        // from previousLocationInView with no zero check, so a zero-length move set the rail thumb to NaN and it vanished
        // (sewer 9 and 10, user report 2026-12-02). Axmol (Android and PC) sends moves without a change, and the whole
        // points above turn small finger moves into none, so such moves are not delivered (COMPAT_DEBT P1). The adapter
        // is core code (hom/touch_adapter.h) so tools/hom_input_stress.cpp replays exactly this.
        float tx = 0.0f, ty = 0.0f;
        if (!_input.deliver(t.phase, t.x, t.y, &tx, &ty)) continue;
        aimMove(t.phase, tx, ty);
        _game->touch(t.phase, tx, ty);
        hintEach([&](hint::Session& h) { h.touch(t.phase, tx, ty); });
    }
    _touches.clear();
    _game->tick(frame_dt(_tick));
    hintEach([](hint::Session& h) { h.tick(); });
    hintLoaded();
    if (_tick == 1)
        _game->enter_scene();
    _game->render();

    if (!_game->fatal().empty())
    {
        _stopped = true;
        showMessage("Stopped: not ported yet\n" + _game->fatal() + "\n\nReset or Menu to continue");
    }
    const bool uiStarted = _ui && _ui->updatePre(*_game);  // action-pass UI (stepped with the Presenter's, below)
    {
        // CCFadeIn update: opacity = 255 t; CCFadeOut: 255 (1 - t); between actions the layer keeps its last opacity
        // A finished action is removed in the tick that completes it (its update(1) is not visible here): after a
        // FadeOut the layer ends at 0, so no running fade after one means 0.
        std::vector<hom::ActiveAction> f;
        _game->node_actions("fade", &f);
        if (f.empty() && _flashFading) _flash->setOpacity(0);
        _flashFading = false;
        for (const auto& a : f)
        {
            if (a.what == "fade_in") _flash->setOpacity(static_cast<uint8_t>(255.0f * a.t));
            if (a.what == "fade_out") _flash->setOpacity(static_cast<uint8_t>(255.0f * (1.0f - a.t)));
            _flashFading = true;
        }
    }
    _world->setPosition(_game->map_x(), _game->map_y());
    // the dt of this tick, as the core was stepped with it (the original's actions advance by the director's dt: 16667 us, not
    // 1/60 s; review 2026-12-01: CCBlink's strict half-slice test showed the tesla beam 1 tick in 4 instead of 2)
    _presenter->update(*_game, frame_dt(_tick), uiStarted);
    if (_game->layer_paused() != _worldPaused)
    {
        // -[Layer_Game pause] 0xf9d4 / resume 0xfa0c (the result screen, the pause menu): the layer's scheduler and every
        // child's actions; the world's nodes are its children here (review 2026-12-01: the cheese kept jumping and a rail
        // thumb kept moving under the result screen)
        _worldPaused = _game->layer_paused();
        std::function<void(Node*)> walk = [&](Node* n) {
            if (_worldPaused) n->pause();
            else n->resume();
            for (auto c : n->getChildren()) walk(c);
        };
        walk(_world);
    }
    if (_ui) _ui->updatePost(*_game);  // update-pass UI: first step next tick
    Vec2 gFrom, gTo;
    Vec2 genPos;
    const bool hasGen = _game->bomb_gen_pos(&genPos.x, &genPos.y);
    if (_game->cur_status_of_bomb() != 2) _aimMoved = false;  // removeBombPath at touch end / cancel / swipe timeout
    if (_aimMoved && hasGen)
        _presenter->setAimMap(true, genPos, _aimEndMap);
    else if (_guides && _guides->aimTrace(&gFrom, &gTo))  // the aim guide drives the same trace (tutorial_spec 4)
    {
        const float mx = _game->map_x(), my = _game->map_y();
        _presenter->setAim(true, mx + gFrom.x, 1024.0f - (my + gFrom.y), mx + gTo.x, 1024.0f - (my + gTo.y));
    }
    else
        _presenter->setAim(false, _aimBX, _aimBY, _aimCX, _aimCY);
    if (_guides) _guides->update(*_game);
    hintFrame();
    if (_smooth)
    {
        const int st = _game->cur_status_of_bomb();
        const bool snapAll  = _snapNext || _tick <= 1;
        const bool snapBomb = _snapBomb || (st != _lastBombStatus && (st == 5 || _lastBombStatus == 5));
        std::unordered_set<Node*> snapNodes;
        if (snapBomb) _presenter->bombNodes(*_game, &snapNodes);  // a warp moves and turns the bomb, nothing else
        _snapNext = _snapBomb = false;
        _lastBombStatus = st;
        _smooth->excluded.clear();
        _smooth->anchored.clear();
        if (auto t = _presenter->trackLayer()) _smooth->excluded.insert(t);  // trails: points in map space
        if (_hintLine) _smooth->excluded.insert(_hintLine);                  // the hint line: map space too
        if (auto b = _presenter->burst()) _smooth->excluded.insert(b), _smooth->anchored.push_back(b);  // fixed on screen
        _smooth->endTick(snapAll, snapNodes);
    }
}

// ---- the aim-path hint (AimHint.h, COMPAT_DEBT A5) ----
// A retry or next level of the live game: the current session records it (its replay stays valid until the new session is
// ready) and a new session starts from it, with no ops yet. The live game loads the level a few ticks later (after the
// fade), and captures the state its empty world keeps then; hintLoaded switches to the new session at that point.
void PlayScene::hintBoundary(char k, std::shared_ptr<const hom::LevelFile> level, int mapW, int mapH)
{
    if (k == 'Y') _hint->op('Y');
    else _hint->op('N', static_cast<int>(_hint->nexts.size()) - 1);
    if (_hintNext)
    {
        // a second retry or next before the first one's load: which load is which is not known, so keep the long replay
        // until the next boundary
        _hintNext.reset();
        return;
    }
    if (!level) return;
    auto s = std::make_shared<hint::Session>();
    s->level = std::move(level);
    s->mapW = mapW, s->mapH = mapH;
    s->tick0 = _tick;
    s->quick = k == 'Y';
    _hintNext = std::move(s);
    _hintLoads = _game->rebase_count();
}

void PlayScene::hintLoaded()
{
    if (!_hintNext || _game->rebase_count() == _hintLoads) return;
    auto r = _game->last_rebase();
    if (_game->rebase_count() == _hintLoads + 1 && r && hom::Game::rebase_clean(*r))
    {
        _hintNext->rebase = std::move(r);
        _hint = std::move(_hintNext);
    }
    _hintNext.reset();
}

void PlayScene::hintFrame()
{
    if (!_hint || !_world) return;
    constexpr long kSpan = 720;  // up to 12 s after the release (or the cat, a hazard, the win), as the dev assist
    // what would happen: the bomb released now at the last touch point (while the original's trace is up), or a tap on
    // the loaded cannon now (no finger down, no menu)
    char kind = 0;
    std::vector<hint::Op> hyp;
    float cx = 0, cy = 0;
    Vec2 gen;
    const bool menus = _ui && (_ui->menuOpen() || _ui->resultOpen());
    if (hint::enabled() && !menus && _game->game_state() != 1)
    {
        if (_aimMoved && _game->cur_status_of_bomb() == 2 && _game->bomb_gen_pos(&gen.x, &gen.y))
        {
            kind = 'a';
            hyp.push_back({'U', 0, std::round(_aimCX), std::round(_aimCY)});
            hyp.push_back({'T', static_cast<int>(kSpan), 0.0f, 0.0f});
        }
        else if (!_input.finger_down() && loadedCannon(&cx, &cy))
        {
            kind = 'c';
            hyp.push_back({'D', 0, cx, cy});
            hyp.push_back({'T', 2, 0.0f, 0.0f});
            hyp.push_back({'U', 0, cx, cy});
            hyp.push_back({'T', static_cast<int>(kSpan), 0.0f, 0.0f});
        }
    }
    if (kind != _hintKind)
    {
        _hintKind = kind;
        _hintFirst = _hintId + 1;  // only results of this aim (or cannon) are drawn
        _hintAsked = -100;
    }
    // a new prediction each tick the worker is idle (the game keeps moving: rails, cannons, the finger): the line follows
    // at 60 Hz when a replay takes under a tick, and a slower replay lowers the rate instead of copying the session for
    // requests that get replaced. (Every 4 ticks before 2026-12-02: the line moved at 15 Hz, which stuttered on a 32-bit Android 13 phone.)
    if (!_hintPred && kind) _hintPred = std::make_unique<hint::Predictor>();
    if (kind && _tick != _hintAsked && _hintPred->idle())
    {
        _hintAsked = _tick;
        _hintPred->request(++_hintId, std::make_shared<const hint::Session>(*_hint), std::move(hyp));
    }
    if (!kind)
    {
        if (_hintLine) _hintLine->setVisible(false);
        _hintDrawn = 0;
        return;
    }
    if (!_hintLine)  // made on the first use: a game with the hint off has no extra node
    {
        _hintLine = DrawNode::create();
        _world->addChild(_hintLine, 50);  // on the map, above the entities (as the dev assist's line)
    }
    const uint64_t newest = _hintPred->latestId();
    if (newest == 0 || newest < _hintFirst)
    {
        _hintLine->setVisible(false);
        return;
    }
    _hintLine->setVisible(true);
    if (newest == _hintDrawn) return;
    const hint::Result r = _hintPred->latest();  // copied only when it is new
    _hintDrawn = r.id;
    // the dev assist's line (user choice 2026-12-02): the whole path from the bomb, red, green when the shot reaches the
    // cat, with a dot where it ends
    _hintLine->clear();
    const Color4F c = r.good ? Color4F(0.2f, 1.0f, 0.3f, 1.0f) : Color4F(1.0f, 0.3f, 0.25f, 1.0f);
    for (const auto& seg : r.path)
        for (size_t i = 1; i < seg.size(); ++i)
            _hintLine->drawSegment(Vec2(seg[i - 1].first, seg[i - 1].second), Vec2(seg[i].first, seg[i].second), 2.5f, c);
    if (!r.path.empty() && !r.path.back().empty())
        _hintLine->drawDot(Vec2(r.path.back().back().first, r.path.back().back().second), 12.0f, c);
}


bool PlayScene::loadedCannon(float* cx, float* cy) const
{
    if (!_game) return false;
    for (const auto& e : _game->entities())
        if (e->kind == hom::EntityKind::Cannon && !e->destroyed && e->cannon_state == 3 && e->loaded_bomb)
        {
            *cx = std::round(e->inst.x + _game->map_x());
            *cy = std::round(1024.0f - (e->inst.y + _game->map_y()));
            return true;
        }
    return false;
}

