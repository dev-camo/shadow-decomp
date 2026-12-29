#ifndef GAME_FLYERCOMMONAI_H
#define GAME_FLYERCOMMONAI_H

#include "Game/EnemyBaseAI.h"
#include "Game/TEnemyAIState.h"
#include "Game/Geometry.h"
#include "layout_check.h"

class FlyerCommonBase;

/* Original RTTI name. OnDefeat plays the death effect and requests removal directly. */
class FlyerCommonAI : public EnemyBaseAI {
  public:
    virtual ~FlyerCommonAI() {}
    virtual void OnDefeat();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x80183FEC) and then loads and dereferences it without a
     * null test (0x8018401C-0x80184020). Its callers, fn_801816EC and the BkWingSmallAI and
     * GunBeetleAI constructors, call it in base mode (0x80181720, 0x80182390 and 0x80184668). */
    FlyerCommonAI();

  public:
    // The constructor (0x80183FC4) stores a dynamic_cast to FlyerCommonBase, 1 and 0.0f here.
    /* 0x74 */ FlyerCommonBase *field_0x74;
    /* The floating state's swing: the offset and its direction flag (1 adds each step, 0
     * subtracts it). The state stores the stepped offset and then compares it with field_0x74's
     * field_0x2DC (USA 0x80183CBC and 0x80183CE8), so the offset can overshoot that width; once it
     * crosses plus or minus the width, the flag reverses the following steps. */
    /* 0x78 */ unsigned char field_0x78;
    /* 0x7C */ float field_0x7C;
    /* Cleared by the floating state's Enter (Vector3::Clear). */
    /* 0x80 */ Vector3 field_0x80;

  private:
    // Copying is disabled for the same reason as in EnemyBaseAI.
    FlyerCommonAI(const FlyerCommonAI &);
    FlyerCommonAI &operator=(const FlyerCommonAI &);
};
CHECK_OFFSETOF(FlyerCommonAI, field_0x78, 0x78);
CHECK_OFFSETOF(FlyerCommonAI, field_0x7C, 0x7C);
CHECK_OFFSETOF(FlyerCommonAI, field_0x80, 0x80);
CHECK_SIZEOF(FlyerCommonAI, 0x90);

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
