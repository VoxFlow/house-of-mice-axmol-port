// House of Mice: the in-game tutorial guides (InGameGuideManager + UserInterfaceLayer guide methods,
// SourceTruth/tutorial_spec_20261111.md). Pure presentation: driven by the core's guide_* events, it never touches
// game state (spec section 6). Guide nodes live on the world node (the original's tiled map) at z 12 and scroll with it;
// "You have 3 mice" lives on the UI layer.
#pragma once

#include <string>
#include <vector>

#include "axmol.h"
#include "hom/game.h"

class Guides
{
public:
    Guides(ax::Node* world, ax::Node* ui, int stage, int level);
    ~Guides();
    void onEvent(hom::Game& game, const std::string& what, uint64_t serial);
    // next level in place: loadGuideData reads the new level at the reload (guide_load_full)
    void setLevel(int stage, int level) { _stage = stage, _level = level; }
    void update(hom::Game& game);  // pause follows the game layer
    // the aim guide drives the game's aim trace (BombPathManager): from the bomb to the hand, in map pixels
    bool aimTrace(ax::Vec2* from, ax::Vec2* to) const;

private:
    struct Entry { std::string ref; int type; };
    std::vector<Entry> _list;  // current level's guides (loadGuideData)
    ax::Node* _world;
    ax::Node* _ui;
    int _stage, _level;
    ax::Sprite* _hand = nullptr;
    ax::Sprite* _bubble[9]{};
    ax::Sprite* _aimCaption = nullptr;
    bool _aimTrace = false;
    ax::Vec2 _traceFrom;
    bool _paused = false;

    const Entry* find(const std::string& ref) const;
    void addToMap(ax::Node* n);
    void show(int type, const hom::Game& game, const hom::Entity* e);
    void showBubble(int i, ax::Vec2 p);
    void showArrow(int i, ax::Vec2 p, int rot, int dir);
    void hide(float d);
    void hideCallback();
    void aimTouch();
    void aimDrag1();
    void aimDrag2();
    void aimRelease();
    void replayTouchAndHold();
    void newCaption(const std::string& frame, bool zeroOpacity);
};
