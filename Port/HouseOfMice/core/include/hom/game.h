// House of Mice port: gameplay core (all entity classes the 80 shipped levels use) and the level timeline that
// drives them (C028-C031). Engine-independent: no Axmol, no rendering, no audio. Every rule names its source
// contract (Cnnn: the project's source-contract registry, kept with the development records).
// What is ported, ported but never exercised by an oracle run, or not ported is recorded in the project's method
// ledger (development records), not in this comment (K26). Paths the port has not ported stop with
// an error (refuse(), never approximated).
#pragma once
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "hom/actions.h"
#include "hom/apple_random.h"
#include "hom/level_file.h"
#include "hom/ref_table.h"

class b2World;
class b2Body;
class b2Contact;
struct b2Vec2;

namespace hom {

enum class EntityKind { Boundary, Cat, Bomb, Item, Simple, Fragment, Wall, Brick, Tesla, Warp, Cannon, Spike, Rail, Fan, Magnet };

struct Entity {
    EntityKind kind;
    const RefData* ref = nullptr;
    EntityInstance inst;          // positions already multiplied by getSizeFactor() (iPad pixels)
    b2Body* body = nullptr;
    bool destroyed = false;
    int32_t hp = 0;          // Entity.HP = refData hp (Entity init 0x15722)
    float area_size = 0.0f;  // Entity.areaSize = sprite contentSize w * h (Entity init 0x15740)
    // Item
    bool is_eaten = false;
    // Bomb (ivar curStatus: 0 appearing, 1 ready, 2 touching, 3 rolling, 4 special, 8 finished)
    int32_t cur_status = 0;
    float touch_begin_x = 0.0f, touch_begin_y = 0.0f;  // m_touchBegin, GL points * 0.03125
    float touch_cur_x = 0.0f, touch_cur_y = 0.0f;      // m_touchCurPos
    float remain_time = 0.0f;   // Bomb.remainTime (rollBomb: 10.0f)
    bool sec_timer = false;     // schedule:update_1Sec: interval:1.0 (CCTimer)
    float sec_elapsed = -1.0f;  // CCTimer elapsed (-1 until its first update)
    // TeslaCoil (registry C041): isCharging, curChargePercent, initialChargeRatio, scheduleUpdate done,
    // tag-100 Tesla lightning node visible (emitTesla .. chargeTesla)
    bool tesla_charging = false;
    float tesla_charge = 0.0f;
    int32_t tesla_ratio = 0;
    bool tesla_scheduled = false;
    bool tesla_visible = false;
    float launch_rot = 0.0f;  // -[Bomb launchCannonBomb] 0x167b0: sprite.rotation = cannon.sprite.rotation (visual)
    uint32_t item_start_rand = 0;  // -[Item init...] 0x1aa98: rand() for the jump loop's start delay (visual)
    uint32_t lightning_seed = 0;  // -[Tesla draw] 0x1d170: this frame's rand() seed for drawLightning (visual)
    // EntityPair / WarpObj (registry C047): counterPart, heldBomb; Entity.direction (SetRotation:applyToBody:)
    Entity* pair = nullptr;
    Entity* held_bomb = nullptr;
    float dir_x = 0.0f, dir_y = 0.0f;
    // Bomb.warpTarget (the exit warp while warping)
    Entity* warp_target = nullptr;
    // Cannon (registry C048): loadedBomb, aimAngleRange, initialDirection, sprite rotation, sprIgnition visible;
    // Bomb: cannonToLoad, ani_CannonBomb running on the sprite (a cannon launch happened)
    Entity* loaded_bomb = nullptr;
    float cannon_range = 0.0f;
    int32_t cannon_init_dir = 0;
    float sprite_rot = 0.0f;
    bool ignition_visible = false;
    Entity* cannon_to_load = nullptr;
    bool cannon_launched = false;
    // the entity sprite's position (points, map space), set by SetPosition:applyToBody: (instance position at init)
    float spr_x = 0.0f, spr_y = 0.0f;
    // RailObj (registry C050): thumbMovingRange, durationTriggerReciprocating, DESTRUCT kind, drag state
    float rail_r0x = 0.0f, rail_r0y = 0.0f, rail_r1x = 0.0f, rail_r1y = 0.0f;
    float rail_dur = 0.0f;
    bool rail_destruct = false;
    bool rail_drag = false;
    float drag_prev_x = 0.0f, drag_prev_y = 0.0f;  // previousLocationInView of the dragging touch (window points)
    // Forcefield (Fan, Magnet; registry C051): forceDirection, forceRange, power, ObjsInCircularRange (insertion order:
    // each member gets one force per tick, so the original's pointer order changes nothing)
    // Cannon display frame for the muzzle offset: 0 idle/empty, 1 loading animation, 2 empty (loading bomb), 3 loaded
    int cannon_state = 0;
    float ff_dir = 0.0f, ff_range = 0.0f, ff_power = 0.0f;
    std::vector<Entity*> ff_members;  // Forcefield.ObjsInCircularRange (sensor contacts)
    std::vector<Entity*> ff_cone;     // Forcefield.ObjsInFanShapedRange (inside the cone, kept by update:)
    // created inside the action pass (a CCCallFunc: level build, callback_spawnBomb): cocos2d 1.0's action manager
    // visits a target added during its pass in that pass, so the actions the entity starts take their first step in
    // its creation tick (Presenter steps them at once; review 2026-11-30, scene-graph trace)
    bool born_in_action_pass = false;
    bool flip = false;  // SpikeObj: sprite flipX = instance int 0 (turn direction, second spike 03 / 09)
    // action-manager keys for the entity's nodes (the entity node, its sprite, an effect sprite)
    char node_key = 0, sprite_key = 0, effect_key = 0;
    char tip_key[2] = {0, 0};  // TeslaCoil sprTipSparks[2] (action targets)
    // sound sources held in ivars (sound_map G12-G15, G19): snd_Push / snd_Pull, snd_Charge, snd_Emit, snd_Ignition
    bool snd_field = false, snd_charge = false, snd_emit = false, snd_ignition = false;
    uint64_t serial = 0;       // creation order
};

// Read-only drawing data for an app layer (no game state is changed by reading it). Positions are in the
// tiled map's space (points, y up, origin at the map's bottom-left), rotation in cocos degrees (clockwise).
struct EntityView {
    uint64_t id = 0;         // stable per sprite (entity serial, plus a sub index for extra sprites)
    EntityKind kind = EntityKind::Boundary;
    std::string frame;       // sprite frame name in the HD atlases
    float x = 0.0f, y = 0.0f, rotation = 0.0f;
    float scale_x = 1.0f, scale_y = 1.0f;
    int z = 0;
    std::vector<ActiveAction> anims;  // running actions on the entity's sprite and effect nodes
};

// collisionResult (debug type, 8 bytes): bomb is removed, counterpart is removed, return value.
struct CollisionResult {
    bool remove_bomb = false;
    bool remove_counterpart = false;
    int32_t ret = 1;
};

// fragmentDesc (debug type, 32 bytes): only the fields generateFragments: reads are kept.
struct FragmentDesc {
    float x = 0.0f, y = 0.0f;  // @0: the destroyed object's sprite position (pixels)
    float area = 0.0f;         // @0x18: its areaSize
    int32_t types = 0;         // @0x1c: 1 wood, 2 metal, 4 default, 0x20 ripple (visual)
};

struct Mark {
    uint64_t tick;
    std::string what, cls, inst;
};

class Game {
public:
    // Device constants of the HD 1.0.3 baseline on iPad (C019).
    struct Device {
        float size_factor = 2.0f;           // getSizeFactor() on iPad (bits 0x40000000)
        float win_height_points = 1024.0f;  // CCDirector winSize.height, portrait iPad
    };

    // map_w/h_px: Layer_Game.tileMapWidth/HeightInPixels = TMX mapSize * tileSize of <map>-hd.tmx.
    Game(LevelFile level, int32_t map_w_px, int32_t map_h_px);
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    // -[Scene_Game init] -> -[Layer_Game refreshCurLevel:NO] (C028): queues the level fade
    // sequence on a node that is not running yet.
    // paused: the fade node is not running yet (first load from Scene_Game init); a reload runs it at once.
    void refresh_cur_level(bool quick, bool paused = true);
    // -[Scene_Game init] UI layers, created after Layer_Game and before refreshCurLevel:. Only their
    // rand() draws are game state: -[UII_Result init] 0x138ca draws once per cheering mouse,
    // a fixed loop over tags 0x64..0x69 (6 draws).
    void create_ui_layers();
    // The game scene's onEnter (cocos2d: CCDirector setNextScene after the frame's scheduler tick):
    // its nodes start running, so their queued actions are resumed.
    void enter_scene();

    // Touch delivered by the run loop before the frame's scheduler tick (window points, y down).
    void touch(char phase, float x, float y);

    // One CCScheduler tick: CCActionManager update: (dt), Layer_Game update: (Step when
    // gameState == 0 and the map exists), then callback_cleanupEntities:.
    void tick(float dt);
    // CCDirector drawScene visit after the tick (also while the layer is paused): draws made while
    // rendering (-[Tesla draw]).
    void render();

    int32_t game_state() const { return game_state_; }

    // rand(): Apple Libc rand() state at Layer_Game creation (the menus draw from it too, and they
    // are not part of the core).
    void set_rand_state(uint32_t next) { rand_.seed(next); }
    // Process-wide state the original keeps across levels (COMPAT_DEBT P7): the rand() stream and the two
    // firework accumulators (function statics 0x14a524, 0x14a580). The app hands it from one Game to the next;
    // the trace harness never calls these (one fresh process per run, which is what the oracle does).
    struct Carry {
        uint32_t rand_state = 1;
        float tail_elapsed = 1.0f;
        float ignition_elapsed = 1.0f;
    };
    Carry carry() const { return {rand_.state(), tail_elapsed_, ignition_elapsed_}; }
    void set_carry(const Carry& c) {
        rand_.seed(c.rand_state);
        tail_elapsed_ = c.tail_elapsed;
        ignition_elapsed_ = c.ignition_elapsed;
    }
    const std::string& fatal() const { return fatal_; }  // non-empty: a refused, unported path ran
    // App-layer drawing (visual only): sprites to draw this frame, the tiled map's position, bombs left.
    void snapshot(std::vector<EntityView>* out) const;
    float map_x() const { return map_x_; }
    float map_y() const { return map_y_; }
    // read-only, for the app's camera drag lead (DrawSmoother): Layer_Game owns the touch and its last point (window y)
    bool layer_dragging() const { return layer_touch_; }
    float layer_prev_y() const { return layer_prev_y_; }
    int32_t map_h_px() const { return map_h_px_; }
    int32_t remain_count() const { return remain_count_; }
    // Layer_Game.EatenCheeseCount and timeElapsed (ingame_ui_spec section 5), read by the result screen
    int32_t eaten_cheese() const { return eaten_count_; }
    float time_elapsed() const { return time_elapsed_; }
    bool paused() const { return layer_paused_; }
    // -[Layer_Game pause] / resume (pause menu, result screen) and the HUD reset / result retry
    // CDocument::LevelCleared at -[Layer_Game showResultScreen] 0x1139a: the save's top-3 index for this clear (the
    // app answers from its PlayData, the trace harness from the oracle's save file); -1 when nobody answers
    void set_level_cleared(std::function<int32_t(int32_t cheeses, float elapsed)> fn) { level_cleared_ = std::move(fn); }
    // ---- Rebase (port addition for the aim-path hint, COMPAT_DEBT A5; it changes nothing in a game that only
    // captures). A level load (retry, next level in place) keeps the same b2World and Layer_Game, so a copy of the game
    // could otherwise only be rebuilt by replaying everything since the scene was made. At each level load, right after
    // the stage is cleared (no bodies left), a capturing game records what survives: the empty world's allocation state
    // (world_image.h), the rand() state and the layer fields a level does not reset. A fresh game given that record
    // (set_rebase) applies it at its own first level load, at the same point: from there it runs as the original game.
    // `clean` is false when anything else survived that the record cannot carry (an action other than the level fade
    // still running), and then the record must not be used. Verified bit-exact by tools/hom_rebase_check.cpp.
    struct Rebase;
    void capture_rebases(bool on) { rebase_capture_ = on; }
    uint64_t rebase_count() const { return rebase_count_; }  // level loads captured so far
    std::shared_ptr<const Rebase> last_rebase() const { return last_rebase_; }
    static bool rebase_clean(const Rebase& r);
    void set_rebase(std::shared_ptr<const Rebase> r) { rebase_pending_ = std::move(r); }
    int32_t result_top3() const { return result_top3_; }
    void pause_game();
    void resume_game();
    void retry();
    // The next level in place, same Layer_Game and b2World (the app decides CanPlayNextLevel == 1 first):
    // UII_Result menuCallBack_Next: 0x129c8 (from_result): [gameLayer resume], CDocument::LoadLevel, refreshGame:0;
    // UII_MainMenu menuCallBack_SkipLevel: 0x1475c: hideLayer, LoadLevel, [gameLayer refreshCurLevel:0], [gameLayer resume].
    // The new level is read by the reload at the white flash's midpoint (loadLevel:data: 0xfd4c reads doc+0x24).
    void next_level(LevelFile level, int32_t map_w_px, int32_t map_h_px, bool from_result);
    const LevelFile& level() const { return level_; }
    // Game-level nodes' running actions ("burst", "result", "fade") for the app, visual only.
    void node_actions(const std::string& node, std::vector<ActiveAction>* out) const;
    // an entity's running actions (sprite, effect and node keys), also for entities the snapshot leaves out (an eaten
    // Item: its sprCheeseEffect still runs, -[Item collisionDetectedWithSensor:] 0x1a952..0x1a960)
    void entity_actions(const Entity& e, std::vector<ActiveAction>* out) const;
    // Sounds the original plays, in order since the last call (visual/audio only; the app drains it).
    std::vector<std::string> take_sounds() { auto s = std::move(sounds_); sounds_.clear(); return s; }
    // One firework sprite the original emits (visual only), with the rand() values it drew, in draw order:
    // ignition (Cannon generateFirework_Ignition: 0x1ffe0, 7 values) or bomb tail (Bomb generateFirework_BombTail:
    // 0x16384, 5 values); x, y: the emitter sprite's position (pixels) at emission; dir: the cannon's direction.
    struct Firework {
        bool ignition = false;
        float x = 0.0f, y = 0.0f, dir_x = 0.0f, dir_y = 0.0f;
        int32_t r[7] = {0, 0, 0, 0, 0, 0, 0};
    };
    std::vector<Firework> take_fireworks() { auto f = std::move(fireworks_); fireworks_.clear(); return f; }
    // CCRipple3D on Layer_Game after a cannon-bomb hit (generateFragments: 0xc4a4, frag types & 0x20): the bomb's
    // sprite position (fillFragmentDesc 0x15ae0 stores it at +8), pixels; visual only
    std::vector<std::pair<float, float>> take_ripples() { auto r = std::move(ripples_); ripples_.clear(); return r; }
    // One-shot visual events for the app (what, entity serial), visual only, in order since the last call:
    // "bounce" (bomb squash + new track), "squash" (obstacle), "mock_short" (cat, after 0.4 s), "cat_die",
    // "roll" (new track), "eaten" (cheese), "damage" (obstacle frame swap + shake)
    struct VisualEvent {
        std::string what;
        uint64_t serial;
        float x = 0.0f, y = 0.0f;  // new_track from warpNow: the sprite position the streak starts at
        // raised in the update pass (world step, Layer_Game / entity updates): actions the app starts for it take their
        // first step next tick; false = before or inside the action pass (touch handling, action callbacks): this tick
        bool update_pass = false;
    };
    std::vector<VisualEvent> take_events() { auto v = std::move(events_); events_.clear(); return v; }
    const std::vector<std::unique_ptr<Entity>>& entities() const { return entities_; }
    void enable_marks(bool on) { marks_on_ = on; }
    std::vector<Mark> take_marks() { auto m = std::move(marks_); marks_.clear(); return m; }
    // body pose in map pixels / cocos degrees for the app (visual only)
    bool body_pose(const Entity* e, float* x, float* y, float* angle) const;
    // body position (metres) and |linear velocity|, as Layer_Game update: reads them for setRealPos: (0x1123c..0x11264)
    bool body_motion(const Entity* e, float* mx, float* my, float* speed) const;
    int32_t cur_status_of_bomb() const;
    bool layer_paused() const { return layer_paused_; }  // -[Layer_Game pause]: the layer and every child (app: the world's nodes)
    // spr_BombBurst's position in Layer_Game space, set once when the bomb dies (showBombDyingAni 0x108e0)
    void burst_screen(float* x, float* y) const { *x = burst_screen_x_; *y = burst_screen_y_; }
    // Layer_Game.posBomb (map points): set at callback_spawnBomb and by every update's body sync while a bomb exists, never
    // cleared (the cat keeps gazing at the last one after the bomb is gone: -[CatFace gazeMouse:] 0x18960 returns on (0,0))
    void pos_bomb(float* x, float* y) const { *x = pos_bomb_x_; *y = pos_bomb_y_; }
    // spr_BombBurst shown (setVisible YES with its first frame at once, showBombDyingAni 0x104e0); 2: the shock frames
    int burst_kind() const { return burst_visible_ ? burst_kind_ : 0; }
    // the bomb's level-file instance position (map pixels): BombPathManager.bombPos, set once in buildLevel 0x12162
    // (initBombPathManager: 0x2836c), the start of every aim trace (addBombPath: 0x282b8, updateDirectionOfCurPath: 0x28320)
    bool bomb_gen_pos(float* x, float* y) const;


    // Contact dispatch from CollisionHandler::BeginContact (C021).
    void begin_contact(b2Contact* contact);
    void end_contact(b2Contact* contact);

private:
    void load_level(bool quick);
    void clear_stage();
    void sync_after_step(float dt);
    void camera_lookat(float tx, float ty, float dt);
    void build_level();
    void scroll_to_bomb_gen_pos(bool quick, float dur);
    void spawn_bomb();
    void show_bomb(Entity* b, int32_t param);
    void activate_bomb(Entity* b);
    void swipe_timeout(Entity* b);
    void roll_bomb(Entity* b, const b2Vec2& force);
    void update_1sec(Entity* b, float dt);
    void rolling_timeout(Entity* b);
    void show_collision_effect(const CollisionResult& cr, Entity* bomb, Entity* other);
    void show_bomb_dying(int32_t type, Entity* bomb, Entity* other);
    void bomb_explosion_completed(bool counterpart_is_cat);
    void play_wagging(Entity* cat);
    void brick_idle(Entity* brick);
    void add_tesla_coils(Entity* t);
    void tesla_activate(Entity* t);
    void charge_tesla(Entity* t);   // -[TeslaCoil chargeTesla] 0x1d634
    void play_mocking_short();      // -[Cat playMocking:YES] 0x19450
    void emit_tesla(Entity* t);     // -[TeslaCoil emitTesla] 0x1daf4
    void tesla_update(Entity* t, float dt);
    void set_position_px(Entity* e, float x, float y);
    void warp_entered(Entity* entry);
    void warp_ready_to_out(Entity* exit, Entity* bomb);
    void warp_lets_rock(Entity* exit);
    void bomb_update(Entity* b, float dt);
    void set_rotation(Entity* e, int32_t deg);
    std::unique_ptr<Action> rotate_to_hom(Entity* c, float dur, float dst);
    void cannon_load_bomb(Entity* c);
    void cannon_loaded(Entity* c);
    void cannon_start_reciprocating(Entity* c);
    void cannon_shot(Entity* c);
    void launch_cannon_bomb(Entity* b);
    void cannon_update(Entity* c, float dt);
    void add_spike_fixtures(Entity* s);
    void spike_turn(Entity* s);
    void rail_init(Entity* r);
    std::unique_ptr<Action> move_to_hom(Entity* e, float dur, float x, float y);
    void rail_start_reciprocating(Entity* r);
    bool rail_touch_began(Entity* r, float x, float y);
    void rail_touch_moved(Entity* r, float x, float y);
    bool bomb_touch(Entity* b, char phase, float x, float y);
    bool cannon_touch_began(Entity* c, float x, float y);
    float cannon_frame_height(Entity* c) const;
    bool ff_applies_to(Entity* f, Entity* obj) const;
    void ff_begin_collision(Entity* f, Entity* other, b2Contact* c);
    void ff_end_collision(Entity* f, Entity* other);
    void ff_update(Entity* f);
    void ff_cone_entered(Entity* f, Entity* obj);  // newObjectEnteredIntoFanShapedRange:
    void ff_cone_left(Entity* f, Entity* obj);     // anObjectLeftFromFanShapedRange:
    void do_idle_time_animation(Entity* b);
    void show_result_screen();
    void refuse(const std::string& what);

    Entity* create_entity(const EntityInstance& inst, bool scaled = false);
    int32_t decrease_hp(Entity* e);
    void generate_fragment_desc(Entity* self, Entity* bomb, const CollisionResult& cr, FragmentDesc* fd);
    void fill_fragment_desc(Entity* self, Entity* bomb, FragmentDesc* fd);
    void gen_fragments();
    void generate_fragments(const FragmentDesc& fd);
    void remove_fragments();
    void create_boundary(int32_t edge_code);
    void create_physics_object(Entity* e);
    void bomb_begin_collision(Entity* bomb, Entity* other, b2Contact* contact);
    int32_t bomb_collided(Entity* bomb, Entity* other, b2Contact* contact);
    void collided_with_bomb(Entity* self, Entity* bomb, b2Contact* contact, CollisionResult* cr, FragmentDesc* fd);
    void register_to_be_removed(Entity* e) {
        for (Entity* x : to_remove_)
            if (x == e) return;
        to_remove_.push_back(e);
    }
    bool is_registered(Entity* e) const {
        for (Entity* x : to_remove_)
            if (x == e) return true;
        return false;
    }
    void cleanup_entities();
    Entity* bomb() const;

    Device device_;
    LevelFile level_;
    int32_t map_w_px_, map_h_px_;
    std::unique_ptr<b2World> world_;
    std::unique_ptr<class ContactForwarder> listener_;
    std::vector<std::unique_ptr<Entity>> entities_;
    std::vector<Entity*> to_remove_;  // Layer_Game.entities_to_remove: std::set<Entity*> (Q1); ordered at cleanup
    uint64_t next_serial_ = 0;
    std::vector<FragmentDesc> fragments_to_gen_;  // Layer_Game.fragments_to_gen (std::list, FIFO)
    ActionManager actions_;
    char fade_node_ = 0, tiled_map_ = 0, burst_ = 0, result_ui_ = 0;  // node keys
    // priority-0 scheduleUpdate list after Layer_Game's, in scheduling order (Bomb and Cannon init, TeslaCoil
    // activation)
    std::vector<Entity*> update_order_;
    // CCTouchDispatcher targeted delegates (priority 0, kept in registration order and dispatched newest first: Cannon and BOUNCE RailObj at their init,
    // Bomb at its init = spawn) and the delegate that claimed the current touch
    std::vector<Entity*> touch_delegates_;
    Entity* touch_owner_ = nullptr;
    // Layer_Game standard touch delegate: a touch no targeted delegate claimed pans the map (ccTouchesMoved: 0xffb8)
    bool layer_touch_ = false;
    float layer_prev_x_ = 0.0f, layer_prev_y_ = 0.0f;
    // function-static firework accumulators (1.0f per process): Bomb tail 0x14a524, Cannon ignition 0x14a580
    float tail_elapsed_ = 1.0f;
    float ignition_elapsed_ = 1.0f;
    bool link_camera_ = false;  // Layer_Game.linkCameraWithBomb: set by bombLaunched / bombCollided, never cleared
    bool in_action_pass_ = false;  // inside actions_.update (the CCActionManager pass)
    bool in_update_pass_ = false;  // after the action pass of a tick (world step, updates, timers)
    bool layer_paused_ = false;  // -[Layer_Game pause] (onExit): its scheduler and every child's actions
    bool burst_visible_ = false;                      // spr_BombBurst visible
    mutable float last_bomb_x_ = 0.0f, last_bomb_y_ = 0.0f;
    float burst_screen_x_ = 0.0f, burst_screen_y_ = 0.0f;
    float pos_bomb_x_ = 0.0f, pos_bomb_y_ = 0.0f;
    int burst_kind_ = 1;  // 1 boom, 2 shock  // spr_BombBurst position (Layer_Game space)
    std::vector<std::string> sounds_;  // app audio queue (Game::take_sounds)
    std::vector<Firework> fireworks_;  // app firework queue (Game::take_fireworks)
    std::vector<std::pair<float, float>> ripples_;  // app ripple queue (Game::take_ripples)
    std::vector<VisualEvent> events_;  // app visual events (Game::take_events)
    void event(const char* what, const Entity* e) { events_.push_back({what, e ? e->serial : 0, 0.0f, 0.0f, in_update_pass_}); }
    void event_at(const char* what, const Entity* e, float x, float y) { events_.push_back({what, e ? e->serial : 0, x, y, in_update_pass_}); }
    // Interaction marks: off unless enabled; no effect on the simulation. Each mark names what happened, the entity's
    // original class and its .lvl object name. The aim-path hint reads them (a shot that reaches the cat).
    bool marks_on_ = false;
    std::vector<Mark> marks_;
    void mark(const char* what, const Entity* e);
    // Sound calls at the original's call sites (sound_map_20261111; compared by Tools/port/sound_diff.py):
    // "effect <name>" playEffect:, "source <name> <loop> <fade bits>" -[Entity playSound:loop:fadeInDur:],
    // "stop <name> <fade bits> <discard>" -[Entity stopSound:fadeoutDur:discardRunningActions:], "music <file>".
    void sound(const std::string& name) { sounds_.push_back("effect " + name); }
    void sound_source(const std::string& name, bool loop, uint32_t fade_bits) {
        char b[96];
        std::snprintf(b, sizeof b, "source %s %d %08x", name.c_str(), loop ? 1 : 0, fade_bits);
        sounds_.push_back(b);
    }
    void sound_stop(const std::string& name, uint32_t fade_bits, bool discard) {
        char b[96];
        std::snprintf(b, sizeof b, "stop %s %08x %d", name.c_str(), fade_bits, discard ? 1 : 0);
        sounds_.push_back(b);
    }
    float map_x_ = 0.0f, map_y_ = 0.0f;               // tiled map (tag 4) position, points
    bool map_present_ = false;
    int32_t game_state_ = 0;
    int32_t remain_count_ = 0;
    int32_t eaten_count_ = 0;
    std::function<int32_t(int32_t, float)> level_cleared_;
    int32_t result_top3_ = -1;
    float time_elapsed_ = 0.0f;
    std::string fatal_;
    AppleRand rand_;
    uint64_t log_tick_ = 0;  // the tick a mark records (0 unless a harness sets the clock)
    bool rebase_capture_ = false;
    uint64_t rebase_count_ = 0;
    std::shared_ptr<const Rebase> last_rebase_, rebase_pending_;
    std::shared_ptr<const Rebase> take_rebase();
    bool apply_rebase(const Rebase& r);
    int32_t draw_rand(uint32_t site);  // rand() at the original call site `site` (return address)
};

}  // namespace hom
