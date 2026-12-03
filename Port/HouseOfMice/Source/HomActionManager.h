// HomActionManager: Axmol's ActionManager with cocos2d 1.0's pass order (B27, review 2026-12-01, scene-graph trace).
// cocos2d 1.0's CCActionManager keeps its targets in a uthash list in insertion order and walks it with hh.next, so a target
// that gets its first action during the pass (an action callback running another node's action) is appended and stepped in
// the same pass. Axmol keeps them in a std::unordered_map: the visit order is the hash order, a target added during the pass
// may or may not be visited, and the insertion can rehash under the loop's iterator. This manager visits targets in
// first-added order, by index, so targets added during the pass are visited in it, each target at most once per pass, and
// it looks a target up again after stepping it (the step may have inserted others). The per-target step is Axmol's own
// ActionManager::update body. Installed for every run (AppDelegate), as part of the engine's semantics.
// A target that loses its entry (stopAllActions on a target other than the one being stepped deletes it, in both engines)
// and gets an action again is a new entry at the tail: cocos2d 1.0 steps it again in the same pass, even when its old entry
// was already stepped (review 2026-12-01: after the laugh, callback_BeginStateMachine stops spr_Body and starts its
// breathing loop, which the original shows at its first frame that tick; a per-node "visited" set skipped it).
#pragma once

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "axmol.h"

class HomActionManager : public ax::ActionManager
{
public:
    void addAction(ax::Action* action, ax::Node* target, bool paused) override
    {
        const bool isNew = target && _targets.find(target) == _targets.end();
        if (isNew)
        {
            std::replace(_order.begin(), _order.end(), target, static_cast<ax::Node*>(nullptr));  // its old entry is gone
            _order.push_back(target);
        }
        ax::ActionManager::addAction(action, target, paused);
    }

    // Play mode (2026-12-01, the two-clocks audit): while a level is on screen the pass runs once per game tick with the
    // tick's dt (PlayScene::update -> tickPass), as in scripted runs and on the 60 Hz iPad, and the Scheduler's per-frame
    // call does nothing; the DrawSmoother draws between ticks. Elsewhere (menus, transitions) the pass runs per frame.
    bool tickDriven = false;
    void tickPass(float dt)
    {
        _tickScope = true;
        update(dt);
        _tickScope = false;
    }
    // a tick's own work (the Presenter's zero-time step) also counts as inside the tick
    struct TickScope
    {
        HomActionManager* m;
        bool was;
        explicit TickScope(HomActionManager* a) : m(a), was(a ? a->_tickScope : false) { if (m) m->_tickScope = true; }
        ~TickScope() { if (m) m->_tickScope = was; }
    };

    void update(float dt) override
    {
        if (tickDriven && !_tickScope) return;  // the Scheduler's per-frame call while ticks drive the pass
        _inPass = true;
        for (size_t i = 0; i < _order.size(); ++i)  // size re-read: targets appended during the pass are visited in it
        {
            ax::Node* t = _order[i];
            _passIndex   = i;
            if (!t) continue;                    // an entry deleted and appended again
            auto it = _targets.find(t);
            if (it == _targets.end()) continue;  // gone (removed without a new action)
            _currentTarget         = &it->second;
            _currentTargetSalvaged = false;
            if (!_currentTarget->paused)
            {
                for (_currentTarget->actionIndex = 0; _currentTarget->actionIndex < _currentTarget->actions.size();
                     _currentTarget->actionIndex++)
                {
                    _currentTarget->currentAction = _currentTarget->actions.at(_currentTarget->actionIndex);
                    if (!_currentTarget->currentAction) continue;
                    _currentTarget->currentActionSalvaged = false;
                    _currentTarget->currentAction->step(dt);
                    if (_currentTarget->currentActionSalvaged)
                        _currentTarget->currentAction->release();
                    else if (_currentTarget->currentAction->isDone())
                    {
                        _currentTarget->currentAction->stop();
                        ax::Action* action            = _currentTarget->currentAction;
                        _currentTarget->currentAction = nullptr;
                        removeAction(action);
                    }
                    _currentTarget->currentAction = nullptr;
                }
            }
            it = _targets.find(t);  // the step may have inserted targets (rehash): look it up again
            if (it != _targets.end() &&
                ((_currentTargetSalvaged && it->second.actions.empty()) || it->first->getReferenceCount() == 1))
                eraseTargetActionHandle(it);
        }
        _currentTarget = nullptr;
        _inPass        = false;
        // drop deleted entries and targets that are gone, keeping entry order (a target gone and back is one entry, at the
        // tail: addAction nulls the old entry before appending, so no target appears twice)
        _order.erase(std::remove_if(_order.begin(), _order.end(),
                                    [&](ax::Node* t) { return !t || _targets.find(t) == _targets.end(); }),
                     _order.end());
    }

private:
    std::vector<ax::Node*> _order;  // targets in the order they got their first action
    bool _inPass      = false;
    bool _tickScope   = false;
    size_t _passIndex = 0;
};
