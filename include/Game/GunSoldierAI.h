#ifndef GAME_GUNSOLDIERAI_H
#define GAME_GUNSOLDIERAI_H

#include "Game/SoldierCommonAI.h"
#include "layout_check.h"

namespace GunSoldier {

class GunSoldierBase;

/* Original RTTI name. Replaces EnemyBaseAI's slots 0x38, 0x3C, 0x44, 0x58 and 0x60 and the
 * destructor. */
class GunSoldierAI : public SoldierCommonAI {
  public:
    virtual ~GunSoldierAI() {}
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019D278();
    virtual void fn_8019CCB4();
    virtual void fn_8019CB4C();

    /* Enters the ChaseTarget state when field_0x7C->field_0x278 is 0 or 1 and the Attack state
     * otherwise. */
    void fn_80187DEC();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (0x8018835C) and then loads and dereferences it without a
     * null test (0x80188388-0x80188390). Its only caller, fn_80196DB0, constructs the enemy part
     * first (0x80196E0C) and then this part in base mode (0x80196E18). */
    GunSoldierAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to GunSoldierBase
    // here.
    /* 0x7C */ GunSoldierBase *field_0x7C;
};
CHECK_SIZEOF(GunSoldierAI, 0x84);

} // namespace GunSoldier

#endif
