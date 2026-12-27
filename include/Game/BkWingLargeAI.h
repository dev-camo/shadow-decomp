#ifndef GAME_BKWINGLARGEAI_H
#define GAME_BKWINGLARGEAI_H

#include "Game/FlyerCommonAI.h"
#include "layout_check.h"

class BkWingLargeBase;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x28, 0x3C, 0x44 and 0x58, which FlyerCommonAI
 * inherits or replaces, and the destructor. */
class BkWingLargeAI : public FlyerCommonAI {
  public:
    virtual ~BkWingLargeAI() {}
    virtual void fn_8019DC9C(CharCommand &command);
    virtual void fn_8019D428();
    virtual void fn_8019D278();
    virtual void fn_8019CCB4();

    /* DeadToAirWing calls this when the death motion ends. Give the AirWing or
     * AirBolt the enemy's pose and the set owner's range with margin, or 500 units
     * without an owner. Request the sound and effect only if creation succeeds.
     * The method name is inferred. */
    void CreateVehicle();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x80181714), then loads it (0x80181744) and dereferences
     * it without a null test (0x80181748). The EnemyTemplate<BkWingLargeBase, BkWingLargeAI>
     * composite (0x8018FF70) constructs its enemy part first (0x8018FFCC) and then this part in
     * base mode (0x8018FFD8). */
    BkWingLargeAI();

  public:
    /* The display component holds the wing's placement data (member name inferred). */
    /* 0x8C */ BkWingLargeBase *m_wing;

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (EnemyBaseAI's constructor passes it to fn_8019F16C at 0x8019EE7C-0x8019EE8C, which stores
    // it at 0x8019F180).
    BkWingLargeAI(const BkWingLargeAI &);
    BkWingLargeAI &operator=(const BkWingLargeAI &);
};
CHECK_SIZEOF(BkWingLargeAI, 0x94);

#endif
