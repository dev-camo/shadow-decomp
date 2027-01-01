#ifndef GAME_ENEMY_AI_FLYERCOMMONAI_H
#define GAME_ENEMY_AI_FLYERCOMMONAI_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "Game/Enemy/AI/EnemyAIState.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

class FlyerCommonBase;

/* Original RTTI name. The AI of an enemy that floats at its place or follows a path. OnDefeat plays
 * the death effect and requests removal directly. The names of the members are inferred. */
class FlyerCommonAI : public EnemyBaseAI {
  public:
    virtual ~FlyerCommonAI() {}
    virtual void OnDefeat();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x80183FEC) and then loads and dereferences it without a
     * null test (0x8018401C-0x80184020). Its callers, the constructors of BkWingLargeAI,
     * BkWingSmallAI and GunBeetleAI, call it in base mode (0x80181720, 0x80182390 and
     * 0x80184668). */
    FlyerCommonAI();

  public:
    /* 0x74 */ FlyerCommonBase *m_flyer; /* the enemy's display component */
    /* The floating state's swing: the offset, and whether the steps are added to it or taken off
     * it. The state stores the stepped offset and then compares it with m_flyer's m_floatWidth (USA
     * 0x80183CBC and 0x80183CE8), so the offset can overshoot that width; once it crosses plus or
     * minus the width, the following steps go the other way. */
    /* 0x78 */ bool m_swingIncreasing;
    /* 0x7C */ float m_swing;
    /* 0x80 */ Vector3 field_0x80; /* cleared by the floating state's Enter; nothing reads it */

  private:
    // Copying is disabled for the same reason as in EnemyBaseAI.
    FlyerCommonAI(const FlyerCommonAI &);
    FlyerCommonAI &operator=(const FlyerCommonAI &);
};
CHECK_OFFSETOF_GC(FlyerCommonAI, m_swingIncreasing, 0x78);
CHECK_OFFSETOF_GC(FlyerCommonAI, m_swing, 0x7C);
CHECK_OFFSETOF_GC(FlyerCommonAI, field_0x80, 0x80);
CHECK_SIZEOF_GC(FlyerCommonAI, 0x90);

/* Original RTTI names: the two states that the flying enemies' AI classes share. Each has one
 * instance, constructed on first use by its accessor (name inferred). */
class EnemyAIState_FlyerCommonAI_WaitFloating : public TEnemyAIState {
  public:
    EnemyAIState_FlyerCommonAI_WaitFloating();
    virtual ~EnemyAIState_FlyerCommonAI_WaitFloating() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_FlyerCommonAI_WaitFloating *Instance() {
        static EnemyAIState_FlyerCommonAI_WaitFloating instance;
        return &instance;
    }

    /* 0x4 */ FlyerCommonAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_FlyerCommonAI_WaitFloating, 0x8);

class EnemyAIState_FlyerCommonAI_MoveOnPath : public TEnemyAIState {
  public:
    EnemyAIState_FlyerCommonAI_MoveOnPath();
    virtual ~EnemyAIState_FlyerCommonAI_MoveOnPath() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_FlyerCommonAI_MoveOnPath *Instance() {
        static EnemyAIState_FlyerCommonAI_MoveOnPath instance;
        return &instance;
    }

    /* 0x4 */ FlyerCommonAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_FlyerCommonAI_MoveOnPath, 0x8);

#endif
