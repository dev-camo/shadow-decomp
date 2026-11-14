#ifndef GAME_TENEMYAISTATE_H
#define GAME_TENEMYAISTATE_H

#include "layout_check.h"

class EnemyBaseAI;

/* Original RTTI name: the base of the enemy AI states. The slot names are inferred from their
 * callers: Unk8019F944::fn_8019F944 (EnemyBaseAI.h) calls slots 0x0C and 0x18 of the state it
 * replaces and slots 0x0C and 0x10 of the new one, and EnemyBaseAI's slot 0x0C override
 * (0x8019E710, USA) calls slots 0x0C and 0x14 of the current state, when one is stored. Slot 0x0C
 * receives the AI. */
class TEnemyAIState {
  public:
    virtual ~TEnemyAIState() {}
    virtual void SetOwner(EnemyBaseAI *ai) = 0; // 0x0C
    virtual void Enter() = 0;                   // 0x10
    virtual void Update() = 0;                  // 0x14
    virtual void Exit() = 0;                    // 0x18
    // 0x1C; the states in EggPawnAI.cpp, EnemyBaseAI.h and EnemyWalkerAI.h keep this
    // implementation. The DOL keeps one copy (0x8017EDDC, USA), which their vtables list.
    virtual const char *fn_8017EDDC() {
        return "none";
    }
};
CHECK_SIZEOF(TEnemyAIState, 0x4);

#endif
