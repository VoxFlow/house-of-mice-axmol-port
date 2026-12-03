#include "hom/game.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include <Box2D/Box2D.h>

#include "hom/hom_math.h"
#include "world_image.h"
#include "hom/sprite_sizes.h"

namespace hom {

namespace {

// Float literals, written as the bit patterns read from the ARM (V1: never typed as decimals).
float lit(uint32_t bits) { return bits_to_float(bits); }
double litd(uint64_t bits) {
    double d;
    std::memcpy(&d, &bits, sizeof d);
    return d;
}
const uint32_t kStep = 0x3CF5C28Fu;          // 0.03f, -[Layer_Game update:] 0x11170 (C001)
const uint32_t kToMeters = 0x3D000000u;      // 0.03125f, Helper toMeters: / BoundaryObj 0x21e72
const uint32_t kDegToRad = 0xBC8EFA35u;      // -0.017453f, -[Entity SetRotation:applyToBody:] 0x159fa
const uint32_t kRollForce = 0x44020000u;     // 520.0f, -[Bomb getRollingForce:endPos:] 0x1712c
const uint32_t kMinRoll = 0x3F200000u;       // 0.625f, -[Bomb ccTouchEnded:withEvent:] 0x1702c
const uint64_t kTapLen = 0x3FBAAAAAAAAAAAABull;  // 0.1041666 (double), -[Bomb callback_SwipeTimeout] 0x17960
const uint32_t kHalf = 0x3F000000u;          // Entity setDampingConstant: / setFixtureConstant:
const uint32_t kBombLinDamp = 0x3DCCCCCDu;   // 0.1f, -[Bomb setDampingConstant:] (C017)
const uint32_t kBombRestitution = 0x3F666666u;  // -[Bomb setFixtureConstant:] 0x16240
const uint32_t kOne = 0x3F800000u;           // -[Cat setFixtureConstant:] 0x18918 friction
const uint32_t kCheeseDelay = 0x3D23D70Au;   // 0.04f, aniCheeseEffect delay, -[Item initWithWorld:...]
const int32_t kCheeseFrames = 10;            //       frameCount 10, same call
const uint32_t kLevelFade = 0x3DAAAAABu;     // 0.0833f, CCFadeIn/Out in -[Layer_Game refreshCurLevel:] 0xfc7e
const uint32_t kScrollDelay = 0x3F4CCCCDu;   // 0.8f, CCDelayTime + CCMoveTo, scrollToBombGenPos 0x10d00
const uint32_t kBombGenDelay = 0x3D4CCCCDu;  // 0.05f, effect_bomb_gen delay, -[Bomb showBomb:] 0x1803c
const int32_t kBombGenFrames = 18;           //       frameCount 0x12, 0x18048
const uint32_t kSwipeTimeout = 0x3F333333u;  // 0.7f, CCDelayTime in -[Bomb ccTouchBegan:withEvent:] 0x173d6
const uint32_t kBoomDuration = 0x3F2147AEu;  // 0.63f, aniDyingFX[1] CCAnimate, -[Layer_Game init] 0x11b1e
const uint32_t kIpadMapX = 0x42800000u;     // 64.0f, map x on iPad, scrollToBombGenPos 0x10cde / clippedCameraPos 0x10faa
const uint32_t kHeightFactorIpad = 0x40088889u;  // getHeightFactor() iPad table 0x1c488
const uint32_t kStartRows = 0x43F00000u;     // 480.0f, scrollToBombGenPos 0x10c92
const uint32_t kCameraLift = 0x44000000u;    // 512.0f, clippedCameraPos 0x10fa6
const int32_t kCameraTop = 0x400;            // 1024 - tileMapHeightInPixels, clippedCameraPos 0x10fdc
const uint32_t kEaseRate = 0x40400000u;      // 3.0f, CCEaseInOut rate 0x10d4a
const uint32_t kQuarterNeg = 0xBE800000u;    // -0.25f, ccTouchBegan touch rect 0x172da
const uint64_t kBoxToMeters = 0x3FA0000000000000ull;  // 0.03125 (double), createPhysicsObject literal 0x161c8
const uint64_t kBoxShrink = 0x3FEE666666666666ull;    // 0.95 (double), literal 0x161d0
const uint32_t kRespawnDelay = 0x3E800000u;  // 0.25f, CCDelayTime in the quick branch 0x10c86
const uint32_t kRespawnScroll = 0x3E800000u; // 0.25f, scrollDur from callback_BombExplosionCompleted 0xfbc8
const uint32_t kInv2Pow31 = 0x30000000u;    // 2^-31, generateFragments: 0xbfdc
const uint32_t kFragSpread = 0x42480000u;   // 50.0f, fragment position spread
const uint32_t kFragRange = 0x41200000u;    // 10.0f, impulse range (u = d / -10 + 1)
const uint32_t kFragHold = 0x3F000000u;     // 0.5f, CCDelayTime before the fade
const uint32_t kWallRestitution = 0x3F733333u;  // -[WallObj setFixtureConstant:] 0x1b3ae
const uint32_t kBrickSquash = 0x3F666666u;  // 0.9f, Brick idle ScaleTo (0x1bf24)
const uint32_t kBrickRelax = 0x3F333333u;   // 0.7f, Brick idle ScaleTo (0x1bf60)
const uint32_t kBrickHit = 0x3D4CCCCDu;     // 0.05f, Brick hit ScaleTo and aniFragged frame delay (0x1be30)
const uint32_t kRemainTime = 0x41200000u;   // 10.0f, Bomb.remainTime set in rollBomb: (MOVT #0x4120 at 0x16e66)
const uint32_t kFour = 0x40800000u;         // 4.0f, do_IdleTimeAnimation delay scale
const uint32_t kOneAndHalf = 0x3FC00000u;   // 1.5f, playWagging delay base (vmov.f32 #1.5 at 0x1967a)
const uint32_t kWagDuration = 0x3F0F5C29u;  // 0.56f, ani_Wagging CCAnimate duration (Cat init 0x19dd6)
const int32_t kBlinkFrames = 4;             // ani_Blinking 4 frames x 0.04f (0x3D23D70A)
const uint32_t kResultScale = 0x3E99999Au;  // 0.3f, UII_Result showResult: CCScaleTo (0x1339e)
const uint16_t kBulletFlag = 8, kAutoSleepFlag = 4;  // Bomb/Cat createPhysicsObject ORR #8, ORR #4

const char* class_name(EntityKind k) {
    switch (k) {
        case EntityKind::Boundary: return "BoundaryObj";
        case EntityKind::Cat: return "Cat";
        case EntityKind::Bomb: return "Bomb";
        case EntityKind::Item: return "Item";
        case EntityKind::Simple: return "SimpleObj";
        case EntityKind::Fragment: return "Fragment";
        case EntityKind::Wall: return "WallObj";
        case EntityKind::Brick: return "Brick";
        case EntityKind::Tesla: return "TeslaCoil";
        case EntityKind::Warp: return "WarpObj";
        case EntityKind::Cannon: return "Cannon";
        case EntityKind::Spike: return "SpikeObj";
        case EntityKind::Rail: return "RailObj";
        case EntityKind::Fan: return "Fan";
        case EntityKind::Magnet: return "Magnet";
    }
    return "-";
}


std::unique_ptr<Action> interval(float d, const char* what) { return std::make_unique<IntervalAction>(d, what); }
std::unique_ptr<Action> call(std::function<void()> fn) { return std::make_unique<CallAction>(std::move(fn)); }
template <class... A>
std::unique_ptr<Action> seq(A&&... a) {
    std::vector<std::unique_ptr<Action>> v;
    (v.push_back(std::forward<A>(a)), ...);
    return sequence(std::move(v));
}

}  // namespace

// Box2D 2.1.2 keeps m_flags private; the original sets the bits directly (STRH to body+4).
// SetBullet(true) and SetSleepingAllowed(true) are exactly `m_flags |= flag` in this revision.
static void or_body_flags(b2Body* b, uint16_t flags) {
    if (flags & kBulletFlag) b->SetBullet(true);
    if (flags & kAutoSleepFlag) b->SetSleepingAllowed(true);
}

class ContactForwarder : public b2ContactListener {
public:
    explicit ContactForwarder(Game* g) : g_(g) {}
    void BeginContact(b2Contact* c) override { g_->begin_contact(c); }
    // CollisionHandler::EndContact 0x1ae08: [A EndCollision:B]; [B EndCollision:A] (only Forcefield overrides it).
    // PreSolve forwards to an empty Entity method (0x14a0c).
    void EndContact(b2Contact* c) override { g_->end_contact(c); }
private:
    Game* g_;
};

Game::Game(LevelFile level, int32_t map_w_px, int32_t map_h_px)
    : level_(std::move(level)), map_w_px_(map_w_px), map_h_px_(map_h_px) {
    // -[Layer_Game init] 0x11a04 -> initBox2dWorld 0x11504: b2World(gravity (0,0), doSleep true),
    // then SetContactListener(c_handler) (C027).
    world_ = std::make_unique<b2World>(b2Vec2(0.0f, 0.0f), true);
    listener_ = std::make_unique<ContactForwarder>(this);
    world_->SetContactListener(listener_.get());
}

Game::~Game() {
    entities_.clear();
    world_.reset();
}

int32_t Game::draw_rand(uint32_t site) {
    const int32_t r = rand_.next();
    (void)site;
    return r;
}

void Game::mark(const char* what, const Entity* e) {
    if (!marks_on_) return;
    std::string inst = e ? e->inst.name : "-";
    if (inst.empty()) inst = e->kind == EntityKind::Boundary ? "OBJ_MAP_BOUNDARY" : "-";  // the boundary has no .lvl line
    marks_.push_back({log_tick_, what, e ? class_name(e->kind) : "-", inst});
}

void Game::refuse(const std::string& what) {
    if (fatal_.empty()) fatal_ = what;
}

// -[Layer_Game refreshCurLevel:] 0xfc68: the fade node runs
// CCSequence(CCFadeIn 0.0833, CCCallFuncND loadLevel:data:quick, CCFadeOut 0.0833).
void Game::refresh_cur_level(bool quick, bool paused) {
    actions_.run(&fade_node_,
                 seq(interval(lit(kLevelFade), "fade_in"), call([this, quick] { load_level(quick); }),
                     interval(lit(kLevelFade), "fade_out")),
                 paused);
}

// -[Layer_Game clearStage] 0x117f8 (first call of buildMap:, both modes): clear the removal set and the fragment
// queue, stop and hide the burst, removeChild:map cleanup:YES. Each map child is cleaned in children_ order (z
// ascending, stable): WarpObj z1; boundaries and the other z2 entities in creation order; Cat and Cannon z3; Item z4.
// Entity cleanup destroys the body (removeBody) and stops the node's actions.
void Game::clear_stage() {
    time_elapsed_ = 0.0f;  // 0x1181a
    to_remove_.clear();
    fragments_to_gen_.clear();
    actions_.stop_all(&burst_);
    burst_visible_ = false;
    actions_.stop_all(&tiled_map_);
    auto z = [](const Entity* e) {
        switch (e->kind) {
            case EntityKind::Warp: return 1;
            case EntityKind::Cat:
            case EntityKind::Cannon: return 3;
            case EntityKind::Item: return 4;
            default: return 2;
        }
    };
    std::vector<Entity*> live;
    for (const auto& e : entities_)
        if (!e->destroyed) live.push_back(e.get());
    std::stable_sort(live.begin(), live.end(), [&](const Entity* a, const Entity* b) {
        return z(a) != z(b) ? z(a) < z(b) : a->serial < b->serial;
    });
    for (Entity* e : live) {
        actions_.stop_all(&e->node_key);
        actions_.stop_all(&e->sprite_key);
        actions_.stop_all(&e->effect_key);
        // the map's removal with cleanup also stops the children's children (TeslaCoil tip sparks): a pending
        // charging callback dies with the level
        for (char& k : e->tip_key) actions_.stop_all(&k);
        if (e->body) world_->DestroyBody(e->body);
        e->body = nullptr;
        e->destroyed = true;
    }
}

// ---- Rebase (game.h) ----
struct Game::Rebase {
    WorldImage world;
    bool clean = false;
    uint32_t rand_state = 1;
    float tail_elapsed = 1.0f, ignition_elapsed = 1.0f;
    uint64_t next_serial = 0;
    bool layer_touch = false, link_camera = false, layer_paused = false, burst_visible = false;
    float layer_prev_x = 0.0f, layer_prev_y = 0.0f, last_bomb_x = 0.0f, last_bomb_y = 0.0f;
    float burst_screen_x = 0.0f, burst_screen_y = 0.0f, pos_bomb_x = 0.0f, pos_bomb_y = 0.0f, map_x = 0.0f, map_y = 0.0f;
    int burst_kind = 1;
    int32_t result_top3 = -1;
};

bool Game::rebase_clean(const Rebase& r) { return r.clean; }

// Called in load_level right after clear_stage. What is not recorded is the same in a fresh game at that point:
// destroyed entities are skipped wherever entities are walked (update order, touch delegates, timers, bomb()), a touch
// owner left from the old level is destroyed (the same as none), the removal set and fragment queue were just cleared,
// time_elapsed was reset, game_state is 2 in both; the app queues (sounds, events) do not feed back.
std::shared_ptr<const Game::Rebase> Game::take_rebase() {
    auto r = std::make_shared<Rebase>();
    r->world = take_world_image(*world_);
    bool owner_ok = !touch_owner_ || touch_owner_->destroyed;
    // only the level fade's sequence may still run (it is running this load): a fresh game has that one as well
    r->clean = r->world.empty && owner_ok && fragments_to_gen_.empty() && to_remove_.empty() &&
               actions_.target_count() == 1 && actions_.has_target(&fade_node_);
    r->rand_state = rand_.state();
    r->tail_elapsed = tail_elapsed_;
    r->ignition_elapsed = ignition_elapsed_;
    r->next_serial = next_serial_;
    r->layer_touch = layer_touch_;
    r->link_camera = link_camera_;
    r->layer_paused = layer_paused_;
    r->burst_visible = burst_visible_;
    r->layer_prev_x = layer_prev_x_;
    r->layer_prev_y = layer_prev_y_;
    r->last_bomb_x = last_bomb_x_;
    r->last_bomb_y = last_bomb_y_;
    r->burst_screen_x = burst_screen_x_;
    r->burst_screen_y = burst_screen_y_;
    r->pos_bomb_x = pos_bomb_x_;
    r->pos_bomb_y = pos_bomb_y_;
    r->map_x = map_x_;
    r->map_y = map_y_;
    r->burst_kind = burst_kind_;
    r->result_top3 = result_top3_;
    return r;
}

bool Game::apply_rebase(const Rebase& r) {
    if (!actions_.has_target(&fade_node_) || actions_.target_count() != 1) return false;
    if (!apply_world_image(*world_, r.world)) return false;
    rand_.seed(r.rand_state);
    tail_elapsed_ = r.tail_elapsed;
    ignition_elapsed_ = r.ignition_elapsed;
    next_serial_ = r.next_serial;
    layer_touch_ = r.layer_touch;
    link_camera_ = r.link_camera;
    layer_paused_ = r.layer_paused;
    burst_visible_ = r.burst_visible;
    layer_prev_x_ = r.layer_prev_x;
    layer_prev_y_ = r.layer_prev_y;
    last_bomb_x_ = r.last_bomb_x;
    last_bomb_y_ = r.last_bomb_y;
    burst_screen_x_ = r.burst_screen_x;
    burst_screen_y_ = r.burst_screen_y;
    pos_bomb_x_ = r.pos_bomb_x;
    pos_bomb_y_ = r.pos_bomb_y;
    map_x_ = r.map_x;
    map_y_ = r.map_y;
    burst_kind_ = r.burst_kind;
    result_top3_ = r.result_top3;
    return true;
}

void Game::create_ui_layers() {
    for (int tag = 0x64; tag < 0x6a; ++tag) draw_rand(0x138ce);
}

void Game::enter_scene() { actions_.resume(&fade_node_); }

// -[Layer_Game loadLevel:data:] 0xfd4c: gameState = 2; buildLevel:isQuickMode:(data != 0).
void Game::load_level(bool quick) {
    game_state_ = 2;
    clear_stage();
    // the aim-path hint's rebase (port addition, see game.h): nothing here changes the game
    if (rebase_capture_) {
        last_rebase_ = take_rebase();
        ++rebase_count_;
    }
    if (rebase_pending_) {
        const auto r = std::move(rebase_pending_);
        rebase_pending_.reset();
        if (!rebase_clean(*r) || !apply_rebase(*r)) refuse("aim-hint rebase: the record does not apply");
    }
    // buildLevel:isQuickMode: 0x120e4 InGameGuideManager loadGuideData(stage, level, quick) (tutorial_spec 7)
    event(quick ? "guide_load_quick" : "guide_load_full", nullptr);
    build_level();
    // -[Layer_Game buildLevel:isQuickMode:] 0x12080 tail: scrollToBombGenPos:quick scrollDur:0.
    scroll_to_bomb_gen_pos(quick, 0.0f);
}

// buildMap: + buildLevel: (C016, C020)
void Game::build_level() {
    map_present_ = true;
    // OBJ_MAP_BOUNDARY globals 0x151df8.. in this order; their int field +0xC is the edge code
    // (oracle WORDS dump: 12, 3, 6, 9). Their positions are ignored: BoundaryObj overrides
    // SetPosition/SetRotation with empty methods (0x21c6c, 0x21c68).
    for (int32_t code : {12, 3, 6, 9}) create_boundary(code);
    remain_count_ = level_.bombs;
    eaten_count_ = 0;  // buildLevel 0x12132
    for (const auto& inst : level_.entities) {
        if (inst.name == "OBJ_STARRING_BOMB") continue;  // spawned by callback_spawnBomb:data:
        if (!create_entity(inst)) return;
    }
}

// -[Layer_Game scrollToBombGenPos:scrollDur:] 0x10b68, normal (not quick) branch 0x10c90: the map
// is placed at the level start, then runs CCSequence(CCDelayTime 0.8,
// CCEaseInOut(CCMoveTo 0.8 to the clipped camera position, rate 3), CCCallFuncND callback_spawnBomb).
void Game::scroll_to_bomb_gen_pos(bool quick, float dur) {
    // Target: clippedCameraPos:(-bomb instance position) (0x10ba0..0x10bc2; iPad branch 0x10fa6): x = 64,
    // y = -by + 512, clamped to [1024 - tileMapHeightInPixels, 0].
    float by = 0.0f;
    for (const auto& inst : level_.entities)
        if (inst.name == "OBJ_STARRING_BOMB") by = inst.y * device_.size_factor;
    const float tx = lit(kIpadMapX);
    float ty = -by + lit(kCameraLift);
    if (ty > 0.0f) ty = 0.0f;
    else if (ty < static_cast<float>(kCameraTop - map_h_px_)) ty = static_cast<float>(kCameraTop - map_h_px_);
    if (quick && dur == 0.0f) {
        // quick branch, no duration (0x10c00): map setPosition: target, then CCSequence(CCDelayTime 0.25,
        // CCCallFuncND callback_spawnBomb).
        map_x_ = tx;
        map_y_ = ty;
        actions_.run(&tiled_map_, seq(interval(lit(kRespawnDelay), "delay"), call([this] { spawn_bomb(); })));
        return;
    }
    if (!quick) {
        // Start: map setPosition:(64, (float)(int)((float)-tileMapHeightInPixels + getHeightFactor() * 480)) (0x10c90).
        map_x_ = lit(kIpadMapX);
        map_y_ = static_cast<float>(static_cast<int32_t>(static_cast<float>(-map_h_px_) + lit(kHeightFactorIpad) * lit(kStartRows)));
    }
    struct Move { float sx, sy, dx, dy; };
    auto mv = std::make_shared<Move>();
    auto on_start = [this, mv, tx, ty] {  // CCMoveTo startWithTarget: start = position, delta = end - start
        mv->sx = map_x_;
        mv->sy = map_y_;
        mv->dx = tx - map_x_;
        mv->dy = ty - map_y_;
    };
    auto on_update = [this, mv](float t) {  // CCEaseInOut (rate 3, cocos2d 1.0.0) around CCMoveTo update:
        const float rate = lit(kEaseRate);
        const int r = static_cast<int>(rate);
        const int sign = (r % 2 == 0) ? -1 : 1;
        t *= 2;
        const float u = (t < 1) ? 0.5f * hom::powf(t, rate)
                                : static_cast<float>(sign) * 0.5f * (hom::powf(t - 2, rate) + static_cast<float>(sign * 2));
        // CCMoveTo(RoundedUpdate) update: 0x215e0 (a category override of every CCMoveTo): roundf on x and y
        map_x_ = std::round(mv->sx + mv->dx * u);
        map_y_ = std::round(mv->sy + mv->dy * u);
    };
    // normal: CCDelayTime 0.8, CCEaseInOut(CCMoveTo 0.8); quick with a duration (0x10c38):
    // CCEaseInOut(CCMoveTo dur) and CCDelayTime 0.25, sequenced as (delay, ease, callback) at 0x10d56.
    const float delay = quick ? lit(kRespawnDelay) : lit(kScrollDelay);
    const float move = quick ? dur : lit(kScrollDelay);
    actions_.run(&tiled_map_, seq(interval(delay, "delay"),
                                  std::make_unique<IntervalAction>(move, "ease_move_to_bomb", on_start, on_update),
                                  call([this] { spawn_bomb(); })));
}

// -[Layer_Game callback_spawnBomb:data:] 0xfd8c
void Game::spawn_bomb() {
    game_state_ = 0;
    // removeFragments (none in level 1); EntityFactory createObject:world:parent: with the level's
    // OBJ_STARRING_BOMB instance, then showBomb:NO.
    const EntityInstance* bi = nullptr;
    for (const auto& inst : level_.entities)
        if (inst.name == "OBJ_STARRING_BOMB") bi = &inst;
    if (!bi) {
        refuse("level has no OBJ_STARRING_BOMB");
        return;
    }
    remove_fragments();  // 0xfda2, before the factory creates the bomb
    Entity* b = create_entity(*bi);
    if (!b) return;
    show_bomb(b, 0);
    // posBomb = bomb pixel position; tiledMap stopAllActions (salvages the running sequence).
    pos_bomb_x_ = b->spr_x;
    pos_bomb_y_ = b->spr_y;
    actions_.stop_all(&tiled_map_);
}

// -[Bomb showBomb:] 0x17fe0 (param 0): curStatus = 0; the sprite runs
// CCSequence(CCAnimate effect_bomb_gen 18 x 0.05, CCCallFunc callback_ActivateBomb).
void Game::show_bomb(Entity* b, int32_t param) {
    sound((draw_rand(0x17ff2) & 1) ? "sfx_mouse_appear02" : "sfx_mouse_appear01");  // 0x17fee (r & 1)
    if (param != 0) {
        refuse("showBomb: with param != 0 not ported");
        return;
    }
    b->cur_status = 0;
    actions_.run(&b->sprite_key, seq(interval(static_cast<float>(kBombGenFrames) * lit(kBombGenDelay), "effect_bomb_gen"),
                                     call([this, b] { activate_bomb(b); })));
}

// -[Bomb callback_ActivateBomb] 0x183a8: [gameLayer onBombActivated] (timeElapsed = 0,
// activateEntity on the map's entities; no physics effect for level-1 classes), curStatus = 1.
void Game::activate_bomb(Entity* b) {
    // -[Layer_Game onBombActivated] 0x103c0: only while RemainCount == 3 (the first bomb; cmp #3 at 0x103d2):
    // timeElapsed = 0 and activateEntity on every Entity child of the tiled map.
    event("guide_bomb_created", b);  // InGameGuideManager onBombCreated 0x183b6, before onBombActivated (tutorial_spec 7)
    if (remain_count_ == 3) time_elapsed_ = 0.0f;  // 0x103e2
    if (remain_count_ == 3)
        for (const auto& e : entities_) {
            if (e->destroyed) continue;
            event("guide_entity_activated", e.get());  // activateEntity -> onSimpleObj/Warp/SlideObj/CannonCreated (app filters)
            if (e->kind == EntityKind::Tesla) tesla_activate(e.get());
            // -[RailObj activateEntity] 0x1eea4: DESTRUCT runs Seq(CCMoveToHoM(durTrig, range[1]), reciprocate)
            if (e->kind == EntityKind::Rail && e->rail_destruct) {
                Entity* r = e.get();
                actions_.run(&r->node_key, seq(move_to_hom(r, r->rail_dur, r->rail_r1x, r->rail_r1y),
                                               call([this, r] { rail_start_reciprocating(r); })));
            }
        }
    b->cur_status = 1;
    mark("bomb_ready", b);
    do_idle_time_animation(b);  // 0x18404
}

// -[Bomb do_IdleTimeAnimation] 0x18138: d = (float)r * 4.0f * 2^-31 + 1.0f; the sprite runs
// CCSequence(ani_Blinking (4 x 0.04f), CCDelayTime d, CCCallFunc do_IdleTimeAnimation): it re-arms
// until the sprite's actions are stopped (rollBomb:, removal).
void Game::do_idle_time_animation(Entity* b) {
    const int32_t r = draw_rand(0x18184);
    const float d = static_cast<float>(r) * lit(kFour) * lit(kInv2Pow31) + lit(kOne);
    actions_.run(&b->sprite_key, seq(interval(static_cast<float>(kBlinkFrames) * lit(kCheeseDelay), "ani_blinking"),
                                     interval(d, "delay"), call([this, b] { do_idle_time_animation(b); })));
}

// -[Cat playWagging] 0x19648: k = r1 % 5, d = (float)r2 * 2^-31 + 1.5f; spr_Tail runs
// CCSequence(CCDelayTime d, ani_Wagging (0.56 s) x n, CCCallFunc playWagging), n = 1 (k <= 1),
// 2 (k == 3), else 3. Re-arms until the game layer is paused (result screen) or the cat is removed.
void Game::play_wagging(Entity* cat) {
    const int32_t k = draw_rand(0x19658) % 5;
    const int32_t r2 = draw_rand(0x19662);
    const float d = static_cast<float>(r2) * lit(kInv2Pow31) + lit(kOneAndHalf);
    std::vector<std::unique_ptr<Action>> v;
    v.push_back(interval(d, "delay"));
    const int n = k <= 1 ? 1 : (k == 3 ? 2 : 3);
    for (int i = 0; i < n; ++i) v.push_back(interval(lit(kWagDuration), "ani_wagging"));
    v.push_back(call([this, cat] { play_wagging(cat); }));
    actions_.run(&cat->effect_key, sequence(std::move(v)));
}

// -[Brick doIdleAnimation] 0x1becc: d = (float)r * 2^-31 + 0.5f; the sprite runs CCSequence(CCDelayTime d,
// CCEaseElasticIn(CCScaleTo 0.9), CCEaseElasticOut(CCScaleTo 0.7), CCCallFunc doIdleAnimation).
void Game::brick_idle(Entity* brick) {
    const int32_t r = draw_rand(0x1bedc);
    const float d = static_cast<float>(r) * lit(kInv2Pow31) + lit(kHalf);
    actions_.run(&brick->sprite_key, seq(interval(d, "delay"), interval(lit(kBrickSquash), "elastic_in_scale"),
                                         interval(lit(kBrickRelax), "elastic_out_scale"),
                                         call([this, brick] { brick_idle(brick); })));
}

// TeslaCoil init 0x1e6e8..0x1e8a2: two solid boxes on the coil body, i = 0, 1 (sign -0.5, +0.5). s = (scale * 100f)
// * sf; coil rect = obj_teslacoil.png textureRect (listed rect); hx = (float)((double)(w / sf) * 0.5 * 0.03125),
// hy likewise with h; centre toMeters(0, (float)((double)(s / sf) * sign + (double)(h / sf) * sign)), angle 0.
// Fixture friction 0.5, restitution 1.0 (setFixtureConstant:), density 1.0, solid.
void Game::add_tesla_coils(Entity* t) {
    float cw = 0.0f, ch = 0.0f;
    bool rotated = false;
    if (!find_sprite_rect("obj_teslacoil.png", &cw, &ch, &rotated)) {
        refuse("no sprite frame for obj_teslacoil.png");
        return;
    }
    const float sf = device_.size_factor;
    const float s = (t->inst.scale * lit(0x42C80000u)) * sf;
    const double k1 = litd(0x3FA0000000000000ull);  // 0x1e92c
    for (int i = 0; i < 2; ++i) {
        const double sign = i == 0 ? -0.5 : 0.5;
        const float hx = static_cast<float>(static_cast<double>(cw / sf) * 0.5 * k1);
        const float hy = static_cast<float>(static_cast<double>(ch / sf) * 0.5 * k1);
        const float y = static_cast<float>(static_cast<double>(s / sf) * sign + static_cast<double>(ch / sf) * sign);
        b2PolygonShape poly;
        poly.SetAsBox(hx, hy, b2Vec2(0.0f * lit(kToMeters), y * lit(kToMeters)), 0.0f);
        b2FixtureDef fd;
        fd.shape = &poly;
        fd.friction = lit(kHalf);
        fd.restitution = lit(kOne);
        fd.density = lit(kOne);
        fd.isSensor = false;
        t->body->CreateFixture(&fd);
    }
}

// -[TeslaCoil activateEntity] 0x1d4fc (from onBombActivated, first bomb only): curChargePercent =
// (float)initialChargeRatio * 0.1f, isCharging = 1, chargeTesla (hides the tag-100 lightning), scheduleUpdate
// (a second scheduleUpdate is a no-op: cocos2d 1.0.0 release build returns when already scheduled).
void Game::tesla_activate(Entity* t) {
    t->tesla_charge = static_cast<float>(t->tesla_ratio) * lit(0x3DCCCCCDu);
    charge_tesla(t);
    if (!t->tesla_scheduled) {
        t->tesla_scheduled = true;
        update_order_.push_back(t);
    }
}

// -[TeslaCoil update:] 0x1dc90: rates from refData extra floats (0.3, 0.3). Charging: cur += rate0 * dt,
// >= 1 -> emitTesla (not charging, lightning visible). Discharging: cur -= rate1 * dt, !(cur > 0) -> chargeTesla.
void Game::tesla_update(Entity* t, float dt) {
    const float rate0 = lit(0x3E99999Au), rate1 = lit(0x3E99999Au);
    if (t->tesla_charging) {
        t->tesla_charge = t->tesla_charge + rate0 * dt;
        if (t->tesla_charge >= lit(kOne)) emit_tesla(t);
    } else {
        t->tesla_charge = t->tesla_charge - rate1 * dt;
        if (!(t->tesla_charge > 0.0f)) charge_tesla(t);
    }
}

// -[TeslaCoil chargeTesla] 0x1d634: stop snd_Emit (0.3 s, discard); isCharging = 1; lightning hidden; each of the two
// tip sparks: stopAllActions, Spawn(TintTo, FadeOut, ScaleTo 0.5) over 0.12 s, then (rate = refData+0xbc = 0.3, c =
// curChargePercent) c < 0.5: Seq(Delay (0.5/rate)*(1-c), Spawn(TintTo, Blink, FadeIn, ScaleTo 1.2) over
// 1/rate - delay*(1-c), CallFunc callback_playSoundCharging); else Seq(Spawn(...) over (1/rate)*(1-c), CallFunc).
void Game::charge_tesla(Entity* t) {
    if (t->snd_emit) {
        sound_stop("sfx_electric_start", 0x3E99999Au, true);  // 0x1d664
        t->snd_emit = false;
    }
    t->tesla_charging = true;
    t->tesla_visible = false;
    const float rate = lit(0x3E99999Au);
    const float c = t->tesla_charge;
    for (int i = 0; i < 2; ++i) {
        actions_.stop_all(&t->tip_key[i]);
        actions_.run(&t->tip_key[i], interval(lit(0x3DF5C28Fu), "tip_spawn_out"));  // 0.12 s
    }
    float delay = 0.0f, dur;
    if (c < lit(kHalf)) {
        delay = (lit(kHalf) / rate) * (lit(kOne) - c);                   // 0x1d7a2, 0x1d7b2
        dur = (lit(kOne) / rate) - delay * (lit(kOne) - c);              // 0x1d7b6, 0x1d7be
    } else {
        dur = (lit(kOne) / rate) * (lit(kOne) - c);                      // 0x1d8f0..0x1d8fc
    }
    // +[CCSequence actions:] order (0x1d8b8..0x1d8c6, 0x1d9dc..0x1d9e6): the CallFunc comes before the Spawn, so the
    // charging sound starts with the ramp: Seq(Delay, CallFunc, Spawn) / Seq(CallFunc, Spawn)
    for (int i = 0; i < 2; ++i) {
        std::vector<std::unique_ptr<Action>> v;
        if (c < lit(kHalf)) v.push_back(interval(delay, "delay"));
        v.push_back(call([this, t] {
            // -[TeslaCoil callback_playSoundCharging] 0x1d5f8
            if (!t->snd_charge) {
                sound_source("sfx_electric_ready", false, 0x3F800000u);
                t->snd_charge = true;
            }
        }));
        v.push_back(interval(dur, "tip_spawn_in"));
        actions_.run(&t->tip_key[i], sequence(std::move(v)));
    }
}

// -[TeslaCoil emitTesla] 0x1daf4: isCharging = 0, lightning shown, tips stopAllActions (a pending charge callback
// dies), stop snd_Charge (0.0 s, discard), then snd_Emit = playSound electric_start (no loop, 0.0) if nil.
void Game::emit_tesla(Entity* t) {
    t->tesla_charging = false;
    t->tesla_visible = true;
    for (int i = 0; i < 2; ++i) actions_.stop_all(&t->tip_key[i]);
    if (t->snd_charge) {
        sound_stop("sfx_electric_ready", 0x00000000u, true);  // 0x1dc0c
        t->snd_charge = false;
    }
    if (!t->snd_emit) {
        sound_source("sfx_electric_start", false, 0x00000000u);  // 0x1dc32
        t->snd_emit = true;
    }
}

void Game::render() {
    // -[Tesla draw] 0x1d170: one rand() per draw (the lightning seed), while the tag-100 node is visible.
    for (const auto& e : entities_)
        if (e->kind == EntityKind::Tesla && !e->destroyed && e->tesla_visible)
            e->lightning_seed = static_cast<uint32_t>(draw_rand(0x1d1fa));
}

// -[Entity SetPosition:applyToBody:YES] 0x158d4: SetTransform(toMeters(pos / sf), current angle).
void Game::set_position_px(Entity* e, float x, float y) {
    e->spr_x = x;
    e->spr_y = y;
    const float sf = device_.size_factor;
    e->body->SetTransform(b2Vec2((x / sf) * lit(kToMeters), (y / sf) * lit(kToMeters)), e->body->GetAngle());
}

static float warp_sprite_height(const Entity* w) {
    float rw = 0.0f, rh = 0.0f;
    bool rotated = false;
    find_sprite_rect(entity_frame_name(w->ref->sprite, w->ref->frame_count), &rw, &rh, &rotated);
    return rh;  // textureRect height (listed rect)
}

// -[WarpObj callback_Entered] 0x1f760 (entry warp, end of its 0.7 s animation): [counterPart readyToOut:heldBomb],
// heldBomb = nil.
void Game::warp_entered(Entity* entry) {
    Entity* bomb = entry->held_bomb;
    Entity* exit = entry->pair;
    entry->held_bomb = nullptr;
    if (exit) warp_ready_to_out(exit, bomb);
}

// -[WarpObj readyToOut:] 0x1f648 and -[Bomb readyToWarpOut] 0x16a90: the bomb (still static) is parked at
// (exit.x + 1000, exit.y + dir.y * (h * 0.5f)) with the exit's rotation; the exit runs the reversed 0.7 s
// animation, then callback_LetsRock.
void Game::warp_ready_to_out(Entity* exit, Entity* bomb) {
    exit->held_bomb = bomb;
    sound("sfx_warp");
    if (bomb && !bomb->destroyed) {
        const float h = warp_sprite_height(exit);
        float t = h * lit(kHalf);
        t = exit->dir_y * t;
        set_position_px(bomb, exit->inst.x + lit(0x447A0000u), exit->inst.y + t);
        const int32_t rot = exit->inst.rotation;  // (int)sprite.rotation
        // SetRotation:applyToBody:YES 0x16b4a..0x16b5a: sprite rotation, body angle and direction (review 2026-11-30: the
        // body angle alone was set, so the drawn mouse kept its old heading through the warp)
        set_rotation(bomb, rot);
        event("sprite_rot", bomb);
        event("track_stop", bomb);  // readyToWarpOut 0x16b62: streak_Track = nil after the park (no point there)
    }
    actions_.run(&exit->effect_key, seq(interval(7.0f * lit(0x3DCCCCCDu), "ani_ReadyInOut reverse"),
                                        call([this, exit] { warp_lets_rock(exit); })));
}

// -[WarpObj callback_LetsRock] 0x1f56c and -[Bomb warpNow] 0x1694c: SetType(dynamic), position exit + dir * k with
// k = (float)((double)h * 0.55), curStatus 7 (Bomb update: applies the force).
void Game::warp_lets_rock(Entity* exit) {
    Entity* b = exit->held_bomb;
    if (!b) return;
    mark("warp_out", exit);
    if (!b->destroyed) {
        b->body->SetType(b2_dynamicBody);
        const float h = warp_sprite_height(exit);
        const float k = static_cast<float>(static_cast<double>(h) * litd(0x3FE199999999999Aull));
        const float ox = exit->dir_x * k;
        const float oy = exit->dir_y * k;
        set_position_px(b, exit->inst.x + ox, exit->inst.y + oy);
        b->cur_status = 7;
        // warpNow addNewTrack (visual_spec §4 Track) 0x16a3e, after SetPosition:applyToBody: 0x169cc set sprite.position:
        // the new streak starts at the exit (review 2026-11-30: it started at the parked point)
        event_at("new_track", b, b->spr_x, b->spr_y);
    }
    exit->held_bomb = nullptr;
}

// -[Bomb update:] 0x179c0 (scheduleUpdate in Bomb init, after Layer_Game's): status 7 with a warp target:
// stopMoving (v = 0), ApplyForce(dir * F) at the world centre, F = 520.0f (780.0f after a cannon launch, not
// ported), exit.heldBomb = nil, warpTarget = nil, curStatus 3 (4 after a cannon).
void Game::bomb_update(Entity* b, float dt) {
    if (b->warp_target) {
        if (b->cur_status == 7) {
            if (b->body->GetType() != b2_staticBody) b->body->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
            event("stop_moving", b);  // stopMoving's [ani_Rolling updateVelocity:(0,0)]: bomb_speed = 0 (0x178d8)
            const float f = b->cannon_launched ? lit(0x44430000u) : lit(0x44020000u);  // table 0x17c74
            const b2Vec2 force(b->warp_target->dir_x * f, b->warp_target->dir_y * f);
            b->body->ApplyForce(force, b->body->GetWorldCenter());
            b->warp_target->held_bomb = nullptr;  // resetBombPtr
            b->warp_target = nullptr;
            b->cur_status = b->cannon_launched ? 4 : 3;
        }
    } else if (b->cannon_to_load && b->cur_status != 6) {
        // 0x17b08..0x17b9c: stopMoving (body velocity untouched while static; the roll reset runs anyway), SetPosition at the
        // cannon sprite, sprite stopAllActions,
        // curStatus 6.
        if (b->body->GetType() != b2_staticBody) b->body->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
        event("stop_moving", b);  // as at the warp exit
        set_position_px(b, b->cannon_to_load->inst.x, b->cannon_to_load->inst.y);
        actions_.stop_all(&b->sprite_key);
        b->cur_status = 6;
    }
    if (b->cur_status == 4) {
        // -[Bomb generateFirework_BombTail:] 0x16384: static accumulator, at most one emission per update, 5 rand()
        // (visual only).
        tail_elapsed_ = tail_elapsed_ + dt;
        if (tail_elapsed_ > lit(0x3D75C28Fu)) {
            tail_elapsed_ = tail_elapsed_ + lit(0xBD75C28Fu);
            Firework f;
            f.x = b->spr_x;
            f.y = b->spr_y;
            const uint32_t sites[5] = {0x163e2, 0x16480, 0x164da, 0x16512, 0x16518};
            for (int i = 0; i < 5; ++i) f.r[i] = draw_rand(sites[i]);
            fireworks_.push_back(f);
        }
    }
}

// -[Entity SetRotation:applyToBody:YES] 0x1599c: sprite rotation, SetTransform(position, (float)deg * k), direction.
void Game::set_rotation(Entity* e, int32_t deg) {
    e->sprite_rot = static_cast<float>(deg);
    e->body->SetTransform(e->body->GetPosition(), static_cast<float>(deg) * lit(kDegToRad));
    const b2Mat22& R = e->body->GetTransform().R;
    e->dir_x = R.col1.x * 0.0f - R.col2.x;
    e->dir_y = R.col1.y * 0.0f - R.col2.y;
}

// CCRotateToHoM (0x344a8 startWithTarget:, 0x342c0 update:): start = fmodf(sprite.rotation, +-360), diff = dst -
// start wrapped to [-180, 180]; update: SetRotation:(int)(start + diff * t) applyToBody:YES. Duration 0 -> FLT_EPSILON.
std::unique_ptr<Action> Game::rotate_to_hom(Entity* c, float dur, float dst) {
    auto st = std::make_shared<std::pair<float, float>>(0.0f, 0.0f);
    const float d = dur == 0.0f ? FLT_EPSILON : dur;
    return std::make_unique<IntervalAction>(
        d, "rotate_to_hom",
        [c, st, dst] {
            float s = c->sprite_rot;
            s = std::fmod(s, s > 0.0f ? lit(0x43B40000u) : lit(0xC3B40000u));
            float diff = dst - s;
            if (diff > lit(0x43340000u)) diff = diff + lit(0xC3B40000u);
            if (diff < lit(0xC3340000u)) diff = diff + lit(0x43B40000u);
            st->first = s;
            st->second = diff;
        },
        [this, c, st](float t) { set_rotation(c, static_cast<int32_t>(st->first + st->second * t)); });
}

// -[Cannon callback_LoadBomb] 0x20928: sprBombLoading runs Seq(aniBombLoading 4 x 0.05f, callback_Loaded).
void Game::cannon_load_bomb(Entity* c) {
    c->cannon_state = 2;  // setDisplayFrame obj_cannon_empty.png (0x20968)
    actions_.run(&c->effect_key, seq(interval(4.0f * lit(0x3D4CCCCDu), "ani_bomb_loading"),
                                     call([this, c] { cannon_loaded(c); })));
}

// -[Cannon callback_Loaded] 0x205e0: first aim, 6 s timeout, ignition visible (all on the Cannon node).
void Game::cannon_loaded(Entity* c) {
    event("guide_cannon_loaded", c);  // onCannonLoaded 0x205f8, first statement
    c->cannon_state = 3;  // setDisplayFrame obj_cannon_loaded.png (0x20640)
    const float range = c->cannon_range;
    const float target = (static_cast<float>(c->cannon_init_dir) + range * lit(0xBF000000u)) + range;
    int32_t d = static_cast<int32_t>((target - c->sprite_rot) + lit(0x43B40000u));
    d = d % 360;
    const float dur = static_cast<float>(d) / range;
    actions_.run(&c->node_key, seq(rotate_to_hom(c, dur, target), interval(lit(0x3E99999Au), "delay"),
                                   call([this, c] { cannon_start_reciprocating(c); })));
    actions_.run(&c->node_key, seq(interval(lit(0x40C00000u), "delay"), call([this, c] { cannon_shot(c); })));
    c->ignition_visible = true;
    if (!c->snd_ignition) {
        sound_source("sfx_cannon_spark", true, 0x3F000000u);  // callback_Loaded 0x20662
        c->snd_ignition = true;
    }
}

// -[Cannon callback_StartConstantVelocityReciprocating] 0x20404: CCRepeatForever(Seq(sound, RotateToHoM 1.0
// ang1, delay 0.3, sound, RotateToHoM 1.0 ang2, delay 0.3)) on the Cannon node.
void Game::cannon_start_reciprocating(Entity* c) {
    const int32_t half = static_cast<int32_t>(c->cannon_range * lit(kHalf));
    const int32_t ang1 = (c->cannon_init_dir + (360 - half)) % 360;
    const int32_t ang2 = ((c->cannon_init_dir + half) + 360) % 360;
    std::vector<std::unique_ptr<Action>> v;
    v.push_back(call([this] { sound("sfx_cannon_rotate"); }));  // callback_PlayRotatingSound
    v.push_back(rotate_to_hom(c, lit(kOne), static_cast<float>(ang1)));
    v.push_back(interval(lit(0x3E99999Au), "delay"));
    v.push_back(call([this] { sound("sfx_cannon_rotate"); }));
    v.push_back(rotate_to_hom(c, lit(kOne), static_cast<float>(ang2)));
    v.push_back(interval(lit(0x3E99999Au), "delay"));
    actions_.run(&c->node_key, std::make_unique<RepeatForever>(sequence(std::move(v))));
}

// -[Cannon shotBomb] 0x20bc0 (timeout callback_AimTimeout 0x20bac, or a tap): stop the cannon's actions, launch,
// loadedBomb = nil, ignition hidden.
void Game::cannon_shot(Entity* c) {
    event("guide_cannon_launched", c);  // onCannonLaunched 0x20bdc, start of shotBomb
    sound("sfx_cannon_fire");  // 0x20d7a, before the spark stop (sound_diff v2 compares the order)
    if (c->snd_ignition) {
        sound_stop("sfx_cannon_spark", 0x3E99999Au, true);  // shotBomb 0x20d86
        c->snd_ignition = false;
    }
    actions_.stop_all(&c->node_key);
    actions_.stop_all(&c->sprite_key);
    actions_.stop_all(&c->effect_key);
    if (c->loaded_bomb && !c->loaded_bomb->destroyed) launch_cannon_bomb(c->loaded_bomb);
    c->loaded_bomb = nullptr;
    c->ignition_visible = false;
    c->cannon_state = 0;  // launch animation, then callback_Launched: obj_cannon_empty.png
}

// -[Bomb launchCannonBomb] 0x166cc: dynamic, SetPosition(cannon + dir * (h * 0.5f)) with h the "obj_cannon_loaded"
// textureRect height, ApplyForce(dir * 780.0f) at the world centre, cannonToLoad = nil, curStatus 4.
void Game::launch_cannon_bomb(Entity* b) {
    Entity* c = b->cannon_to_load;
    mark("cannon_shot", c);
    event("track_stop", b);  // launchCannonBomb 0x1689a: streak_Track = nil (no track until the next addNewTrack)
    if (!c) {
        refuse("launchCannonBomb without cannonToLoad");
        return;
    }
    b->body->SetType(b2_dynamicBody);
    const float rh = cannon_frame_height(c);  // textureRect height of the cannon sprite's current display frame
    const float h2 = rh * lit(kHalf);
    const float x = c->inst.x + c->dir_x * h2;
    const float y = c->inst.y + c->dir_y * h2;
    set_position_px(b, x, y);
    actions_.stop_all(&b->sprite_key);
    const float f = lit(0x44430000u);
    b->body->ApplyForce(b2Vec2(c->dir_x * f, c->dir_y * f), b->body->GetWorldCenter());
    b->cannon_to_load = nullptr;
    b->cur_status = 4;
    b->cannon_launched = true;
    b->launch_rot = c->sprite_rot;
}

// textureRect height of the cannon sprite's display frame: the loading CCAnimate (3 x 0.05f, restoreOriginalFrame) shows
// frame idx = (unsigned)(t * 3) clamped to 2 (cocos2d 1.0.0 CCAnimate update:); otherwise empty / loaded (both 192).
float Game::cannon_frame_height(Entity* c) const {
    std::string frame = c->cannon_state == 3 ? "obj_cannon_loaded.png" : "obj_cannon_empty.png";
    if (c->cannon_state == 1) {
        std::vector<ActiveAction> a;
        actions_.active(&c->sprite_key, &a);
        for (const auto& x : a)
            if (x.what == "obj_cannon_loading") {
                unsigned idx = static_cast<unsigned>(x.t * 3.0f);
                if (idx >= 3u) idx = 2u;
                frame = "obj_cannon_loading_000" + std::to_string(idx + 1) + ".png";
            }
    }
    float rw = 0.0f, rh = 0.0f;
    bool rotated = false;
    find_sprite_rect(frame, &rw, &rh, &rotated);
    return rh;
}

// -[Cannon ccTouchBegan:withEvent:] 0x20ea4: a touch inside the sprite's boundingBox (contentSize 200 x 200 for every
// cannon frame, rotated by the sprite rotation) is claimed (and swallowed) even when empty; loaded -> shotBomb.
bool Game::cannon_touch_began(Entity* c, float x, float y) {
    float w = 0.0f, h = 0.0f;
    if (!find_sprite_size("obj_cannon_empty.png", &w, &h)) return false;
    const float px = x - map_x_, py = (device_.win_height_points - y) - map_y_;
    const double a = -static_cast<double>(c->sprite_rot) * 3.14159265358979323846 / 180.0;
    const double co = std::cos(a), si = std::sin(a);
    double minx = 1e30, maxx = -1e30, miny = 1e30, maxy = -1e30;
    for (int i = 0; i < 4; ++i) {
        const double lx = (i & 1 ? 0.5 : -0.5) * w, ly = (i & 2 ? 0.5 : -0.5) * h;
        const double wx = c->inst.x + lx * co - ly * si, wy = c->inst.y + lx * si + ly * co;
        minx = std::min(minx, wx), maxx = std::max(maxx, wx), miny = std::min(miny, wy), maxy = std::max(maxy, wy);
    }
    if (!(px >= minx && px < maxx && py >= miny && py < maxy)) return false;
    if (c->loaded_bomb) cannon_shot(c);
    return true;
}

// -[Cannon update:] 0x2038c and generateFirework_Ignition: 0x1ffe0 (static accumulator, 7 rand(), visual only).
void Game::cannon_update(Entity* c, float dt) {
    if (!c->ignition_visible) return;
    ignition_elapsed_ = ignition_elapsed_ + dt;
    if (!(ignition_elapsed_ > lit(0x3D4CCCCDu))) return;
    ignition_elapsed_ = ignition_elapsed_ + lit(0xBD4CCCCDu);
    Firework f;
    f.ignition = true;
    f.x = c->inst.x;
    f.y = c->inst.y;
    f.dir_x = c->dir_x;
    f.dir_y = c->dir_y;
    const uint32_t sites[7] = {0x20040, 0x2014a, 0x201a0, 0x201a8, 0x201c0, 0x201ce, 0x201e0};
    for (int i = 0; i < 7; ++i) f.r[i] = draw_rand(sites[i]);
    fireworks_.push_back(f);
}

void Game::node_actions(const std::string& node, std::vector<ActiveAction>* out) const {
    const void* key = node == "burst" ? static_cast<const void*>(&burst_)
                    : node == "result" ? static_cast<const void*>(&result_ui_)
                    : node == "fade" ? static_cast<const void*>(&fade_node_)
                                      : static_cast<const void*>(&tiled_map_);
    actions_.active(key, out);
}

void Game::entity_actions(const Entity& e, std::vector<ActiveAction>* out) const {
    actions_.active(&e.sprite_key, out);
    actions_.active(&e.effect_key, out);
    actions_.active(&e.node_key, out);
}

bool Game::bomb_gen_pos(float* x, float* y) const {
    // the stage record's bomb instance (+0x40, x +4, y +8), as scroll_to_bomb_gen_pos reads it
    for (const auto& inst : level_.entities)
        if (inst.name == "OBJ_STARRING_BOMB") {
            *x = inst.x * device_.size_factor;
            *y = inst.y * device_.size_factor;
            return true;
        }
    return false;
}

bool Game::body_motion(const Entity* e, float* mx, float* my, float* speed) const {
    if (!e || !e->body) return false;
    const b2Vec2& p = e->body->GetPosition();
    const b2Vec2& v = e->body->GetLinearVelocity();
    *mx = p.x;
    *my = p.y;
    *speed = std::sqrt(v.x * v.x + v.y * v.y);  // b2Vec2::Length (sqrtf)
    return true;
}

int32_t Game::cur_status_of_bomb() const {
    const Entity* b = bomb();
    return b ? b->cur_status : -1;
}

bool Game::body_pose(const Entity* e, float* x, float* y, float* angle) const {
    if (!e || !e->body) return false;
    const float to_px = device_.size_factor / lit(kToMeters);
    *x = e->body->GetPosition().x * to_px;
    *y = e->body->GetPosition().y * to_px;
    *angle = e->body->GetAngle() * -57.29578f;
    return true;
}

// App-layer drawing data. Visual only: reads state, changes nothing the simulation uses.
void Game::snapshot(std::vector<EntityView>* out) const {
    out->clear();
    const float sf = device_.size_factor;
    const float to_px = sf / lit(kToMeters);
    for (const auto& e : entities_) {
        if (e->destroyed || !e->body || e->kind == EntityKind::Boundary) continue;
        if (e->kind == EntityKind::Item && e->is_eaten) continue;
        if (e->kind == EntityKind::Bomb && (e->cur_status == 5 || e->cur_status == 6)) continue;  // warping / loaded
        EntityView v;
        v.id = e->serial * 4;
        v.kind = e->kind;
        v.frame = entity_frame_name(e->ref->sprite, e->ref->frame_count);
        const b2Vec2 p = e->body->GetPosition();
        v.x = p.x * to_px;
        v.y = p.y * to_px;
        v.rotation = e->body->GetAngle() * -57.29578f;
        v.z = e->kind == EntityKind::Bomb ? 4 : (e->kind == EntityKind::Fragment ? 3 : 2);
        if (e->kind == EntityKind::Bomb) {
            last_bomb_x_ = v.x;
            last_bomb_y_ = v.y;
        }
        if (e->kind == EntityKind::Tesla) {
            // coils: the solid fixtures' centres; the light (entity sprite) shows while the beam is on, scaled as
            // TeslaCoil init sets it (scaleX = scale * 2.3, scaleY = 2 * (100 / h) * scale * sf)
            int k = 1;
            for (const b2Fixture* f = e->body->GetFixtureList(); f; f = f->GetNext()) {
                if (f->IsSensor()) continue;
                const auto* poly = static_cast<const b2PolygonShape*>(f->GetShape());
                const b2Vec2 c = e->body->GetWorldPoint(poly->m_centroid);
                EntityView coil;
                coil.id = e->serial * 4 + k++;
                coil.kind = e->kind;
                coil.frame = "obj_teslacoil.png";
                // drawn at -[TeslaCoil GetCoilPosition:] 0x1d484 (L = scale * 100 * sf, p0/p1 = sprite.position -/+ dir * L / 2),
                // not at the solid fixture's centre, which sits a coil half-height further out (review 2026-12-01: coils and
                // tips 43 px outward); the side is the fixture's
                const float half = ((e->inst.scale * lit(0x42C80000u)) * device_.size_factor) * lit(kHalf);
                // Entity.direction as SetRotation:applyToBody: computes it (0x1599c): (col1 * 0 - col2) of the body rotation
                const b2Mat22& R = e->body->GetTransform().R;
                const float dx = R.col1.x * 0.0f - R.col2.x, dy = R.col1.y * 0.0f - R.col2.y;
                const float side = (c.x * to_px - e->spr_x) * dx + (c.y * to_px - e->spr_y) * dy;
                coil.x = side > 0.0f ? e->spr_x + dx * half : e->spr_x - dx * half;
                coil.y = side > 0.0f ? e->spr_y + dy * half : e->spr_y - dy * half;
                coil.rotation = v.rotation;
                coil.z = 2;
                // the coil's sprTipSparks (k 1 = coil 0, GetCoilPosition p0: Box2D lists fixtures newest first)
                actions_.active(&e->tip_key[k - 2], &coil.anims);
                out->push_back(coil);
            }
            if (!e->tesla_visible) continue;
            v.scale_x = e->inst.scale * 2.3f;
            v.scale_y = 2.0f * (100.0f / 50.0f) * e->inst.scale * sf;
            v.z = 3;
        }
        if (e->kind == EntityKind::Cannon) v.rotation = e->sprite_rot;
        actions_.active(&e->sprite_key, &v.anims);
        actions_.active(&e->effect_key, &v.anims);
        actions_.active(&e->node_key, &v.anims);
        out->push_back(v);
    }
    if (burst_visible_) {
        EntityView b;
        b.id = ~0ull;
        b.kind = EntityKind::Bomb;
        b.frame = "effect_bomb_boom0001.png";
        b.x = last_bomb_x_;
        b.y = last_bomb_y_;
        b.z = 5;
        out->push_back(b);
    }
}

// -[SpikeObj createPhysicsObject:refData:instanceData:] 0x2197c, after super: spike triangles on the same static
// body (shape-local, unscaled): 12 o'clock always; _1203 adds 03 (09 when flipped), _1206 adds 06. userData 1 marks a
// spike (isCollisionWithSpike: 0x21680); friction 0.2f, restitution 0, density 0, solid.
void Game::add_spike_fixtures(Entity* s) {
    static const uint32_t k12[6] = {0x3EC80000u, 0x3F640000u, 0x00000000u, 0x3FD80000u, 0xBEC80000u, 0x3F600000u};
    static const uint32_t k03[6] = {0x3F640000u, 0xBED00000u, 0x3FD80000u, 0xBC800000u, 0x3F600000u, 0x3EC00000u};
    static const uint32_t k09[6] = {0xBF61999Au, 0x3ECB3333u, 0xBFD80000u, 0xBBCCCCCDu, 0xBF640000u, 0xBEC33333u};
    static const uint32_t k06[6] = {0xBEC00000u, 0xBF640000u, 0x00000000u, 0xBFDA0000u, 0x3EC80000u, 0xBF600000u};
    s->flip = s->inst.extra_i0 != 0;
    const uint32_t* list[2] = {k12, nullptr};
    if (s->inst.name == "OBJ_SPECIAL_ROTATING_SPIKE_1203") list[1] = s->flip ? k09 : k03;
    else if (s->inst.name == "OBJ_SPECIAL_ROTATING_SPIKE_1206") list[1] = k06;
    for (const uint32_t* l : list) {
        if (!l) break;
        b2Vec2 v[3];
        for (int i = 0; i < 3; ++i) v[i].Set(lit(l[2 * i]), lit(l[2 * i + 1]));
        b2PolygonShape poly;
        poly.Set(v, 3);
        b2FixtureDef fd;
        fd.shape = &poly;
        fd.userData = reinterpret_cast<void*>(1);
        fd.friction = lit(0x3E4CCCCDu);
        fd.restitution = 0.0f;
        fd.density = 0.0f;
        fd.isSensor = false;
        s->body->CreateFixture(&fd);
    }
}

// CCEaseBackOut update: 0x4ad6c: u = t + -1; (u * u) * (u * 2.70158f + 1.70158f) + 1 (single precision, this order).
static float ease_back_out(float t) {
    const float u = t + lit(0xBF800000u);
    float a = u * lit(0x402CE6B0u);
    const float b = u * u;
    a = a + lit(0x3FD9CD60u);
    return b * a + lit(0x3F800000u);
}

// -[SpikeObj collisionDetectedWithSolidFixture:] bounce branch 0x2180a..0x218f2: the node runs
// Seq(EaseBackOut(CCScaleToHoM 0.2f, visual), CallFunc playRotateSound, EaseBackOut(CCRotateByHoM 0.3f, +-90)).
// CCRotateByHoM: start = sprite rotation (no fmod), update: SetRotation((int)(start + ang * t), YES).
void Game::spike_turn(Entity* s) {
    const float ang = s->flip ? lit(0x42B40000u) : lit(0xC2B40000u);
    auto start = std::make_shared<float>(0.0f);
    actions_.run(&s->node_key,
                 seq(interval(lit(0x3E4CCCCDu), "spike_scale"), call([this] { sound("sfx_rotate_spike"); }),
                     std::make_unique<IntervalAction>(
                         lit(0x3E99999Au), "spike_turn", [s, start] { *start = s->sprite_rot; },
                         [this, s, start, ang](float t) {
                             set_rotation(s, static_cast<int32_t>(*start + ang * ease_back_out(t)));
                         })));
}

// -[RailObj initWithWorld:...] 0x1efb4 after Entity init (exact operation order, single precision): rail length =
// scale * 200 (obj_rail_100 textureRect h), thumb range along `direction`, start at tenth i0 of the travel.
void Game::rail_init(Entity* r) {
    r->rail_destruct = r->inst.name == "OBJ_SPECIAL_RAIL_DESTRUCT";
    const b2Mat22& R = r->body->GetTransform().R;
    r->dir_x = R.col1.x * 0.0f - R.col2.x;
    r->dir_y = R.col1.y * 0.0f - R.col2.y;
    float rw = 0.0f, railH = 0.0f, tw = 0.0f, thumbH = 0.0f;
    bool rot = false;
    if (!find_sprite_rect("obj_rail_100.png", &rw, &railH, &rot) ||
        !find_sprite_rect(entity_frame_name(r->ref->sprite, r->ref->frame_count), &tw, &thumbH, &rot)) {
        refuse("rail sprite frames missing");
        return;
    }
    const float scale = r->inst.scale;
    const float railLen = scale * railH;
    const float th2 = thumbH * lit(kHalf);
    const float half = railLen * lit(kHalf);
    const float travelH = half - th2;
    const float step = (railLen + th2 * lit(0xC0000000u)) / lit(0x41200000u);
    const float off = step * static_cast<float>(r->inst.extra_i0);
    const float px = r->inst.x, py = r->inst.y, dx = r->dir_x, dy = r->dir_y;
    r->rail_r0x = px + dx * travelH;
    r->rail_r0y = py + dy * travelH;
    r->rail_r1x = px - dx * travelH;
    r->rail_r1y = py - dy * travelH;
    set_position_px(r, r->rail_r0x - dx * off, r->rail_r0y - dy * off);
    r->rail_dur = 0.0f;
    if (r->rail_destruct) r->rail_dur = scale * ((railLen - off) / railLen);
}

// CCMoveToHoM (0x343e4 / 0x33fac): start = sprite position, update: SetPosition(start + delta * t) applyToBody:YES.
std::unique_ptr<Action> Game::move_to_hom(Entity* e, float dur, float x, float y) {
    auto st = std::make_shared<std::array<float, 4>>();
    const float d = dur == 0.0f ? FLT_EPSILON : dur;
    return std::make_unique<IntervalAction>(
        d, "move_to_hom",
        [e, st, x, y] {
            (*st)[0] = e->spr_x;
            (*st)[1] = e->spr_y;
            (*st)[2] = x - e->spr_x;
            (*st)[3] = y - e->spr_y;
        },
        [this, e, st](float t) { set_position_px(e, (*st)[0] + (*st)[2] * t, (*st)[1] + (*st)[3] * t); });
}

// -[RailObj callback_StartConstantVelocityReciprocating] 0x1edd0: RepeatForever(Seq(MoveToHoM(scale, range[0]),
// MoveToHoM(scale, range[1]))) on the node (scale = sprite_Rail.scaleY = inst.scale).
void Game::rail_start_reciprocating(Entity* r) {
    const float d = r->inst.scale;
    actions_.run(&r->node_key, std::make_unique<RepeatForever>(seq(move_to_hom(r, d, r->rail_r0x, r->rail_r0y),
                                                                   move_to_hom(r, d, r->rail_r1x, r->rail_r1y))));
}

// -[RailObj ccTouchBegan:withEvent:] 0x1ecac (BOUNCE): the touch, in the RailObj node's space (map space), inside the
// thumb sprite's boundingBox (contentSize = source size, rotated by the sprite rotation) starts a drag.
bool Game::rail_touch_began(Entity* r, float x, float y) {
    float w = 0.0f, h = 0.0f;
    if (!find_sprite_size(entity_frame_name(r->ref->sprite, r->ref->frame_count), &w, &h)) return false;
    const float px = x - map_x_, py = (device_.win_height_points - y) - map_y_;
    const double a = -static_cast<double>(r->sprite_rot) * 3.14159265358979323846 / 180.0;
    const double c = std::cos(a), s = std::sin(a);
    double minx = 1e30, maxx = -1e30, miny = 1e30, maxy = -1e30;
    for (int i = 0; i < 4; ++i) {
        const double lx = (i & 1 ? 0.5 : -0.5) * w, ly = (i & 2 ? 0.5 : -0.5) * h;
        const double wx = r->spr_x + lx * c - ly * s, wy = r->spr_y + lx * s + ly * c;
        minx = std::min(minx, wx), maxx = std::max(maxx, wx), miny = std::min(miny, wy), maxy = std::max(maxy, wy);
    }
    if (!(px >= minx && px < maxx && py >= miny && py < maxy)) return false;
    r->rail_drag = true;
    mark("rail_drag", r);
    r->drag_prev_x = x;
    r->drag_prev_y = y;
    return true;
}

// -[RailObj ccTouchMoved:withEvent:] 0x1ea20: project the touch delta on the rail axis, clamp around the centre.
void Game::rail_touch_moved(Entity* r, float x, float y) {
    if (!r->rail_drag) return;
    event("guide_sliding", r);  // onSliding 0x1ec4e (every move while dragging)
    const float H = device_.win_height_points;
    const float cx = x - map_x_, cy = (H - y) - map_y_;
    const float qx = r->drag_prev_x - map_x_, qy = (H - r->drag_prev_y) - map_y_;
    r->drag_prev_x = x;
    r->drag_prev_y = y;
    float rw = 0.0f, railH = 0.0f, tw = 0.0f, thumbH = 0.0f;
    bool rot = false;
    find_sprite_rect("obj_rail_100.png", &rw, &railH, &rot);
    find_sprite_rect(entity_frame_name(r->ref->sprite, r->ref->frame_count), &tw, &thumbH, &rot);
    const float dxa = r->dir_x, dya = r->dir_y;
    const float ddy = cy - qy, ddx = cx - qx;
    const float len = std::sqrt(ddx * ddx + ddy * ddy);
    const float dot = dxa * (ddx / len) + dya * (ddy / len);
    float nx = r->spr_x + (dxa * len) * dot;
    float ny = r->spr_y + (dya * len) * dot;
    const float ex = nx - r->inst.x, ey = ny - r->inst.y;
    const float dist = std::sqrt(ex * ex + ey * ey);
    const float maxD = (railH * r->inst.scale) * lit(kHalf) - thumbH * lit(kHalf);
    if (dist > maxD) {
        if (dot > 0.0f) {
            nx = r->inst.x + dxa * maxD;
            ny = r->inst.y + dya * maxD;
        } else {
            nx = r->inst.x - dxa * maxD;
            ny = r->inst.y - dya * maxD;
        }
    }
    set_position_px(r, nx, ny);
}

// -[Layer_Game update:] after Step (0x11182..0x112d8): every movable body's sprite follows its body (toPixels then
// convertPoint2x: p * 32 doubled on iPad); the bomb's becomes posBomb. Then, while the map runs no action and a bomb was
// seen and linkCameraWithBomb is set: camera_lookat(-posBomb, dt).
void Game::sync_after_step(float dt) {
    bool bomb_seen = false;
    float bx = 0.0f, by = 0.0f;
    for (b2Body* b = world_->GetBodyList(); b; b = b->GetNext()) {
        auto* e = static_cast<Entity*>(b->GetUserData());
        if (!e || !e->ref || !(e->ref->weight > 0.0f)) continue;  // isMovableEntity
        const b2Vec2& p = b->GetTransform().position;
        float px = p.x * lit(0x42000000u), py = p.y * lit(0x42000000u);
        px = px + px;
        py = py + py;
        e->spr_x = px;
        e->spr_y = py;
        if (e->kind == EntityKind::Bomb) {
            bomb_seen = true;
            bx = px;
            by = py;
            pos_bomb_x_ = px;  // posBomb = p (0x11230)
            pos_bomb_y_ = py;
        }
    }
    if (actions_.running(&tiled_map_) == 0 && bomb_seen && link_camera_) camera_lookat(-bx, -by, dt);
}

// -[Layer_Game camera_lookat:dt:] 0x10e68 with clippedCameraPos: 0x10f88 (iPad): x = 64; y = target.y + 512 clamped
// to [1024 - mapHeight, 0]; then at most dt * 400 * sf per call toward it, with the original's length
// sqrtf(dx * dy + dy * dy) (0x10ed8: lane 0 of vmul d12, d11 is dx * dy), and the result truncated to integers.
void Game::camera_lookat(float tx, float ty, float dt) {
    float cx = tx + 0.0f;
    cx = lit(0x42800000u);
    float cy = ty + lit(0x44000000u);
    if (cy > 0.0f) {
        cy = 0.0f;
    } else {
        const float lo = static_cast<float>(1024 - map_h_px_);
        if (!(cy >= lo)) cy = lo;
    }
    (void)cx;
    float ox = lit(0x42800000u), oy = cy;
    if (dt > 0.0f) {
        const float px = map_x_, py = map_y_;
        const float dx = ox - px, dy = oy - py;
        const float len = std::sqrt(dx * dy + dy * dy);
        const float m = (dt * lit(0x43C80000u)) * device_.size_factor;
        if (len > m) {
            ox = px + (dx / len) * m;
            oy = py + (dy / len) * m;
        }
    }
    map_x_ = static_cast<float>(static_cast<int32_t>(ox));
    map_y_ = static_cast<float>(static_cast<int32_t>(oy));
}

// -[Layer_Game showResultScreen] 0x11378 -> -[UII_Result showResult:...] 0x1331c: child 0x7b runs
// CCSequence(CCScaleTo 0.3, CCCallFunc callback_ShowUI); callback_ShowUI 0x12fb0 sends
// [gameLayer pause] (0x13266) -> onExit: the game layer's scheduler and all its nodes' actions stop.
void Game::show_result_screen() {
    // -[Layer_Game showResultScreen] 0x11378: top3Idx = CDocument::LevelCleared(EatenCheeseCount, timeElapsed), then
    // [uiResult showResult:...]: the light scales in over 0.3 s, then callback_ShowUI.
    result_top3_ = level_cleared_ ? level_cleared_(eaten_count_, time_elapsed_) : -1;
    actions_.run(&result_ui_, seq(interval(lit(kResultScale), "result_scale"), call([this] {
                                      // -[UII_Result callback_ShowUI] 0x12fb0: the grade sound by cheese count (0x131ca /
                                      // 0x13244), [gameLayer pause] (0x13268), then showScoreEffect 0x12e78
                                      sound(eaten_count_ == 3 ? "sfx_stageclear_excellent"
                                                              : (eaten_count_ == 0 ? "sfx_stageclear_passable" : "sfx_stageclear_normal"));
                                      layer_paused_ = true;
                                      actions_.pause_all_except(&result_ui_);
                                      sound(result_top3_ != -1 ? "sfx_result_new_record" : "sfx_result_score");
                                  })));
}

void Game::pause_game() {
    // -[Layer_Game pause] 0xf9d4: onExit pauses the layer's scheduler and every child's actions
    if (layer_paused_) return;
    layer_paused_ = true;
    actions_.pause_all_except(&result_ui_);
}

void Game::resume_game() {
    // -[Layer_Game resume] 0xfa0c: onEnter resumes them
    if (!layer_paused_) return;
    layer_paused_ = false;
    actions_.resume_all();
}

void Game::retry() {
    // menuCallbackReset: 0xd00c / UII_Result Retry 0x12df0: [gameLayer resume] then refreshCurLevel:1
    resume_game();
    refresh_cur_level(true, /*paused=*/false);
}

void Game::next_level(LevelFile level, int32_t map_w_px, int32_t map_h_px, bool from_result) {
    if (from_result) resume_game();  // 0x129f6, before CanPlayNextLevel
    level_ = std::move(level);       // CDocument::LoadLevel 0x39ee4 (SetActive + LoadActiveLevel)
    map_w_px_ = map_w_px;
    map_h_px_ = map_h_px;
    refresh_cur_level(false, /*paused=*/false);  // refreshGame:0 0x12d86 / refreshCurLevel:0 0x147ce
    if (!from_result) resume_game();             // SkipLevel 0x14872, after the reload is queued
}

// -[Bomb callback_SwipeTimeout] 0x178f4: a touch held 0.7 s without moving more than 0.104 m
// counts as a tap and rolls the bomb straight up.
void Game::swipe_timeout(Entity* b) {
    if (b->cur_status != 2) return;
    const float dx = b->touch_cur_x - b->touch_begin_x, dy = b->touch_cur_y - b->touch_begin_y;
    const double len = static_cast<double>(std::sqrt(dx * dx + dy * dy));
    if (len < litd(kTapLen)) {
        roll_bomb(b, b2Vec2(0.0f, lit(kRollForce)));
        event("guide_bomb_held", b);  // onBombTouchAndHeld 0x1798a, after rollBomb:
    }
}

// -[Bomb rollBomb:] 0x16d20: SetType(dynamic), the inlined ApplyForce at the world centre,
// curStatus = 3 (remainTime/update_1Sec: not ported).
void Game::roll_bomb(Entity* b, const b2Vec2& force) {
    b->body->SetType(b2_dynamicBody);
    b->body->ApplyForce(force, b->body->GetWorldCenter());
    actions_.stop_all(&b->sprite_key);  // 0x16d50: sprite stopAllActions (ends the idle loop), rolling anim
    b->cur_status = 3;
    remain_count_ -= 1;  // [gameLayer bombLaunched] 0xf930 (also sets linkCameraWithBomb)
    link_camera_ = true;
    sound((draw_rand(0x16e34) & 1) ? "sfx_mouse_roll02" : "sfx_mouse_roll01");  // 0x16e30 (r & 1)
    event("roll", b);
    b->remain_time = lit(kRemainTime);  // 0x16e74
    b->sec_timer = true;                // schedule:update_1Sec: interval:1.0
    b->sec_elapsed = -1.0f;
}

Entity* Game::create_entity(const EntityInstance& file_inst, bool scaled) {
    auto e = std::make_unique<Entity>();
    e->born_in_action_pass = in_action_pass_;
    if (file_inst.name == "OBJ_STARRING_CAT") e->kind = EntityKind::Cat;
    else if (file_inst.name == "OBJ_STARRING_BOMB") e->kind = EntityKind::Bomb;
    else if (file_inst.name == "OBJ_STARRING_ITEM") e->kind = EntityKind::Item;
    // -[EntityFactory getObjTypeFromName:] 0x3cea0: WALL is checked first (type 6, WallObj), then any
    // name containing "OBSTACLE" is type 5, SimpleObj.
    else if (file_inst.name == "OBJ_OBSTACLE_WALL")  // type 6, +[WallObj wallObjWithWorld:...] (SimpleObj subclass)
        e->kind = EntityKind::Wall;
    else if (file_inst.name.find("OBSTACLE") != std::string::npos)
        e->kind = EntityKind::Simple;
    else if (file_inst.name == "OBJ_SPECIAL_WARP" || file_inst.name == "OBJ_SPECIAL_WARP_TYPE_B")  // WarpObj
        e->kind = EntityKind::Warp;
    else if (file_inst.name == "OBJ_SPECIAL_CANNON_90" || file_inst.name == "OBJ_SPECIAL_CANNON_120")  // Cannon
        e->kind = EntityKind::Cannon;
    else if (file_inst.name == "OBJ_SPECIAL_FAN")  // Fan : Forcefield
        e->kind = EntityKind::Fan;
    else if (file_inst.name == "OBJ_SPECIAL_MAGNET_U")  // Magnet : Forcefield
        e->kind = EntityKind::Magnet;
    else if (file_inst.name == "OBJ_SPECIAL_RAIL_BOUNCE" || file_inst.name == "OBJ_SPECIAL_RAIL_DESTRUCT")  // RailObj
        e->kind = EntityKind::Rail;
    else if (file_inst.name.rfind("OBJ_SPECIAL_ROTATING_SPIKE_", 0) == 0)  // SpikeObj (_12, _1203, _1206)
        e->kind = EntityKind::Spike;
    else if (file_inst.name == "OBJ_SPECIAL_TESLA")  // +[TeslaCoil teslaCoilWithWorld:refData:instanceData:]
        e->kind = EntityKind::Tesla;
    else if (file_inst.name.find("BRICK") != std::string::npos)  // type 15, Brick (checked after FRAGMENT 0x3cfba)
        e->kind = EntityKind::Brick;
    else if (file_inst.name.find("FRAGMENT") != std::string::npos)  // type 16, +[Fragment fragmentWithWorld:...]
        e->kind = EntityKind::Fragment;
    else {
        refuse("entity class not ported yet: " + file_inst.name);
        return nullptr;
    }
    e->ref = find_ref(file_inst.name);
    if (!e->ref) {
        refuse("no EntityRefData for " + file_inst.name);
        return nullptr;
    }
    e->inst = file_inst;
    // EntityInstanceData positions are scaled by getSizeFactor() when the level is read (C019);
    // instances built in code (fragments) are already in pixels.
    if (!scaled) {
        e->inst.x = file_inst.x * device_.size_factor;
        e->inst.y = file_inst.y * device_.size_factor;
    }
    e->hp = e->ref->hp;  // Entity init 0x15722: HP = refData +0x18
    {
        float w = 0.0f, h = 0.0f;  // Entity init 0x15740: areaSize = contentSize.w * contentSize.h
        if (find_sprite_size(entity_frame_name(e->ref->sprite, e->ref->frame_count), &w, &h)) e->area_size = w * h;
    }
    Entity* p = e.get();
    p->serial = next_serial_++;
    entities_.push_back(std::move(e));

    create_physics_object(p);
    // -[Entity SetPosition:applyToBody:YES] 0x158d4: SetTransform(toMeters(pos / sf), current angle).
    b2Vec2 pos((p->inst.x / device_.size_factor) * lit(kToMeters), (p->inst.y / device_.size_factor) * lit(kToMeters));
    p->body->SetTransform(pos, p->body->GetAngle());
    // Entity init 0x15710 then SetRotation:applyToBody:YES: angle = (float)rot * -0.017453f.
    // Cat init (0x197cc) calls [super init] and SetPosition only, so the cat keeps the def angle +0.
    if (p->kind != EntityKind::Cat)
        p->body->SetTransform(p->body->GetPosition(), static_cast<float>(p->inst.rotation) * lit(kDegToRad));
    p->sprite_rot = static_cast<float>(p->inst.rotation);  // Entity init SetRotation: sprite rotation = (float)rot
    p->spr_x = p->inst.x;
    p->spr_y = p->inst.y;
    if (p->kind == EntityKind::Rail) rail_init(p);
    if (p->kind == EntityKind::Fan || p->kind == EntityKind::Magnet) {
        // Fan init 0x1c0a8 / Magnet init 0x1af48 (after Forcefield init, which scheduleUpdates at 0x2214c)
        const b2Mat22& R = p->body->GetTransform().R;
        p->dir_x = R.col1.x * 0.0f - R.col2.x;
        p->dir_y = R.col1.y * 0.0f - R.col2.y;
        p->ff_dir = p->kind == EntityKind::Fan ? lit(0x3F800000u) : lit(0xBF800000u);
        p->ff_range = lit(0x42700000u);
        p->ff_power = p->kind == EntityKind::Fan ? lit(0x428C0000u) : lit(0x42700000u);
        update_order_.push_back(p);
    }
    if (p->kind == EntityKind::Cannon) {
        // -[Cannon initWithWorld:...] 0x21440: initialDirection = (int)sprite.rotation; aimAngleRange 90.0f for
        // "OBJ_SPECIAL_CANNON_90" else 120.0f (0x215c8 / 0x215c4); scheduleUpdate (0x21554).
        const b2Mat22& R = p->body->GetTransform().R;
        p->dir_x = R.col1.x * 0.0f - R.col2.x;
        p->dir_y = R.col1.y * 0.0f - R.col2.y;
        p->cannon_init_dir = static_cast<int32_t>(p->sprite_rot);
        p->cannon_range = p->inst.name == "OBJ_SPECIAL_CANNON_90" ? lit(0x42B40000u) : lit(0x42F00000u);
        update_order_.push_back(p);
    }
    if (p->kind == EntityKind::Bomb) update_order_.push_back(p);  // Bomb init scheduleUpdate 0x186c2
    // touch delegates: Bomb init, Cannon init 0x21574, BOUNCE RailObj init 0x1f37a (priority 0, append order)
    if (p->kind == EntityKind::Bomb || p->kind == EntityKind::Cannon ||
        (p->kind == EntityKind::Rail && !p->rail_destruct))
        touch_delegates_.push_back(p);
    if (p->kind == EntityKind::Warp) {
        // Entity SetRotation:applyToBody: 0x15a1a..0x15a3e: direction = R * (0, -1) with the 0 * x terms kept.
        const b2Mat22& R = p->body->GetTransform().R;
        p->dir_x = R.col1.x * 0.0f - R.col2.x;
        p->dir_y = R.col1.y * 0.0f - R.col2.y;
        // -[EntityPair initWithWorld:...] 0x15468: getEntityByName: returns the first map child with the same
        // refData key; a found partner pairs both ways (setPair:).
        for (const auto& o : entities_)
            if (o.get() != p && o->kind == EntityKind::Warp && !o->destroyed && o->ref == p->ref) {
                p->pair = o.get();
                o->pair = p;
                break;
            }
    }
    // rand() draws inside the class initializers (order: the level file's object order)
    if (p->kind == EntityKind::Cat) {
        sound("sfx_cat_mocking");  // -[Cat initWithWorld:...] 0x19c42 playMocking:NO -> 0x194fc
        play_wagging(p);           // end of -[Cat initWithWorld:...] (0x19e00)
    }
    if (p->kind == EntityKind::Item) p->item_start_rand = static_cast<uint32_t>(draw_rand(0x1aa9c));
    if (p->kind == EntityKind::Brick) brick_idle(p);
    if (p->kind == EntityKind::Tesla) {
        // TeslaCoil init after [super init...] (0x1e2dc): +[Tesla teslaWithTargetPos:] -> Lightning
        // initWithStrikePoint:strikePoint2: draws its seed (rand at 0x1cc70); then the coil fixtures;
        // initialChargeRatio = instance int 0 (+0x14).
        draw_rand(0x1cc74);
        add_tesla_coils(p);
        p->tesla_ratio = p->inst.extra_i0;
    }  // end of Brick init: doIdleAnimation  // Item init 0x1aa98: blink start delay 0.7 * r / 2^31
    if (p->kind == EntityKind::Bomb) {
        // -[Bomb initWithWorld:refData:instanceData:] 0x18624, after [super init...]: curStatus = 0,
        // touch delegate + scheduleUpdate, then SetType(b2_staticBody) at 0x186d2. The bomb stays
        // static (never integrated) until rollBomb: makes it dynamic.
        p->cur_status = 0;
        p->body->SetType(b2_staticBody);
    }
    return p;
}

// -[TeslaCoil createPhysicsObject:refData:instanceData:] 0x1dd58 (replaces Entity's): static body, damping
// 0.5/0.5 (setDampingConstant:), one sensor box: hx = (float)(((double)lightRect.w * 0.5) / sf * 0.03125 * 0.95),
// hy = (float)((double)(sprite.scaleY * 100.0f) * 0.5 * 0.03125 * 0.95); Entity createSprites sets no scale, so
// scaleY is 1. Fixture friction 0.5, restitution 1.0 (setFixtureConstant: 0x1d4d4), density 1.0, sensor;
// then body flags |= 4 (auto sleep). The two solid coil boxes are added by init (add_tesla_coils).
static void create_tesla_sensor(b2World* world, Entity* e, float size_factor, bool* ok) {
    b2BodyDef def;
    def.linearDamping = lit(0x3F000000u);
    def.angularDamping = lit(0x3F000000u);
    e->body = world->CreateBody(&def);
    e->body->SetUserData(e);
    float rw = 0.0f, rh = 0.0f;
    bool rotated = false;
    *ok = find_sprite_rect(entity_frame_name(e->ref->sprite, e->ref->frame_count), &rw, &rh, &rotated);
    const double k1 = litd(0x3FA0000000000000ull), k2 = litd(0x3FEE666666666666ull);  // 0x1e098, 0x1e0a0
    const float hx = static_cast<float>(static_cast<double>(rw) * 0.5 / static_cast<double>(size_factor) * k1 * k2);
    const float hy = static_cast<float>(static_cast<double>(1.0f * lit(0x42C80000u)) * 0.5 * k1 * k2);
    b2PolygonShape poly;
    poly.SetAsBox(hx, hy, b2Vec2(0.0f * lit(kToMeters), 0.0f * lit(kToMeters)), 0.0f);
    b2FixtureDef fd;
    fd.shape = &poly;
    fd.friction = lit(0x3F000000u);
    fd.restitution = lit(0x3F800000u);
    fd.density = lit(0x3F800000u);
    fd.isSensor = true;
    e->body->CreateFixture(&fd);
    e->body->SetSleepingAllowed(true);
}

// -[Entity createPhysicsObject:refData:instanceData:] 0x15d80 (C026) with the subclass hooks.
void Game::create_physics_object(Entity* e) {
    if (e->kind == EntityKind::Tesla) {
        bool ok = false;
        create_tesla_sensor(world_.get(), e, device_.size_factor, &ok);
        if (!ok) refuse("no sprite frame for " + e->ref->sprite);
        return;
    }
    const RefData& r = *e->ref;
    b2BodyDef def;
    if (e->kind == EntityKind::Bomb) {
        def.linearDamping = lit(kBombLinDamp);
        def.angularDamping = 0.0f;
    } else {
        def.linearDamping = lit(kHalf);
        def.angularDamping = lit(kHalf);
    }
    def.type = r.weight > 0.0f ? b2_dynamicBody : b2_staticBody;
    e->body = world_->CreateBody(&def);
    e->body->SetUserData(e);
    or_body_flags(e->body, kAutoSleepFlag);

    b2FixtureDef fd;
    b2CircleShape circle;
    b2PolygonShape poly;
    if (r.shape_type == 1) {
        circle.m_radius = r.radius;  // radius -1 (sprite-derived) is not used by level-1 classes
        fd.shape = &circle;
    } else if (r.shape_type == 2) {
        std::vector<b2Vec2> v;
        for (size_t i = 0; i + 1 < r.verts.size(); i += 2) v.emplace_back(r.verts[i], r.verts[i + 1]);
        poly.Set(v.data(), static_cast<int32>(v.size()));
        fd.shape = &poly;
    } else if (r.shape_type == 0) {
        // Box from the sprite textureRect (0x15ec4..0x15ffa): half extent =
        // (float)((double)(rect / getSizeFactor()) * 0.5 * 0.03125 * 0.95), centre toMeters(0,0), angle 0.
        float rw = 0.0f, rh = 0.0f;
        bool rotated = false;
        // textureRect is the plist frame rect as listed, rotated or not (cocos2d 1.0.0 CCSpriteFrame
        // initWithTexture:rectInPixels:rotated: stores rect unchanged; content scale factor 1).
        if (!find_sprite_rect(entity_frame_name(r.sprite, r.frame_count), &rw, &rh, &rotated)) {
            refuse("no sprite frame for " + r.sprite);
            rw = rh = 1.0f;
        }
        const double k0 = 0.5, k1 = litd(kBoxToMeters), k2 = litd(kBoxShrink);
        const float hx = static_cast<float>(static_cast<double>(rw / device_.size_factor) * k0 * k1 * k2);
        const float hy = static_cast<float>(static_cast<double>(rh / device_.size_factor) * k0 * k1 * k2);
        poly.SetAsBox(hx, hy, b2Vec2(0.0f * lit(kToMeters), 0.0f * lit(kToMeters)), 0.0f);
        fd.shape = &poly;
    } else {
        std::fprintf(stderr, "hom: shape type %d not ported\n", r.shape_type);
        std::abort();
    }
    fd.density = r.weight;
    fd.isSensor = r.is_sensor != 0;
    switch (e->kind) {  // setFixtureConstant: per class (-[Entity setFixtureConstant:] 0x149f8 half/half by default,
                        // -[Fragment setFixtureConstant:] 0x1b39c the same)
        case EntityKind::Bomb: fd.friction = 0.0f; fd.restitution = lit(kBombRestitution); break;
        case EntityKind::Cat: fd.friction = lit(kOne); fd.restitution = 0.0f; break;
        case EntityKind::Wall: fd.friction = 0.0f; fd.restitution = lit(kWallRestitution); break;  // 0x1b3a8
        case EntityKind::Brick: fd.friction = 0.0f; fd.restitution = lit(kWallRestitution); break;  // 0x1b3b8
        case EntityKind::Spike: fd.friction = 0.0f; fd.restitution = lit(0x3F666666u); break;  // 0x21670
        case EntityKind::Rail: fd.friction = 0.0f; fd.restitution = lit(0x3F666666u); break;   // 0x1e984
        case EntityKind::Fan: fd.friction = lit(kHalf); fd.restitution = 0.0f; break;          // 0x1c078
        default: fd.friction = lit(kHalf); fd.restitution = lit(kHalf); break;
    }
    e->body->CreateFixture(&fd);
    if (e->kind == EntityKind::Spike) add_spike_fixtures(e);
    if (e->kind == EntityKind::Fan || e->kind == EntityKind::Magnet) {
        // -[Forcefield createPhysicsObject:] 0x227b4, after super: sensor circle, radius rangeRadius = 6.0f (metres),
        // centre toMeters(direction * (texH * 0.5f)) with direction still (0, 0) at this point; friction 0.2f.
        b2CircleShape cs;
        cs.m_radius = lit(0x40C00000u);
        cs.m_p.Set((e->dir_x * 0.0f) * lit(kToMeters), (e->dir_y * 0.0f) * lit(kToMeters));
        b2FixtureDef sd;
        sd.shape = &cs;
        sd.friction = lit(0x3E4CCCCDu);
        sd.restitution = 0.0f;
        sd.density = 0.0f;
        sd.isSensor = true;
        e->body->CreateFixture(&sd);
    }
    if (e->kind == EntityKind::Warp) {
        // -[WarpObj createPhysicsObject:refData:instanceData:] 0x1f994, after super: a sensor quad in meters
        // (0x1f9cc..0x1fa2a), friction 0.2f, restitution 0, density 0, no setFixtureConstant:.
        const b2Vec2 v[4] = {{lit(0xBF2B3333u), lit(0xBF1A6666u)}, {lit(0x3E8B3333u), lit(0xBF173333u)},
                             {lit(0x3E666666u), lit(0xBE500000u)}, {lit(0xBF1CCCCDu), lit(0xBE733333u)}};
        b2PolygonShape quad;
        quad.Set(v, 4);
        b2FixtureDef sd;
        sd.shape = &quad;
        sd.friction = lit(0x3E4CCCCDu);
        sd.restitution = 0.0f;
        sd.density = 0.0f;
        sd.isSensor = true;
        e->body->CreateFixture(&sd);
    }
    if (e->kind == EntityKind::Bomb || e->kind == EntityKind::Cat)
        or_body_flags(e->body, kBulletFlag | kAutoSleepFlag);  // 0x162e0 / 0x18e20
}

// -[BoundaryObj createPhysicsObject:refData:instanceData:] 0x21d5c (C020).
void Game::create_boundary(int32_t edge_code) {
    auto e = std::make_unique<Entity>();
    e->kind = EntityKind::Boundary;
    e->ref = find_ref("OBJ_MAP_BOUNDARY");
    Entity* p = e.get();
    entities_.push_back(std::move(e));
    b2BodyDef def;  // memset + defaults, static, at the origin
    p->body = world_->CreateBody(&def);
    p->body->SetUserData(p);
    const float sf = device_.size_factor;
    const float w = (static_cast<float>(map_w_px_) / sf) * lit(kToMeters);
    const float h = (static_cast<float>(map_h_px_) / sf) * lit(kToMeters);
    const b2Vec2 bl(0.0f, 0.0f), tl(0.0f, h), br(w, 0.0f), tr(w, h);
    b2PolygonShape shape;
    switch (edge_code) {
        case 12: shape.SetAsEdge(tl, tr); break;  // top
        case 3: shape.SetAsEdge(tr, br); break;   // right
        case 6: shape.SetAsEdge(bl, br); break;   // bottom
        case 9: shape.SetAsEdge(tl, bl); break;   // left
        default: return;                          // other codes create no fixture
    }
    b2FixtureDef fd;
    fd.shape = &shape;
    fd.friction = 0.0f;
    fd.restitution = lit(kBombRestitution);  // MOVW/MOVT 0x3F666666 at 0x21eb2
    fd.density = 0.0f;
    p->body->CreateFixture(&fd);
}

Entity* Game::bomb() const {
    for (const auto& e : entities_)
        if (e->kind == EntityKind::Bomb && !e->destroyed) return e.get();
    return nullptr;
}

void Game::touch(char phase, float x, float y) {
    // CCTouchDispatcher, targeted and swallowing: Began goes to the delegates in registration order until one claims
    // it; Moved and Ended go to the claimer only.
    if (phase == 'D') {
        touch_owner_ = nullptr;
        // forceAddHandler:array: inserts a new handler before existing ones of equal priority: newest first
        for (auto it = touch_delegates_.rbegin(); it != touch_delegates_.rend(); ++it) {
            Entity* d = *it;
            if (d->destroyed) continue;
            bool claimed = false;
            if (d->kind == EntityKind::Bomb) claimed = bomb_touch(d, 'D', x, y);
            else if (d->kind == EntityKind::Cannon) claimed = cannon_touch_began(d, x, y);
            else if (d->kind == EntityKind::Rail) claimed = rail_touch_began(d, x, y);
            if (!fatal_.empty()) return;
            if (claimed) {
                touch_owner_ = d;
                break;
            }
        }
        // standard delegates (Layer_Game) get the touches the targeted ones did not swallow
        layer_touch_ = touch_owner_ == nullptr;
        layer_prev_x_ = x;
        layer_prev_y_ = y;
        return;
    }
    if (layer_touch_) {
        if (phase == 'M') {
            // -[Layer_Game ccTouchesMoved:] 0xffb8: linkCameraWithBomb = NO; target = map.position + (cur - prev) -
            // winSize * 0.5, camera_lookat:target dt:-1 (a snap to the clipped target). Points in the layer's space (GL).
            const float H = device_.win_height_points;
            const float cx = x, cy = H - y, qx = layer_prev_x_, qy = H - layer_prev_y_;
            link_camera_ = false;
            const float tx = (map_x_ + (cx - qx)) - lit(0x43C00000u);  // 384
            const float ty = (map_y_ + (cy - qy)) - lit(0x44000000u);  // 512
            camera_lookat(tx, ty, lit(0xBF800000u));
            layer_prev_x_ = x;
            layer_prev_y_ = y;
        }
        if (phase == 'U' || phase == 'C') layer_touch_ = false;
        return;
    }
    Entity* o = touch_owner_;
    // 'C' = ccTouchCancelled (system interruption): the dispatcher releases the touch like Ended. Only Bomb implements
    // the cancel (RailObj does not, so its drag flag stays set, as on iOS).
    if (phase == 'U' || phase == 'C') touch_owner_ = nullptr;
    if (!o || o->destroyed) return;
    if (o->kind == EntityKind::Bomb) bomb_touch(o, phase, x, y);
    else if (o->kind == EntityKind::Rail) {
        if (phase == 'M') rail_touch_moved(o, x, y);
        if (phase == 'U') o->rail_drag = false;  // ccTouchEnded 0x1e994
    }
}

// -[Bomb ccTouchBegan/Moved/Ended:withEvent:] (0x17290, 0x1714c, 0x16f6c); returns whether Began claims the touch.
bool Game::bomb_touch(Entity* b, char phase, float x, float y) {
    // convertToGL: (x, winHeight - y); the bomb works in GL points * 0.03125.
    const float gx = x * lit(kToMeters), gy = (device_.win_height_points - y) * lit(kToMeters);
    if (phase == 'D') {
        // -[Bomb ccTouchBegan:withEvent:] 0x17290: curStatus 1 and the touch, in the Bomb node's space,
        // inside the sprite boundingBox doubled around its centre (C033).
        if (b->cur_status != 1) return false;
        float w = 0.0f, h = 0.0f;
        if (!find_sprite_size(entity_frame_name(b->ref->sprite, b->ref->frame_count), &w, &h)) {
            refuse("no sprite size for " + b->ref->sprite);
            return false;
        }
        // convertTouchToNodeSpace: GL point minus the map position (Scene, Layer_Game and the Bomb node
        // sit at the origin unscaled). The sprite sits at the instance position (SetPosition), anchor 0.5.
        const float px = x - map_x_, py = (device_.win_height_points - y) - map_y_;
        const float bbx = b->inst.x - w * 0.5f, bby = b->inst.y - h * 0.5f;
        const float rw = w + w, rh = h + h;
        const float rx = bbx + rw * lit(kQuarterNeg), ry = bby + rh * lit(kQuarterNeg);
        // CGRectContainsPoint: min <= v < max
        if (!(px >= rx && px < rx + rw && py >= ry && py < ry + rh)) return false;
        b->touch_begin_x = b->touch_cur_x = gx;
        b->touch_begin_y = b->touch_cur_y = gy;
        b->cur_status = 2;
        actions_.run(&b->node_key, seq(interval(lit(kSwipeTimeout), "delay"), call([this, b] { swipe_timeout(b); })));
        // pathManager removeBombPath (visual)
        event("guide_bomb_touched", b);  // onBombTouched 0x17462
        return true;
    } else if (phase == 'M') {
        // -[Bomb ccTouchMoved:withEvent:] 0x1714c: m_touchCurPos; the aim path is visual.
        if (b->cur_status != 2) return false;
        b->touch_cur_x = gx;
        b->touch_cur_y = gy;
    } else if (phase == 'C') {
        // -[Bomb ccTouchCancelled:withEvent:] 0x16ef4: a held bomb returns to ready (status 1) and the aim path is
        // removed (visual); the pending callback_SwipeTimeout then finds status != 2 and does nothing.
        if (b->cur_status == 2) b->cur_status = 1;
    } else if (phase == 'U') {
        // -[Bomb ccTouchEnded:withEvent:] 0x16f6c
        if (b->cur_status != 2) return false;
        // getRollingForce:endPos: 0x170e4
        const float dx = gx - b->touch_begin_x, dy = gy - b->touch_begin_y;
        const float len = std::sqrt(dx * dx + dy * dy);
        b2Vec2 f(0.0f, 0.0f);
        if (len != 0.0f) f.Set((dx / len) * lit(kRollForce), (dy / len) * lit(kRollForce));
        if (std::sqrt(f.x * f.x + f.y * f.y) < lit(kMinRoll)) {
            b->cur_status = 1;
            return false;
        }
        roll_bomb(b, f);
    }
    return false;
}

void Game::begin_contact(b2Contact* c) {
    // CollisionHandler::BeginContact 0x1adbc: [A BeginCollision:B ci:c]; [B BeginCollision:A ci:c].
    auto* a = static_cast<Entity*>(c->GetFixtureA()->GetBody()->GetUserData());
    auto* b = static_cast<Entity*>(c->GetFixtureB()->GetBody()->GetUserData());
    if (!a || !b) return;
    if (a->kind == EntityKind::Bomb) bomb_begin_collision(a, b, c);  // Entity BeginCollision is empty
    if (a->kind == EntityKind::Fan || a->kind == EntityKind::Magnet) ff_begin_collision(a, b, c);
    if (b->kind == EntityKind::Bomb) bomb_begin_collision(b, a, c);
    if (b->kind == EntityKind::Fan || b->kind == EntityKind::Magnet) ff_begin_collision(b, a, c);
}

void Game::end_contact(b2Contact* c) {
    auto* a = static_cast<Entity*>(c->GetFixtureA()->GetBody()->GetUserData());
    auto* b = static_cast<Entity*>(c->GetFixtureB()->GetBody()->GetUserData());
    if (!a || !b) return;
    if (a->kind == EntityKind::Fan || a->kind == EntityKind::Magnet) ff_end_collision(a, b);
    if (b->kind == EntityKind::Fan || b->kind == EntityKind::Magnet) ff_end_collision(b, a);
}

// doWeHaveToApplyForceToThisObj: Forcefield/Fan 0x224bc (bomb not in status 4; isMovableEntity: weight > 0),
// Magnet 0x1b098 (bomb not in status 4; else the ref key contains "FRAGMENT_METAL").
bool Game::ff_applies_to(Entity* f, Entity* obj) const {
    if (obj->kind == EntityKind::Bomb && obj->cur_status == 4) return false;
    if (f->kind == EntityKind::Magnet) {
        if (obj->kind == EntityKind::Bomb) return true;
        return obj->ref && obj->ref->key.find("FRAGMENT_METAL") != std::string::npos;
    }
    return obj->ref && obj->ref->weight > 0.0f;
}

// -[Forcefield BeginCollision:ci:] 0x226c4: a dynamic body, either fixture a sensor -> newObjectEnteredIntoCircularRange.
void Game::ff_begin_collision(Entity* f, Entity* other, b2Contact* c) {
    if (!other->body || other->body->GetType() != b2_dynamicBody) return;
    if (!(c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor())) return;
    if (!ff_applies_to(f, other)) return;
    for (Entity* m : f->ff_members)
        if (m == other) return;
    f->ff_members.push_back(other);
}

// -[Forcefield newObjectEnteredIntoFanShapedRange:] 0x225c0 (insert, return the size) and the Fan 0x1c224 / Magnet
// 0x1b218 overrides: the first object in the cone starts the loop (snd_Push / snd_Pull nil)
void Game::ff_cone_entered(Entity* f, Entity* obj) {
    for (Entity* m : f->ff_cone)
        if (m == obj) return;
    const size_t prior = f->ff_cone.size();
    f->ff_cone.push_back(obj);
    // the override's visuals run when the prior size was 0 and the insert made it 1 (Magnet 0x1b24e cmp r5, #0 and 0x1b252
    // cmp r6, #1; an object already inside returned above), whatever the sound does
    if (f->ff_cone.size() == 1) event("ff_cone_first", f);
    if (prior == 0 && f->ff_cone.size() == 1 && !f->snd_field) {
        if (f->kind == EntityKind::Fan) sound_source("sfx_fan", true, 0x3E99999Au);
        else sound_source("sfx_magnet_pull", true, 0x00000000u);
        f->snd_field = true;
    }
}

// -[Forcefield anObjectLeftFromFanShapedRange:] 0x22578 (erase if present, return the size) and the Fan 0x1c188 /
// Magnet 0x1b110 overrides: an empty cone stops the loop (0.5 s, discard); stopSound on nil is a no-op
void Game::ff_cone_left(Entity* f, Entity* obj) {
    for (size_t i = 0; i < f->ff_cone.size(); ++i)
        if (f->ff_cone[i] == obj) {
            f->ff_cone.erase(f->ff_cone.begin() + static_cast<long>(i));
            break;
        }
    // the override's visuals run whenever the size returned is 0, also for an object that was never in the cone (Magnet
    // 0x1b138: the super's return only; ff_update calls this for every member outside the cone, every update)
    // Members are walked in insertion order here; the original's ObjsInCircularRange is a std::set ordered by address, so
    // with an entry and an outside member in one update the visual events' order can differ (P6 class, visual only)
    if (f->ff_cone.empty()) event("ff_cone_empty", f);
    if (f->ff_cone.empty() && f->snd_field) {
        sound_stop(f->kind == EntityKind::Fan ? "sfx_fan" : "sfx_magnet_pull", 0x3F000000u, true);
        f->snd_field = false;
    }
}

// -[Forcefield EndCollision:ci:] 0x22520: no sensor or type check; any ending contact removes the other entity.
void Game::ff_end_collision(Entity* f, Entity* other) {
    if (f->ff_members.empty()) return;
    // -[Forcefield anObjectLeftFromCircularRange:] 0x22608: first anObjectLeftFromFanShapedRange:, then the erase
    ff_cone_left(f, other);
    for (size_t i = 0; i < f->ff_members.size(); ++i)
        if (f->ff_members[i] == other) {
            f->ff_members.erase(f->ff_members.begin() + static_cast<long>(i));
            return;
        }
}

// -[Forcefield update:] 0x221a8 (after Step): per member, a cone-limited radial (Magnet) or facing (Fan) force with
// linear falloff over the 6 m circle, ApplyForce at the member's body position. Single precision except acos.
void Game::ff_update(Entity* f) {
    if (f->ff_members.empty()) return;
    b2Body* me = f->body;
    const b2Fixture* sf = me->GetFixtureList();
    while (sf && !sf->IsSensor()) sf = sf->GetNext();
    if (!sf) return;
    const auto* sh = static_cast<const b2CircleShape*>(sf->GetShape());
    const b2Transform& xf = me->GetTransform();
    const float Cx = (xf.position.x + xf.R.col1.x * sh->m_p.x) + xf.R.col2.x * sh->m_p.y;
    const float Cy = (xf.position.y + xf.R.col1.y * sh->m_p.x) + xf.R.col2.y * sh->m_p.y;
    const float ONE = lit(0x3F800000u), EPS = lit(0x34000000u);
    const std::vector<Entity*> members = f->ff_members;
    for (Entity* obj : members) {
        if (obj->destroyed || !obj->body) continue;
        if (!ff_applies_to(f, obj)) {  // doWeHaveToApplyForceToThisObj: NO -> anObjectLeftFromFanShapedRange: (0x223b8)
            ff_cone_left(f, obj);
            continue;
        }
        b2Body* ob = obj->body;
        const float dx = ob->GetTransform().position.x - Cx;
        const float dy = ob->GetTransform().position.y - Cy;
        const float dist = std::sqrt(dx * dx + dy * dy);
        float nx = dx, ny = dy;
        if (!(dist < EPS)) {
            const float inv = ONE / dist;
            nx = dx * inv;
            ny = dy * inv;
        }
        const float dot = f->dir_x * nx + f->dir_y * ny;
        const float ang = static_cast<float>(std::acos(static_cast<double>(dot)) * litd(0x404CA5DC20000000ull));
        if (ang > f->ff_range) {  // NaN counts as in range (ble at 0x2244a)
            ff_cone_left(f, obj);  // 0x2244e
            continue;
        }
        float gx = f->kind == EntityKind::Fan ? f->dir_x : nx;  // getForceDirection: Fan 0x1c084 / base 0x22090
        float gy = f->kind == EntityKind::Fan ? f->dir_y : ny;
        const float radius = sh->m_radius;
        float q = dist / radius;
        const float dlen = std::sqrt(gx * gx + gy * gy);
        q = std::fmin(ONE, q);
        const float fall = ONE - q;
        if (!(dlen < EPS)) {
            const float inv = ONE / dlen;
            gx = gx * inv;
            gy = gy * inv;
        }
        const float k = fall * dot;
        const float Fx = (gx * (k * f->ff_power)) * f->ff_dir;
        const float Fy = (gy * (k * f->ff_power)) * f->ff_dir;
        ob->ApplyForce(b2Vec2(Fx, Fy), ob->GetPosition());
        if (obj->kind == EntityKind::Bomb) mark("force_on_bomb", f);
        ff_cone_entered(f, obj);  // 0x22360..0x22386: not yet in ObjsInFanShapedRange -> newObjectEntered...
    }
}

// -[Bomb BeginCollision:ci:] 0x174e4
void Game::bomb_begin_collision(Entity* bomb, Entity* other, b2Contact* c) {
    if (bomb->cur_status == 8) return;
    // 0x17524..0x17574: [other isKindOfClass:Fragment] or BombForPath (the aim preview's, not in the core) -> return: no
    // bombCollided, no squash, no addNewTrack (review 2026-12-01: a new bomb landing on debris made a streak)
    if (other->kind == EntityKind::Fragment) return;
    const bool sensor = c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor();
    if (bomb_collided(bomb, other, c) != 0) {
        bomb->cur_status = 8;
        // 0x176dc..0x176f4: a collision that ends the bomb still calls addNewTrack unless it was a sensor (review
        // 2026-12-01, scene-graph sweep: the original had one more CCMotionStreak after every such hit)
        if (!sensor) event("track_hit", bomb);
        return;
    }
    if (sensor) return;
    // not removed, solid: squash animation (visual); against a BoundaryObj the bounce sound draws
    // rand() at 0x1768e (sfx_mouse_bounce0%d, r % 3 + 1); then addNewTrack (visual)
    if (other->kind == EntityKind::Boundary)
        sound("sfx_mouse_bounce0" + std::to_string(draw_rand(0x17692) % 3 + 1));
    event("bounce", bomb);
}

// -[Layer_Game bombCollided:counterPart:ci:] 0xfa88
int32_t Game::bomb_collided(Entity* bomb, Entity* other, b2Contact* c) {
    link_camera_ = true;  // 0xfaa8
    CollisionResult cr;
    FragmentDesc fd;  // var4 = 0 (0xfab4); the other fields are only read when var4 != 0
    collided_with_bomb(other, bomb, c, &cr, &fd);
    if (cr.remove_bomb && !is_registered(bomb)) register_to_be_removed(bomb);
    if (cr.remove_counterpart) register_to_be_removed(other);
    if (fd.types != 0) fragments_to_gen_.push_back(fd);  // showCollisionEffect 0x10b14: push_back
    show_collision_effect(cr, bomb, other);
    return cr.ret;
}

// -[Entity decreaseHP] 0x14a1c (HP--); -[SimpleObj decreaseHP] 0x1b604 returns the new HP and, while
// HP >= 1, swaps the sprite to "<sprite minus 3 chars>_%02d.png" and shakes it (visual only).
int32_t Game::decrease_hp(Entity* e) {
    mark("decrease_hp", e);
    if (e->kind != EntityKind::Simple) {
        refuse("decreaseHP for this class not ported");
        return e->hp;
    }
    e->hp -= 1;
    return e->hp;
}

// -[SimpleObj generateFragmentDesc:cr:frag:] 0x1b438 / -[Entity generateFragmentDesc:cr:frag:] 0x1523c
void Game::generate_fragment_desc(Entity* self, Entity* bomb, const CollisionResult& cr, FragmentDesc* fd) {
    // -[BoundaryObj generateFragmentDesc:cr:frag:] 0x21cb4 overrides the Entity version: only when the bomb's
    // curStatus is 4 (0x21cd6), desc = {its position, bomb sprite position, bomb getMovingVelocity, types 0x20}:
    // a ripple at the bomb, no fragments (visual).
    if (self->kind == EntityKind::Boundary) {
        if (bomb->cur_status == 4) {
            fd->types = 0x20;
            ripples_.push_back({bomb->spr_x, bomb->spr_y});
        }
        return;
    }
    if (self->kind == EntityKind::Simple && self->inst.name == "OBJ_OBSTACLE_100x100_02" && self->hp == 1) {
        fill_fragment_desc(self, bomb, fd);
        fd->types = 2;  // metal pieces when the two-hit crate cracks
        return;
    }
    if (cr.remove_counterpart) fill_fragment_desc(self, bomb, fd);
}

// fillFragmentDesc 0x15a78: var4 = refData gen_fragments; position = this sprite's position; area.
void Game::fill_fragment_desc(Entity* self, Entity* bomb, FragmentDesc* fd) {
    fd->types = self->ref->gen_fragments;
    if (fd->types == 0) return;
    fd->x = self->kind == EntityKind::Rail ? self->spr_x : self->inst.x;  // sprite.position (a rail thumb moves)
    fd->y = self->kind == EntityKind::Rail ? self->spr_y : self->inst.y;
    fd->area = self->area_size;
    if (bomb->cur_status == 4) {
        fd->types |= 0x20;  // ripple (visual)
        ripples_.push_back({bomb->spr_x, bomb->spr_y});
    }
}

// -[Layer_Game callback_genFragments:] 0x11908 (scheduled after callback_cleanupEntities:)
void Game::gen_fragments() {
    std::vector<FragmentDesc> q;
    q.swap(fragments_to_gen_);
    for (const auto& fd : q) generate_fragments(fd);
}

// -[Layer_Game(FragmentGenerator) generateFragments:] 0xbe18 (C037)
void Game::generate_fragments(const FragmentDesc& fd) {
    if (fd.types == 0) return;
    std::vector<int32_t> types;
    for (int32_t bit : {1, 2, 4})
        if (fd.types & bit) types.push_back(bit);
    float area = fd.area;
    const float p0x = fd.x * lit(kToMeters), p0y = fd.y * lit(kToMeters);
    EntityInstance inst;
    inst.scale = 1.0f;
    for (int i = 0; !(types.empty() || i > 8 || (i > 3 && area < 0.0f));) {
        inst.rotation = draw_rand(0xbfa2) % 360;
        const int32_t ra = draw_rand(0xbfc4);
        const int32_t rb = draw_rand(0xbfcc);
        float a = static_cast<float>(ra) * lit(kInv2Pow31);
        if ((draw_rand(0xbfe0) & 1) == 0) a = -a;
        float b = static_cast<float>(rb) * lit(kInv2Pow31);
        if ((draw_rand(0xbfee) & 1) == 0) b = -b;
        inst.x = fd.x + a * lit(kFragSpread);
        inst.y = fd.y + b * lit(kFragSpread);
        const int32_t sz = draw_rand(0xc024) % 10;
        const int32_t type = types[static_cast<uint32_t>(draw_rand(0xc036)) % static_cast<uint32_t>(types.size())];
        const char* material = type == 1 ? "WOODEN" : type == 2 ? "METAL" : "DEFAULT";
        const char* size = sz <= 3 ? "SMALL" : sz <= 7 ? "MID" : "LARGE";
        inst.name = std::string("OBJ_ETC_FRAGMENT_") + material + "_" + size;
        const float fmx = inst.x * lit(kToMeters), fmy = inst.y * lit(kToMeters);
        const float dx = fmx - p0x, dy = fmy - p0y;
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d > lit(kFragRange)) continue;  // retried without i++ (cannot happen: |a|, |b| < 1)
        Entity* f = create_entity(inst, /*scaled=*/true);
        if (!f) return;
        const float fa = f->area_size;
        const float u = d / -lit(kFragRange) + 1.0f;
        const float k = u * u;
        const float ang = hom::atan2f(dy, dx);
        const float m = (k + k) / device_.size_factor;
        f->body->ApplyLinearImpulse(b2Vec2(hom::cosf(ang) * m, hom::sinf(ang) * m), b2Vec2(fmx, fmy));
        f->body->ApplyAngularImpulse(std::sqrt(m));
        const int32_t rf = draw_rand(0xc386);
        const float fade = static_cast<float>(rf) * lit(kInv2Pow31) * 0.5f + 0.5f;
        actions_.run(&f->sprite_key, seq(interval(lit(kFragHold), "delay"), interval(fade, "fade_out"),
                                         call([this, f] {
                                             // callback_removeFragment:data: 0xbcb8: removeChild:cleanup:YES; the
                                             // last release deallocs the entity, removeBody runs now.
                                             if (!f->destroyed) {
                                                 world_->DestroyBody(f->body);
                                                 f->body = nullptr;
                                                 f->destroyed = true;
                                             }
                                         })));
        area -= fa;
        ++i;
    }
}

// -[Layer_Game(FragmentGenerator) removeFragments] 0xbcf8 (from callback_spawnBomb:): every Fragment
// still on the map goes into entities_to_remove.
void Game::remove_fragments() {
    for (const auto& e : entities_)
        if (e->kind == EntityKind::Fragment && !e->destroyed) register_to_be_removed(e.get());
}

// -[Layer_Game showCollisionEffect:cr:bomb:counterPart:] 0x10b08: queue fragments (none in level 1),
// then the bomb dying animation if the collision result is non-zero and spr_BombBurst is hidden.
void Game::show_collision_effect(const CollisionResult& cr, Entity* bomb, Entity* other) {
    if (cr.ret != 0 && !burst_visible_) show_bomb_dying(cr.ret, bomb, other);
}

// -[Layer_Game showBombDyingAni:bomb:counterPart:] 0x104e0, types 1 and 3: spr_BombBurst shows the
// boom, setVisible YES, runs CCSequence(aniDyingFX[1] (CCAnimate 0.63 s), CCCallFuncND
// callback_BombExplosionCompleted:data:[counterPart class]). Type 2 (electric shock): below (0x1070c).
void Game::show_bomb_dying(int32_t type, Entity* bomb, Entity* other) {
    mark(type == 2 ? "bomb_dies_shock" : type == 1 ? "bomb_dies_1" : "bomb_dies_3", other);
    (void)bomb;
    if (type != 1 && type != 2 && type != 3) {
        refuse("showBombDyingAni type " + std::to_string(type) + " not ported");
        return;
    }
    const bool cat = other && other->kind == EntityKind::Cat;
    burst_visible_ = true;
    burst_kind_ = type == 2 ? 2 : 1;
    // 0x108e0..0x10990: spr_BombBurst.position = tiledMap.position + bomb.sprite.position, read here inside the world
    // step: the sprite still holds the previous tick's sync and the map is not yet moved by this tick's camera
    // (review 2026-11-30: the app placed it from the body after the step and the map after the camera)
    if (bomb) burst_screen_x_ = map_x_ + bomb->spr_x, burst_screen_y_ = map_y_ + bomb->spr_y;
    if (type == 2) {
        // 0x1070c: effect_mouse_shock0001 frame, CCSequence(CCRepeat(aniDyingFX[2] (CCAnimate 0.2 s,
        // -[Layer_Game init] 0x11b6e), 3), CCCallFuncND callback_BombExplosionCompleted:data:); then rand()
        // at 0x107fa picks sfx_mouse_electricshock0%d (r % 3 + 1), sound only.
        actions_.run(&burst_, seq(interval(3.0f * lit(0x3E4CCCCDu), "effect_mouse_shock x3"),
                                  call([this, cat] { bomb_explosion_completed(cat); })));
        sound("sfx_mouse_electricshock0" + std::to_string(draw_rand(0x107fe) % 3 + 1));
        if (other && !cat) play_mocking_short();
        return;
    }
    sound("sfx_bomb_explosion");  // 0x106e8, 0x10706
    sound("sfx_mouse_die");
    if (other && !cat) play_mocking_short();  // [cat playMocking:YES] 0x105ca (counterPart set, not a Cat)
    actions_.run(&burst_, seq(interval(lit(kBoomDuration), "effect_bomb_boom"),
                              call([this, cat] { bomb_explosion_completed(cat); })));
}

// -[Cat playMocking:YES] 0x19450: the cat sprite runs Seq(Delay 0.4, CallFunc callback_playMockingShort) (no
// stopAllActions); the callback (0x19324) restarts the mocking animation and plays sfx_cat_mocking_short.
void Game::play_mocking_short() {
    for (const auto& e : entities_)
        if (e->kind == EntityKind::Cat && !e->destroyed) {
            Entity* cat = e.get();
            actions_.run(&cat->sprite_key, seq(interval(lit(0x3ECCCCCDu), "delay"), call([this, cat] {
                event("mock_short", cat);
                sound("sfx_cat_mocking_short");
            })));
            return;
        }
}

// -[Layer_Game callback_BombExplosionCompleted:data:] 0xfb54
void Game::bomb_explosion_completed(bool counterpart_is_cat) {
    actions_.stop_all(&burst_);
    burst_visible_ = false;
    if (counterpart_is_cat) {
        game_state_ = 1;
        show_result_screen();
        return;
    }
    if (remain_count_ >= 1) {
        // enableUI, then scrollToBombGenPos:YES scrollDur:0.25 (0xfbc4): the next bomb.
        scroll_to_bomb_gen_pos(true, lit(kRespawnScroll));
        return;
    }
    // 0xfbf0..0xfc1c: no bombs left: sfx_stageclear_fail, then refreshCurLevel:YES at once (gameState stays 0, so
    // the old world keeps stepping during the fade-in). The fade node is running: the action starts unpaused.
    sound("sfx_stageclear_fail");
    refresh_cur_level(true, /*paused=*/false);
}

// -[Entity collidedWithBomb:ci:cr:fragment:] 0x1511c and the per-class handlers.
void Game::collided_with_bomb(Entity* self, Entity* bomb, b2Contact* c, CollisionResult* cr, FragmentDesc* fd) {
    const bool sensor = c->GetFixtureA()->IsSensor() || c->GetFixtureB()->IsSensor();
    mark(sensor ? "sensor" : "hit", self);
    if (sensor) {
        if (self->kind == EntityKind::Tesla) {
            // -[TeslaCoil collisionDetectedWithSensor:ci:cr:] 0x1d5d0: isTeslaActive (= !isCharging) ->
            // removeBomb 1, ret 2 (shock); else 0, 0.
            const bool active = !self->tesla_charging;
            cr->remove_bomb = active;
            cr->ret = active ? 2 : 0;
        } else if (self->kind == EntityKind::Cannon) {
            // -[Cannon collisionDetectedWithSensor:ci:cr:] 0x20a20: not the loaded bomb -> ret 0, [bomb loadCannon:]
            // (0x16904: cannonToLoad, static, remainTime += 3.0f), loadedBomb, sprite Seq(3 x 0.05f, callback_LoadBomb).
            if (self->loaded_bomb != bomb) {
                cr->ret = 0;
                sound("sfx_cannon_load");
                bomb->cannon_to_load = self;
                bomb->body->SetType(b2_staticBody);
                bomb->remain_time = bomb->remain_time + lit(0x40400000u);
                self->loaded_bomb = bomb;
                self->cannon_state = 1;  // obj_cannon_loading_0001..3 animation
                actions_.run(&self->sprite_key, seq(interval(3.0f * lit(0x3D4CCCCDu), "obj_cannon_loading"),
                                                    call([this, self] { cannon_load_bomb(self); })));
            }
        } else if (self->kind == EntityKind::Warp) {
            // -[WarpObj collisionDetectedWithSensor:ci:cr:] 0x1f84c (no cr writes): with a partner and another
            // bomb than the held one: hold it, [bomb readyToWarpIn:counterPart] (0x16b98: static, remainTime +=
            // 3.0f, warpTarget, curStatus 5, stopMoving), then Seq(ani_ReadyInOut 7 x 0.1f, callback_Entered).
            if (self->pair && self->held_bomb != bomb) {
                self->held_bomb = bomb;
                sound("sfx_warp");
                bomb->body->SetType(b2_staticBody);
                bomb->remain_time = bomb->remain_time + lit(0x40400000u);
                bomb->warp_target = self->pair;
                bomb->cur_status = 5;
                event("stop_moving", bomb);  // readyToWarpIn's stopMoving (0x16c10): the body is static, the roll resets
                actions_.run(&self->effect_key, seq(interval(7.0f * lit(0x3DCCCCCDu), "ani_ReadyInOut"),
                                                    call([this, self] { warp_entered(self); })));
                event("guide_warp_inserted", self);  // onWarpInserted 0x1f936
            }
        } else if (self->kind == EntityKind::Item && !self->is_eaten) {
            // -[Item collisionDetectedWithSensor:ci:cr:] 0x1a7d8: sprCheeseEffect runs
            // CCSequence(CCAnimate aniCheeseEffect 10 x 0.04, CCCallFunc callback_remove).
            self->is_eaten = true;
            eaten_count_ += 1;  // -[Layer_Game eatItem:] 0xfa4e
            sound("sfx_cheese_eat");
            event("eaten", self);
            cr->remove_bomb = false;
            cr->ret = 0;
            actions_.run(&self->effect_key,
                         seq(interval(static_cast<float>(kCheeseFrames) * lit(kCheeseDelay), "effect_cheese"),
                             call([this, self] { register_to_be_removed(self); })));
        }
    } else if (self->kind == EntityKind::Brick) {
        // -[Brick collisionDetectedWithSolidFixture:ci:cr:] 0x1bdb0 (no super call): sprite stopAllActions; the
        // bomb bounces (ret 0) and the brick breaks itself: CCSequence(CCScaleTo 0.05, aniFragged 4 x 0.05,
        // CCCallFunc callback_RemoveMyselfFromGame -> registerTobeRemoved:). Status 4 removes both.
        actions_.stop_all(&self->sprite_key);
        if (bomb->cur_status == 4) {
            cr->remove_bomb = true;  // 0x1bde8..0x1bdf4: both removed, HP 0, no break animation
            cr->remove_counterpart = true;
            self->hp = 0;
        } else {
            cr->remove_bomb = false;
            cr->remove_counterpart = false;
            cr->ret = 0;
            actions_.run(&self->sprite_key,
                         seq(interval(lit(kBrickHit), "scale_to"), interval(4.0f * lit(kBrickHit), "ani_fragged"),
                             call([this, self] { register_to_be_removed(self); })));
        }
    } else if (self->kind == EntityKind::Spike) {
        // -[SpikeObj collisionDetectedWithSolidFixture:ci:cr:] 0x21780 (no super call)
        if (bomb->cur_status == 4) {
            cr->remove_bomb = true;
            cr->remove_counterpart = true;
            self->hp = 0;
        } else if (actions_.running(&self->node_key) != 0) {
            // a turn is running: no writes
        } else {
            b2Fixture* fa = c->GetFixtureA();
            b2Fixture* fb = c->GetFixtureB();
            b2Fixture* mine = fa->GetBody() == self->body ? fa : fb;
            if (mine->GetUserData() != nullptr) {
                cr->remove_bomb = true;
                cr->ret = 1;
            } else {
                sound("sfx_spike_bounce");
                spike_turn(self);
            }
        }
    } else if (self->kind == EntityKind::Warp && self->held_bomb == bomb) {
        // -[WarpObj collisionDetectedWithSolidFixture:ci:cr:] 0x1f444: the held bomb is ignored
    } else {
        // -[Entity collisionDetectedWithSolidFixture:ci:cr:] 0x15260 (Cat 0x18e84 calls it first)
        if (bomb->cur_status == 4) {
            // 0x15276..0x152a6: removeBomb; isInvinsibleEntity (Cat 0x1892c, BoundaryObj 0x21c64) keeps the
            // counterpart, else removeCounterpart and HP = 0.
            cr->remove_bomb = true;
            if (self->kind == EntityKind::Cat || self->kind == EntityKind::Boundary) {
                cr->remove_counterpart = false;
            } else {
                cr->remove_counterpart = true;
                self->hp = 0;
            }
        } else {
            if (self->ref->destruct_bomb != 0) cr->remove_bomb = true;  // shouldDestructBomb: 0x149b0
            if (self->ref->hp != -1) cr->remove_counterpart = decrease_hp(self) < 1;  // isDestructible 0x1498c
        }
        // -[Cat collisionDetectedWithSolidFixture:ci:cr:] after super: burst animation, then rand() at
        // 0x18f16 picks the die sound (r % 3 == 0 -> sfx_cat_die01), sound only.
        if (self->kind == EntityKind::Cat) {
            sound("sfx_cat_die0" + std::to_string(draw_rand(0x18f1a) % 3 + 1));
            event("cat_die", self);
        } else if ((self->kind == EntityKind::Simple || self->kind == EntityKind::Wall) && !cr->remove_bomb) {
            // WallObj is a SimpleObj subclass and inherits the squash (review 2026-12-01: walls never squashed)
            event("squash", self);  // SimpleObj 0x1b4d0: !shouldDestructBomb -> squash (visual)
        }
        // -[SimpleObj collisionDetectedWithSolidFixture:ci:cr:] guide hooks (walls are SimpleObj too): onWallObjBounced
        // 0x1b5b0 when the bomb survives, then onSimpleObjDestroyed 0x1b5c2 when the counterpart is removed
        if (self->kind == EntityKind::Simple || self->kind == EntityKind::Wall) {
            if (!cr->remove_bomb) event("guide_obj_bounced", self);
            if (cr->remove_counterpart) event("guide_obj_destroyed", self);
        }
    }
    if (!cr->remove_bomb) cr->ret = 0;
    // 0x1516a: the refData collision sound when the bomb survives (or the counterpart is the Cat)
    if (self->ref && !self->ref->sfx_collision.empty() && (!cr->remove_bomb || self->kind == EntityKind::Cat))
        sound(self->ref->sfx_collision.substr(0, self->ref->sfx_collision.size() - 4));
    generate_fragment_desc(self, bomb, *cr, fd);  // 0x151e8, after decreaseHP
}

void Game::tick(float dt) {
    // CCActionManager runs before Layer_Game update: (both priority 0, manager scheduled first).
    in_action_pass_ = true;
    actions_.update(dt);
    in_action_pass_ = false;
    in_update_pass_ = true;
    struct EndPass { bool& f; ~EndPass() { f = false; } } end_pass{in_update_pass_};
    if (layer_paused_) return;  // Layer_Game update: and its timers are paused with the layer
    // -[Layer_Game update:] 0x11054: Step only while gameState == 0 and the map exists (C001).
    if (game_state_ == 0 && map_present_) {
        time_elapsed_ = time_elapsed_ + dt;  // 0x110ae
        world_->Step(lit(kStep), 8, 1);
        sync_after_step(dt);
    }
    // TeslaCoil update: entries were appended to the priority-0 update list after Layer_Game's, in
    // activation order; an entry added during this pass (activation in the action pass) runs in it.
    for (size_t i = 0; i < update_order_.size(); ++i) {
        Entity* u = update_order_[i];
        if (u->destroyed) continue;
        if (u->kind == EntityKind::Tesla) tesla_update(u, dt);
        else if (u->kind == EntityKind::Bomb) bomb_update(u, dt);
        else if (u->kind == EntityKind::Cannon) cannon_update(u, dt);
        else if (u->kind == EntityKind::Fan || u->kind == EntityKind::Magnet) ff_update(u);
    }
    cleanup_entities();
    gen_fragments();  // scheduled after callback_cleanupEntities: in Layer_Game init (0x11bf6)
    // Bomb timers (scheduled later than Layer_Game's, so after them): CCTimer update (cocos2d 1.0.0
    // CCScheduler.m:134): first update sets elapsed 0, then += dt, fires at >= interval and resets.
    for (const auto& e : entities_) {
        if (e->kind != EntityKind::Bomb || e->destroyed || !e->sec_timer) continue;
        if (e->sec_elapsed == -1.0f) e->sec_elapsed = 0.0f;
        else e->sec_elapsed += dt;
        if (e->sec_elapsed >= lit(kOne)) {
            const float el = e->sec_elapsed;
            e->sec_elapsed = 0.0f;
            update_1sec(e.get(), el);
        }
    }
}

// -[Bomb update_1Sec:] 0x17cf8 (called by its CCTimer with the timer's elapsed time):
// remainTime -= elapsed; <= 0 -> rollingTimeout; <= 3 -> sweat sprite (visual).
void Game::update_1sec(Entity* b, float dt) {
    b->remain_time = b->remain_time - dt;
    if (b->remain_time <= 0.0f) rolling_timeout(b);
}

// -[Bomb rollingTimeout] 0x16c8c: still rolling -> showBombDyingAni(3, bomb, nil), registerTobeRemoved,
// curStatus = 8.
void Game::rolling_timeout(Entity* b) {
    if (b->cur_status != 3) return;
    mark("rolling_timeout", b);
    show_bomb_dying(3, b, nullptr);
    register_to_be_removed(b);
    b->cur_status = 8;
}

// -[Layer_Game callback_cleanupEntities:] 0x11970: onDestroy each, then clear the set.

void Game::cleanup_entities() {
    std::vector<Entity*> order = to_remove_;
        // shipped order (COMPAT_DEBT P6): newest created first. The original iterates a std::set<Entity*> by heap
        // address, which depends on its allocator's reuse of freed blocks; measured against the oracle 2026-11-12
        // (compare_all --product): newest first matches 66 of 80 level runs, oldest first only 54.
        std::sort(order.begin(), order.end(), [](Entity* a, Entity* b) { return a->serial > b->serial; });
    for (Entity* e : order) {
        if (e->destroyed) continue;
        // -[Entity onDestroy] 0x15098: the refData destroy sound (EntityPair overrides it without one)
        if (e->kind != EntityKind::Warp && e->ref && !e->ref->sfx_destroy.empty())
            sound(e->ref->sfx_destroy.substr(0, e->ref->sfx_destroy.size() - 4));
        // -[EntityPair onDestroy] 0x15598: [counterPart resetPair] when it has one. -[WarpObj resetPair] 0x1f4d0:
        // [super resetPair] (-[EntityPair resetPair] 0x14acc: counterPart = nil), so the partner no longer warps
        // (collisionDetectedWithSensor: tests counterPart), then CCFadeIn 0.3 on its spr_Closed[0..1] (visual).
        if (e->kind == EntityKind::Warp && e->pair) {
            Entity* partner = e->pair;
            mark("warp_pair_reset", partner);
            partner->pair = nullptr;
            event("warp_closed", partner);
        }
        mark("destroyed", e);
        world_->DestroyBody(e->body);
        e->body = nullptr;
        e->destroyed = true;
        actions_.stop_all(&e->sprite_key);  // removeChild:cleanup:YES stops the entity's node actions
        actions_.stop_all(&e->effect_key);
        actions_.stop_all(&e->node_key);
    }
    to_remove_.clear();
}


}  // namespace hom
