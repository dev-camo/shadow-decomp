#ifndef GAME_ENEMY_AI_SOLDIERCOMMONAI_H
#define GAME_ENEMY_AI_SOLDIERCOMMONAI_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "Game/Enemy/AI/EnemyAIState.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

class SoldierCommonBase;

/* Original RTTI name: the base of BkSoldierAI and GunSoldier::GunSoldierAI, whose constructors
 * (0x80180698 and 0x80188334, USA) call this one. It replaces only the destructor; the BkSoldierAI
 * file keeps its vtable (0x8052DC38) and destructor (0x8017EE3C). */
class SoldierCommonAI : public EnemyBaseAI {
  public:
    virtual ~SoldierCommonAI() {}

    // Forward (-Z) rotated by the home yaw, used when turning at a wait point.
    Vector3 GetHomeDirection();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (0x80189378) and then loads and dereferences it without a
     * null test (0x801893A4-0x801893AC). Its callers, the BkSoldierAI and GunSoldier::GunSoldierAI
     * constructors, call it in base mode (0x801806CC and 0x80188368). */
    SoldierCommonAI();

  public:
    // Unclassified storage; no accesses are identified here.
    /* 0x74 */ unsigned char field_0x74[0x4];
    // The constructor (0x80189350) stores a dynamic_cast of the enemy's display component to
    // SoldierCommonBase here.
    /* 0x78 */ SoldierCommonBase *m_soldier;

  private:
    // Copying is disabled for the same reason as in EnemyBaseAI.
    SoldierCommonAI(const SoldierCommonAI &);
    SoldierCommonAI &operator=(const SoldierCommonAI &);
};
CHECK_SIZEOF_GC(SoldierCommonAI, 0x80);

/* Original RTTI names: the two waiting states that the soldier AI classes share. Each has one
 * instance, constructed on first use by its accessor (name inferred); the constructors and slots
 * 0x0C-0x18 are defined in the SoldierCommonAI file. Declared in the order of their instance
 * statics in the BkSoldierAI file's .sbss (USA guards 0x805EF450 Standing, 0x805EF45C Moving). */
class EnemyAIState_SoldierCommonAI_WaitAction_Standing : public TEnemyAIState {
  public:
    EnemyAIState_SoldierCommonAI_WaitAction_Standing();
    virtual ~EnemyAIState_SoldierCommonAI_WaitAction_Standing() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_SoldierCommonAI_WaitAction_Standing *Instance() {
        static EnemyAIState_SoldierCommonAI_WaitAction_Standing instance;
        return &instance;
    }

    /* 0x4 */ SoldierCommonAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_SoldierCommonAI_WaitAction_Standing, 0x8);

class EnemyAIState_SoldierCommonAI_WaitAction_Moving : public TEnemyAIState {
  public:
    EnemyAIState_SoldierCommonAI_WaitAction_Moving();
    virtual ~EnemyAIState_SoldierCommonAI_WaitAction_Moving() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_SoldierCommonAI_WaitAction_Moving *Instance() {
        static EnemyAIState_SoldierCommonAI_WaitAction_Moving instance;
        return &instance;
    }

    /* 0x4 */ SoldierCommonAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_SoldierCommonAI_WaitAction_Moving, 0x8);

#endif
