// House of Mice: the visual and audio layer over the verified gameplay core (SourceTruth/visual_spec_20261111.md,
// SourceTruth/sound_map_20261111.md). It only reads hom::Game (entities, running actions, events, sounds) and never
// changes game state, so the oracle-verified simulation is unaffected by anything here.
#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "axmol.h"
#include "hom/game.h"

class Presenter
{
public:
    explicit Presenter(ax::Node* world);
    ~Presenter();
    // once per tick, after the core's tick and render (0 to 4 ticks per frame in play, P8)
    // stepAlso: something else (the HUD) started actions from the action pass this tick (one shared zero-time step)
    void update(hom::Game& game, float dt, bool stepAlso = false);
    // other listeners of the core's events (the tutorial guides); called after the Presenter's own handling
    std::function<void(hom::Game&, const std::string&, uint64_t)> eventHook;
    // the aim trace while the bomb is held (window points of the touch begin and current position)
    void setAim(bool on, float bx, float by, float cx, float cy);
    // the same trace from map-space points (the bomb's aim: from its level-file position to the touch)
    void setAimMap(bool on, const ax::Vec2& start, const ax::Vec2& end);
    void stopAllSounds();
    // for the DrawSmoother (play builds): nodes it must leave alone or keep fixed on screen, the aim trace's layout at a
    // drawn touch (positions only: the per-move rebuild and its pulse stay per tick), and the bomb's sprite (draw log)
    ax::Node* trackLayer() const { return _trackLayer; }
    ax::Node* burst() const { return _burst; }
    bool aimShown() const { return _aimOn; }
    void layoutAim(const ax::Vec2& start, const ax::Vec2& end, const std::function<void(ax::Node*, const ax::Vec2&)>& put) const;
    ax::Node* bombSprite(const hom::Game& game) const;
    void bombNodes(const hom::Game& game, std::unordered_set<ax::Node*>* out) const;  // sprite, shadow, overlays
    std::vector<std::pair<std::string, int>> _sources;  // playing CDSoundSource stand-ins (file, audio id)

private:
    struct Visual
    {
        hom::EntityKind kind{};
        ax::Node* root    = nullptr;  // entity node (map space)
        ax::Sprite* main  = nullptr;  // the entity sprite
        ax::Sprite* shadow = nullptr;
        ax::Sprite* extra1 = nullptr;  // class-specific: cheese glow / cannon base / warp overlay / cat face root ...
        ax::Sprite* extra2 = nullptr;  // cheese effect / cannon ignition / cat tail ...
        ax::Node* catFace  = nullptr;
        ax::Sprite* catFaceSpr = nullptr;
        ax::Sprite* pupils[2]  = {nullptr, nullptr};
        ax::Sprite* eyeballs[2] = {nullptr, nullptr};
        ax::Sprite* eyelids[2]  = {nullptr, nullptr};
        ax::Sprite* catBody = nullptr;
        ax::Sprite* catTail = nullptr;
        ax::DrawNode* lightning = nullptr;
        // TeslaCoil sprTipSparks[2] (§9): the sprite and its cocos2d property state, stepped from the core's tip actions
        struct MagAnim  // a CCAnimate's elapsed time and shown frame (cocos2d 1.0 step rules)
        {
            float e = 0.0f;
            bool first = true;
            int idx = 0;
        };
        struct Tip
        {
            ax::Sprite* s = nullptr;
            bool outOn = false, inOn = false;  // the charge's fade-out / ramp-in action was running last frame
            float outT = 0.0f, inT = 0.0f, inDur = 1.0f;
            ax::Color3B c{60, 100, 225}, outC0{60, 100, 225}, inC0{60, 100, 225};  // TintTo start colours
            float op = 0.0f, sc = 1.0f, outSc0 = 1.0f, inSc0 = 1.0f;
            bool vis = true;
        } tips[2];
        bool teslaOn   = false;  // beam / lightning shown last frame (emitTesla)
        bool beamStarted = false;  // the blink has taken its first step
        float beamTime = 0.0f;   // seconds since emitTesla (the beam's RepeatForever(CCBlink(1.0, 15)))
        std::vector<ax::Sprite*> rail;  // rail + terminals
        int lastHp = 0;
        // bomb rolling (CCMyAnimate / setRealPos)
        float lastX = 0.0f, lastY = 0.0f, rollDist = 0.0f;  // last_realPos: (0,0) until the first move; bomb_speed
        float fireT = -1.0f;   // seconds since launchCannonBomb (the fire loop's own clock), -1 before
        float sweatT = -1.0f;  // seconds since update_1Sec added spr_Sweat, -1 before
        bool shaken = false;   // a decreaseHP shake ran: RotateTo left the sprite at rotation 0
        float scaleX = 1.0f, scaleY = 1.0f, scaleFromX = 1.0f, scaleFromY = 1.0f;  // brick: current / ScaleTo start
        bool scaleToSeen = false;
        ax::Sprite* bombLoading = nullptr;  // cannon sprBombLoading (createSprites 0x21086)
        ax::Sprite* bombAngry   = nullptr;  // cannon sprBombAngry (0x2113a)
        int lastCannonState = -1;
        ax::Sprite* ffEffect = nullptr;  // magnet sprEffectForceField (generateForceFieldEffect 0x22984)
        bool ffActive = false;           // the effect is shown (first object in / an empty-cone leave)
        std::vector<char> ffEvents;      // this tick's cone calls in order: 'E' first in, 'L' a leave that left it empty
        bool effFresh = false;                  // the init loop has not taken its first step
        bool effInitOn = true, effEntryOn = false;  // the effect's init loop / an entry's loop runs
        int effShown = 0;                       // the effect's frame index on screen
        bool pullOn = false;                    // the sprite's RepeatForever(aniPulling) runs
        // pull: aniPulling (0.08 s); eff: aniEffectForceField (0.16 s), shared by the init and entry loops; ign: the cannon
        // ignition loop
        MagAnim pull, eff, ign;
        float angryT = -1.0f, launchT = -1.0f;  // seconds since callback_Loaded / shotBomb, -1 when none
        int rollFrame = 0;
        bool rolledOnce = false;
        bool stopMoved = false;  // -[Bomb stopMoving] this tick: bomb_speed = 0 after this tick's setRealPos
        bool sparkleSeen = false;  // the eaten-cheese sparkle animation has started (core effect_cheese)
        bool placed = false;  // a static Item was positioned once (its JumpBy loops own the position afterwards)
        bool catBusy = false;  // mocking / dying owns the cat sprite
    };
    Visual& build(hom::Game& game, const hom::Entity& e);
    static void catBeginStateMachine(Visual* pv);  // -[Cat callback_BeginStateMachine] 0x19108
    void updateEntity(hom::Game& game, const hom::Entity& e, Visual& v, float dt);
    void onEvent(hom::Game& game, const std::string& what, uint64_t serial);
    void playSound(const std::string& name, bool loop = false);
    static ax::SpriteFrame* frame(const std::string& name);
    static std::string seqFrame(const std::string& prefix, int index1);  // prefix + %04d + ".png"

    ax::Node* _world;
    std::unordered_map<uint64_t, Visual> _vis;
    ax::Sprite* _burst = nullptr;
    bool _burstPlaced = false;  // the burst got its fixed Layer_Game position (showBombDyingAni)
    ax::Vec2 _burstScreen;
    // aim trace (§15): ten Trace nodes on the map at z 1, each with a child "uii_aim_trace.png" sprite
    std::vector<ax::Node*> _aim;
    bool _aimOn = false;
    float _aimKey[4] = {0, 0, 0, 0};  // the drag the trace was last built for (BombPath buildPath runs per move)
    // bomb track (§4 Track): the game's CCMotionStreak / CCRibbon, ported in Ribbon.cpp
    ax::Node* _trackLayer = nullptr;  // map z 1: the bomb tracks (RibbonStreak nodes, Ribbon.h)
    uint64_t _trackBomb = 0;          // bomb serial of the current streak (0: none)
    bool _trackNew = false;           // a new streak starts at the next point (roll, bounce, warpNow)
    ax::Vec2 _trackStart;             // warpNow: the streak's first point (the exit), not the last frame's position
    bool _trackStartSet = false;
    int _trackNewCount = 0;  // addNewTrack calls in the tick that set _trackNew
    std::vector<class RibbonStreak*> _streakTwins;  // more streaks from the same tick, following with _streak
    class RibbonStreak* _streak = nullptr;  // the current bomb's streak (a child of _trackLayer)
    std::unordered_map<uint64_t, ax::Vec2> _bombPrev;  // each bomb's map position at the end of the last frame

    float _time = 0.0f;
    std::vector<hom::EntityView> _views;  // this tick's snapshot (positions, running actions)
    std::unordered_map<uint64_t, size_t> _viewIndex;  // view id -> index in _views
    const std::vector<hom::ActiveAction>& animsOf(uint64_t viewId) const;
};
