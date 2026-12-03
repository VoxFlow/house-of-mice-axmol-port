// House of Mice play scene: one level, driven by the verified gameplay core (hom::Game) and drawn
// from its read-only snapshot. The app adds no game rules (COMPAT_DEBT A1).
#pragma once

#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "axmol.h"
#include "hom/game.h"
#include "hom/touch_adapter.h"
#include "Presenter.h"
#include "GameUI.h"
#include "Guides.h"
#include "AimHint.h"
#include "DrawSmoother.h"

class PlayScene : public ax::Scene
{
public:
    static PlayScene* create(const std::string& stage, int number);
    bool initWith(const std::string& stage, int number);
    void update(float delta) override;
    void onExit() override;
    void onEnterTransitionDidFinish() override;
    void onExitTransitionDidStart() override;
    void setTickDriven(bool on);  // the action pass per tick (play), HomActionManager
    void tick();                  // one action pass + stepFrame

private:
    struct PendingTouch
    {
        char phase;
        float x, y;  // window points, y down (the core's touch convention)
    };
    void restart();
    void stepFrame();      // one game tick and its drawing (update() runs it at 60 per second of real time)
    float _clock = 0.0f;   // real time not yet stepped
    // play builds: smooth drawing between ticks at any refresh rate (DrawSmoother.h, COMPAT_DEBT P8)
    std::unique_ptr<DrawSmoother> _smooth;
    void installSmoother();
    float pacedDelta(float delta);   // the frame time snapped to the display's refresh period (no timer noise)
    float _period = 0.0f, _paceDebt = 0.0f;
    bool _snapNext = false;          // the next tick is drawn as is (a level load)
    bool _snapBomb = false;          // the bomb's nodes are drawn as is (a warp)
    int _periodMiss = 0;             // frame times in a row far from the measured refresh period
    int _lastBombStatus = -1;
    bool _worldPaused = false;  // the world's nodes follow -[Layer_Game pause]
    void showMessage(const std::string& text);

    std::string _stage;
    int _number = 0;
    std::unique_ptr<hom::Game> _game;
    long _tick = 0;
    std::vector<PendingTouch> _touches;
    hom::TouchAdapter _input;  // one finger, whole points, no zero-length moves (core touch_adapter.h, COMPAT_DEBT P1)
    ax::Node* _world = nullptr;  // the tiled map's node: positioned at the core's map position
    std::unique_ptr<Presenter> _presenter;
    std::unique_ptr<GameUI> _ui;
    std::unique_ptr<Guides> _guides;
    int _stageIdx = 0;
    void goNext(bool fromResult);
    void nextInPlace(int stageIdx, int number, bool fromResult);
    ax::RefPtr<ax::Node> _pendingMaps;  // the next level's maps, swapped in at its reload (guide_load_full)
    ax::Node* _maps = nullptr;          // the current level's maps (child of _world)
    void toLevelSelect();
    float _aimBX = 0, _aimBY = 0, _aimCX = 0, _aimCY = 0;  // the current drag (window points, y down)
    bool _aimMoved = false;   // a move reached the bomb while it was held (curStatus 2): the trace is up
    ax::Vec2 _aimEndMap;      // that move's touch point in map space (the trace's end)
    ax::Label* _message = nullptr;
    ax::LayerColor* _flash = nullptr;  // the level (re)load white flash
    bool _flashFading = false;         // a fade action was running last frame
    bool _stopped = false;
    bool loadedCannon(float* cx, float* cy) const;  // a loaded cannon's window point (the hint's cannon tap)

    // the aim-path hint (AimHint.h, COMPAT_DEBT A5): what _game received since its load, the shadow predictor, the line
    std::shared_ptr<hint::Session> _hint;  // null when the hint cannot run (hint::active)
    std::unique_ptr<hint::Predictor> _hintPred;
    uint64_t _hintId = 0, _hintFirst = 0;  // the newest request; the first of the current aim or cannon
    char _hintKind = 0;                    // 'a' aiming, 'c' a loaded cannon, 0 none
    long _hintAsked = -100;                // tick of the newest request
    uint64_t _hintDrawn = 0;               // the result on screen
    ax::DrawNode* _hintLine = nullptr;
    void hintFrame();
    // a retry or next level: a session from that load (AimHint.h), used once the live game has captured the load
    std::shared_ptr<hint::Session> _hintNext;
    uint64_t _hintLoads = 0;  // the live game's rebase_count() when _hintNext started
    void hintBoundary(char k, std::shared_ptr<const hom::LevelFile> level, int mapW, int mapH);
    void hintLoaded();
    template <typename F>
    void hintEach(F f)
    {
        if (_hint) f(*_hint);
        if (_hintNext) f(*_hintNext);
    }
};
