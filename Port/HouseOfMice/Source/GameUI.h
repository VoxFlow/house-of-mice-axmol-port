// House of Mice: in-game UI (SourceTruth/ingame_ui_spec_20261111.md): the HUD (UserInterfaceLayer), the pause menu
// (UII_MainMenu) and the result screen (UII_Result). Positions are the original's convertPoint values (768 x 1024).
#pragma once

#include <functional>
#include <string>

#include "axmol.h"
#include "hom/game.h"

class GameUI
{
public:
    struct Callbacks
    {
        std::function<void()> retry, next, skip, levelSelect, mainMenu;  // next: result screen; skip: pause menu
        std::function<void(char)> gameOp;  // after each call into the game: 'P' pause_game, 'R' resume_game (the aim hint's log)
    };
    GameUI(ax::Scene* scene, int stage, int level, Callbacks cb);
    // once per frame; shows the result screen when the core reports the win
    // the pass order of the original's UI calls (B26/B27): updatePre handles what the original starts in the action pass
    // (callback_spawnBomb -> updateUI_RemainBombCount:, callback_BombExplosionCompleted -> showResultScreen) and returns
    // true when it started actions (the tick's shared zero-time step, Presenter::update); updatePost handles the update
    // pass (eatItem: -> updateUI_EatenCheeseCount:, from the world step)
    bool updatePre(hom::Game& game);
    void updatePost(hom::Game& game);
    bool menuOpen() const { return _pauseVisible; }
    bool resultOpen() const { return _resultShown || _resultClosing; }  // the layer swallows touches until hidden
    void hideResult();
    // -[UserInterfaceLayer resetUI:] 0xcc14, called by buildLevel (0x1214e) at every level build, quick or full
    void resetUI();
    void setLevel(int stage, int level) { _stage = stage, _level = level; }  // next level in place

private:
    void buildHud();
    void buildPause();
    void buildResult();
    void openPause();
    void closePause();
    void showResult(hom::Game& game);
    void showResultUI();

    ax::Scene* _scene;
    int _stage, _level;
    Callbacks _cb;
    hom::Game* _game = nullptr;
    // HUD
    ax::Sprite* _eaten[3]{};
    ax::Sprite* _cheeseFx[3]{};
    ax::Sprite* _bombIcon[3]{};
    int _shownEaten = 0;
    int _lastState = -1;
    uint64_t _lastBomb = 0;
    // pause
    ax::LayerColor* _pause = nullptr;
    ax::MenuItem* _nextItem = nullptr;
    bool _pauseVisible = false;
    // result
    ax::Layer* _result = nullptr;
    ax::Sprite* _light = nullptr;
    ax::Sprite* _resultCheese[3]{};
    ax::Sprite* _grade[4]{};
    ax::Node* _windows[4]{};
    ax::Sprite* _titles[3]{};
    ax::Sprite* _mice[6]{};
    ax::Menu* _resultMenu = nullptr;
    ax::MenuItem* _facebook = nullptr;
    bool _resultShown = false;
    bool _resultClosing = false;  // refreshGame: the light zooms out for 0.3 s before callback_HideUI
    int _cheeses = 0, _highIdx = -1;
};
