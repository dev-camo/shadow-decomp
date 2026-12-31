#ifndef GAME_ENEMY_AI_TENEMYAISTATE_H
#define GAME_ENEMY_AI_TENEMYAISTATE_H

#include "layout_check.h"

class EnemyBaseAI;

/* The base of the enemy AI states. The class name comes from RTTI. Method names are inferred.
 * EnemyAIStateMachine::ChangeState calls SetOwner before Exit on the old state and before Enter on
 * the new one. EnemyBaseAI::UpdateCtrl (USA (GUPE8P) 0x8019E710) calls SetOwner before Update on
 * the current state, if any. */
class TEnemyAIState {
  public:
    virtual ~TEnemyAIState() {}
    virtual void SetOwner(EnemyBaseAI *ai) = 0; // 0x0C
    virtual void Enter() = 0;                   // 0x10
    virtual void Update() = 0;                  // 0x14
    virtual void Exit() = 0;                    // 0x18
    // 0x1C. All 84 states use this default (USA (GUPE8P) 0x8017EDDC).
    virtual const char *GetName() {
        return "none";
    }
};
CHECK_SIZEOF(TEnemyAIState, 0x4);

#endif
