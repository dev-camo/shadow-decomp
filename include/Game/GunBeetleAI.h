#ifndef GAME_GUNBEETLEAI_H
#define GAME_GUNBEETLEAI_H

#include "Game/FlyerCommonAI.h"
#include "layout_check.h"

class GunBeetleBase;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x3C and 0x44, which FlyerCommonAI inherits, and
 * the destructor. */
class GunBeetleAI : public FlyerCommonAI {
  public:
    virtual ~GunBeetleAI() {}
    virtual void fn_8019D428();
    virtual void fn_8019D278();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (0x8018465C) and then loads it without a null test. The
     * EnemyTemplate<GunBeetleBase, GunBeetleAI> composite (0x80193D00) constructs its enemy part
     * first (0x80193D5C) and then this part in base mode (0x80193D68). */
    GunBeetleAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to GunBeetleBase
    // here.
    /* 0x8C */ GunBeetleBase *field_0x8C;

  private:
    // Copying is disabled for the same reason as in EnemyBaseAI.
    GunBeetleAI(const GunBeetleAI &);
    GunBeetleAI &operator=(const GunBeetleAI &);
};
CHECK_SIZEOF(GunBeetleAI, 0x94);

#endif
