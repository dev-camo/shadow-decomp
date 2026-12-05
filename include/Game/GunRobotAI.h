#ifndef GAME_GUNROBOTAI_H
#define GAME_GUNROBOTAI_H

#include "Game/EnemyWalkerAI.h"
#include "layout_check.h"

class GunRobot;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x38, 0x3C, 0x44, 0x48 and 0x58 and the
 * destructor. */
class GunRobotAI : public EnemyWalkerAI {
  public:
    virtual ~GunRobotAI();
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019D278();
    virtual void fn_8019D1C8();
    virtual void fn_8019CCB4();

  protected:
    /* Requires the enemy to be bound already, like EnemyWalkerAI's: constructed as the most-derived
     * class it zeroes the virtual EnemyReferer's pointer (0x80186670), then loads it (0x801866A0)
     * and dereferences it without a null test (0x801866A4). The composite constructor 0x80195224 constructs its enemy part first
     * (0x80195280) and then this part in base mode (0x8019528C). */
    GunRobotAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to GunRobot here.
    /* 0x7C */ GunRobot *field_0x7C;
};
CHECK_SIZEOF(GunRobotAI, 0x84);

#endif
