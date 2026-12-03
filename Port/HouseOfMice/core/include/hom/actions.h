// House of Mice port: the timing part of cocos2d-iphone 1.0.0 actions (C028).
// Only what decides *when* things happen is modelled: CCActionInterval stepping (first step sets
// elapsed 0, later steps add dt), CCSequence (split, last_, nested left to right as `actions:`
// builds it), instant callbacks that run in startWithTarget: (CCCallFunc/N/ND), and the
// CCActionManager pass that re-reads its target and action arrays while iterating, so actions
// added during a pass are stepped in the same pass. What an interval action does to a node
// (fade, move, animate) is rendering and lives in the Axmol app, keyed by the same tags.
// Sources: Vendor/cocos2d-iphone/1.0.0_135b525336/cocos2d/CCActionInterval.m, CCActionInstant.m,
// CCActionManager.m.
#pragma once
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace hom {

// Presentation read-out (visual only): the interval action a node is currently showing and how far it is
// (the t its last update: received), e.g. {"effect_bomb_boom", 0.4}. The app maps names to frames.
struct ActiveAction {
    std::string what;
    float t = 0.0f;
    float duration = 0.0f;  // seconds (an app visual may depend on it: CCBlink's count is set from it)
};

class Action {
public:
    virtual ~Action() = default;
    float duration() const { return duration_; }
    virtual void start() {}
    virtual void stop() {}
    virtual void update(float t) = 0;
    virtual void step(float dt) = 0;
    virtual bool is_done() const = 0;
    virtual void collect(std::vector<ActiveAction>*) const {}

protected:
    float duration_ = 0.0f;
};

// CCActionInterval (CCDelayTime, CCFadeIn/Out, CCMoveTo, CCAnimate, CCEaseInOut around one of those).
// `what` names the visual for the app. on_start / on_update carry the effect where it is game state
// (the map position a touch is tested against); purely visual ones leave them empty.
class IntervalAction : public Action {
public:
    IntervalAction(float d, std::string what, std::function<void()> on_start = {},
                   std::function<void(float)> on_update = {});
    void start() override;
    void update(float t) override {
        last_t_ = t;
        if (on_update_) on_update_(t);
    }
    void collect(std::vector<ActiveAction>* out) const override { out->push_back({what_, last_t_, duration_}); }
    void step(float dt) override;
    bool is_done() const override { return elapsed_ >= duration_; }
    const std::string& what() const { return what_; }
    float elapsed() const { return elapsed_; }

protected:
    float elapsed_ = 0.0f;
    float last_t_ = 0.0f;
    bool first_tick_ = true;
    std::string what_;
    std::function<void()> on_start_;
    std::function<void(float)> on_update_;
};

// CCCallFunc / CCCallFuncN / CCCallFuncND: CCActionInstant (duration 0, isDone YES); the call
// happens in startWithTarget:.
class CallAction : public Action {
public:
    explicit CallAction(std::function<void()> fn) : fn_(std::move(fn)) {}
    void start() override { fn_(); }
    void update(float) override {}
    void step(float) override { update(1.0f); }
    bool is_done() const override { return true; }

private:
    std::function<void()> fn_;
};

class Sequence : public IntervalAction {
public:
    Sequence(std::unique_ptr<Action> one, std::unique_ptr<Action> two);
    void start() override;
    void stop() override;
    void update(float t) override;
    void collect(std::vector<ActiveAction>* out) const override {
        if (last_ >= 0) a_[last_]->collect(out);
    }

private:
    std::unique_ptr<Action> a_[2];
    float split_ = 0.0f;
    int last_ = -1;
};

// CCRepeatForever (CCAction.m): step the inner action; when it is done, startWithTarget: it again and step it
// by dt + duration - elapsed (the inner first tick then sets elapsed 0). Never done.
class RepeatForever : public Action {
public:
    explicit RepeatForever(std::unique_ptr<Action> inner) : inner_(std::move(inner)) {}
    void start() override { inner_->start(); }
    void stop() override { inner_->stop(); }
    void update(float) override {}
    void step(float dt) override;
    bool is_done() const override { return false; }
    void collect(std::vector<ActiveAction>* out) const override { inner_->collect(out); }

private:
    std::unique_ptr<Action> inner_;
};

// +[CCSequence actions:...]: left-nested pairs.
std::unique_ptr<Action> sequence(std::vector<std::unique_ptr<Action>> actions);

class ActionManager {
public:
    // Node-side runAction:. A target is a node identity (any stable key). New targets go to the end
    // of the list (uthash insertion order), paused if the node is not running yet.
    void run(const void* target, std::unique_ptr<Action> a, bool paused = false);
    void resume(const void* target);
    void stop_all(const void* target);  // stopAllActions (the running action is salvaged)
    void pause_all_except(const void* keep);  // a layer's onExit: every node's actions paused
    void resume_all();                        // the layer's onEnter after a pause
    void update(float dt);              // -[CCActionManager update:]
    bool empty() const;
    // presentation read-out: the running actions of one node (visual only)
    void active(const void* target, std::vector<ActiveAction>* out) const;
    // -[CCNode numberOfRunningActions] for one node
    size_t running(const void* target) const;
    // the nodes with actions (port addition: the aim-path hint's rebase checks that only the level fade runs)
    size_t target_count() const { return targets_.size(); }
    bool has_target(const void* target) const;

private:
    struct Target {
        const void* key;
        bool paused;
        std::vector<std::unique_ptr<Action>> actions;
        size_t index = 0;
        bool current_salvaged = false;
        std::vector<std::unique_ptr<Action>> salvaged;
    };
    Target* find(const void* key);
    std::vector<std::unique_ptr<Target>> targets_;
    Target* current_ = nullptr;
};

}  // namespace hom
