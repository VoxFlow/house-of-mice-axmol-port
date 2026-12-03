#include "hom/actions.h"

#include <cfloat>

namespace hom {

IntervalAction::IntervalAction(float d, std::string what, std::function<void()> on_start,
                               std::function<void(float)> on_update)
    : what_(std::move(what)), on_start_(std::move(on_start)), on_update_(std::move(on_update)) {
    duration_ = d;
    if (duration_ == 0.0f) duration_ = FLT_EPSILON;  // CCActionInterval initWithDuration:
}

void IntervalAction::start() {
    elapsed_ = 0.0f;
    first_tick_ = true;
    if (on_start_) on_start_();
}

void IntervalAction::step(float dt) {
    if (first_tick_) {
        first_tick_ = false;
        elapsed_ = 0.0f;
    } else {
        elapsed_ += dt;
    }
    const float r = elapsed_ / duration_;
    update(r < 1.0f ? r : 1.0f);  // MIN(1, elapsed_/duration_)
}

Sequence::Sequence(std::unique_ptr<Action> one, std::unique_ptr<Action> two)
    : IntervalAction(one->duration() + two->duration(), "sequence") {
    a_[0] = std::move(one);
    a_[1] = std::move(two);
}

void Sequence::start() {
    IntervalAction::start();
    split_ = a_[0]->duration() / duration_;
    last_ = -1;
}

void Sequence::stop() {
    a_[0]->stop();
    a_[1]->stop();
}

void Sequence::update(float t) {
    int found;
    float new_t;
    if (t >= split_) {
        found = 1;
        new_t = (split_ == 1.0f) ? 1.0f : (t - split_) / (1.0f - split_);
    } else {
        found = 0;
        new_t = (split_ != 0.0f) ? t / split_ : 1.0f;
    }
    if (last_ == -1 && found == 1) {
        a_[0]->start();
        a_[0]->update(1.0f);
        a_[0]->stop();
    }
    if (last_ != found) {
        if (last_ != -1) {
            a_[last_]->update(1.0f);
            a_[last_]->stop();
        }
        a_[found]->start();
    }
    a_[found]->update(new_t);
    last_ = found;
}

size_t ActionManager::running(const void* target) const {
    for (const auto& t : targets_)
        if (t->key == target) {
            size_t n = 0;
            for (const auto& a : t->actions)
                if (a) ++n;
            return n;
        }
    return 0;
}

void ActionManager::active(const void* target, std::vector<ActiveAction>* out) const {
    for (const auto& t : targets_)
        if (t->key == target)
            for (const auto& a : t->actions)
                if (a) a->collect(out);
}

void RepeatForever::step(float dt) {
    inner_->step(dt);
    if (inner_->is_done()) {
        const auto* ia = dynamic_cast<const IntervalAction*>(inner_.get());
        const float diff = dt + inner_->duration() - (ia ? ia->elapsed() : 0.0f);
        inner_->start();
        inner_->step(diff);
    }
}

std::unique_ptr<Action> sequence(std::vector<std::unique_ptr<Action>> actions) {
    std::unique_ptr<Action> prev = std::move(actions.at(0));
    for (size_t i = 1; i < actions.size(); ++i) prev = std::make_unique<Sequence>(std::move(prev), std::move(actions[i]));
    return prev;
}

ActionManager::Target* ActionManager::find(const void* key) {
    for (auto& t : targets_)
        if (t->key == key) return t.get();
    return nullptr;
}

bool ActionManager::has_target(const void* target) const {
    for (const auto& t : targets_)
        if (t->key == target) return true;
    return false;
}

void ActionManager::run(const void* target, std::unique_ptr<Action> a, bool paused) {
    Target* t = find(target);
    if (!t) {
        targets_.push_back(std::make_unique<Target>(Target{target, paused, {}}));
        t = targets_.back().get();
    }
    a->start();  // addAction:target:paused: -> startWithTarget:
    t->actions.push_back(std::move(a));
}

void ActionManager::resume(const void* target) {
    if (Target* t = find(target)) t->paused = false;
}

void ActionManager::stop_all(const void* target) {
    Target* t = find(target);
    if (!t) return;
    for (size_t i = 0; i < t->actions.size(); ++i) {
        if (t == current_ && i == t->index) {
            t->current_salvaged = true;  // keep the stepping action alive until its step returns
            t->salvaged.push_back(std::move(t->actions[i]));
        }
    }
    t->actions.clear();
    if (t == current_) {
        t->index = 0;
        return;
    }
    // removeAllActionsFromTarget: a target that is not the current one loses its hash element at once, so a later
    // runAction on the same node appends a new element at the tail (cocos2d 1.0.0 CCActionManager.m)
    for (size_t i = 0; i < targets_.size(); ++i)
        if (targets_[i].get() == t) {
            targets_.erase(targets_.begin() + static_cast<long>(i));
            break;
        }
}

void ActionManager::resume_all() {
    for (auto& t : targets_) t->paused = false;
}

void ActionManager::pause_all_except(const void* keep) {
    for (auto& t : targets_)
        if (t->key != keep) t->paused = true;
}

void ActionManager::update(float dt) {
    // Index loops re-read the sizes: targets/actions added during the pass are stepped in it. Targets deleted during the
    // pass (stop_all on another node) shift the list, so the position is re-found from the current target each time.
    for (size_t ti = 0; ti < targets_.size(); ++ti) {
        Target* t = targets_[ti].get();
        current_ = t;
        struct Refind {
            ActionManager* m;
            size_t* ti;
            ~Refind() {
                for (size_t i = 0; i < m->targets_.size(); ++i)
                    if (m->targets_[i].get() == m->current_) {
                        *ti = i;
                        return;
                    }
            }
        } refind{this, &ti};
        if (t->paused) continue;
        for (t->index = 0; t->index < t->actions.size(); ++t->index) {
            t->current_salvaged = false;
            Action* a = t->actions[t->index].get();
            a->step(dt);
            if (t->current_salvaged) {
                t->salvaged.clear();
                if (t->actions.empty()) break;
            } else if (a->is_done()) {
                a->stop();
                t->actions.erase(t->actions.begin() + static_cast<long>(t->index));
                --t->index;  // removeActionAtIndex: adjusts actionIndex
            }
        }
    }
    current_ = nullptr;
    for (size_t ti = 0; ti < targets_.size();) {  // deleteHashElement for empty targets
        if (targets_[ti]->actions.empty()) targets_.erase(targets_.begin() + static_cast<long>(ti));
        else ++ti;
    }
}

bool ActionManager::empty() const { return targets_.empty(); }

}  // namespace hom
