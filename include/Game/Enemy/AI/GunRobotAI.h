#ifndef GAME_ENEMY_AI_GUNROBOTAI_H
#define GAME_ENEMY_AI_GUNROBOTAI_H

#include "Game/Enemy/AI/EnemyWalkerAI.h"
#include "layout_check.h"

class GunRobot;

/* Original RTTI name. The robot shares the walker's waiting states but has its own
 * WeaponAttack and requests removal on defeat. */
class GunRobotAI : public EnemyWalkerAI {
  public:
    virtual ~GunRobotAI();
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnCaution();
    virtual void OnAttack();
    virtual void OnDefeat();

  protected:
    /* Requires the enemy to be bound already, like EnemyWalkerAI's: constructed as the most-derived
     * class it zeroes the virtual EnemyReferer's pointer (0x80186670), then loads it (0x801866A0)
     * and dereferences it without a null test (0x801866A4). The composite constructor 0x80195224 constructs its enemy part first
     * (0x80195280) and then this part in base mode (0x8019528C). */
    GunRobotAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to GunRobot here.
    /* 0x7C */ GunRobot *m_robot;
};
CHECK_SIZEOF_GC(GunRobotAI, 0x84);

#endif
