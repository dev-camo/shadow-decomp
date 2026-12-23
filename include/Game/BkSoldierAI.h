#ifndef GAME_BKSOLDIERAI_H
#define GAME_BKSOLDIERAI_H

#include "Game/SoldierCommonAI.h"
#include "layout_check.h"

class BkSoldierBase;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x3C and 0x44 and the destructor. */
class BkSoldierAI : public SoldierCommonAI {
  public:
    virtual ~BkSoldierAI() {}
    virtual void fn_8019D428();
    virtual void fn_8019D278();

    /* Enters the ChaseTarget state when field_0x80->field_0x278 is 0 or 1, the AttackVacuum
     * state when it is 6 and the Attack state otherwise. */
    void fn_801801AC();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (0x801806C0) and then loads and dereferences it without a
     * null test (0x801806F8-0x80180700). Its only caller, fn_8018C9FC, constructs the enemy part
     * first (0x8018CA58) and then this part in base mode (0x8018CA64). */
    BkSoldierAI();

  public:
    // Set when fn_8019D428 first enters the AppearHome state (field_0x80->field_0x274 4 or 5), and
    // by the Update of the WarpAppear state, which no code enters.
    /* 0x7C */ bool field_0x7C;
    // Set by the NearAttack state's Update when it repeats the attack; cleared by the next Update
    // and by Exit.
    /* 0x7D */ bool field_0x7D;
    // The constructor stores a dynamic_cast of the enemy's display component to BkSoldierBase here.
    /* 0x80 */ BkSoldierBase *field_0x80;
};
CHECK_SIZEOF(BkSoldierAI, 0x88);

#endif
