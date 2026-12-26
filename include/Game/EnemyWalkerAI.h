#ifndef GAME_ENEMYWALKERAI_H
#define GAME_ENEMYWALKERAI_H

#include "Game/EnemyBaseAI.h"
#include "Game/TEnemyAIState.h"
#include "Game/WaitActTypes.h"
#include "layout_check.h"

class EnemyWalker;

/* Original RTTI name. Replaces EnemyBaseAI slot 0x44 and the destructor. */
class EnemyWalkerAI : public EnemyBaseAI {
  public:
    virtual ~EnemyWalkerAI();
    virtual void fn_8019D278();

  protected:
    /* The original (0x8019A5E0) stores at 0x74 a dynamic_cast of the enemy's display component
     * (m_display) to EnemyWalker, loading the enemy pointer without a null test. Constructed as the
     * most-derived class, it first zeroes the virtual EnemyReferer's pointer (0x8019A5FC), so only
     * a derived class that has already bound the enemy may construct it (protected). */
    EnemyWalkerAI();

  public:
    /* 0x74 */ EnemyWalker *m_walker;
    // Moving chooses a wait point (0 to 2) or a random destination (3). EggPawn and
    // GunRobot can enter Standing directly. Neither the original constructor nor
    // Standing::Enter sets the index.
    /* 0x78 */ WaitActPointIndex m_waitPointIndex;

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (EnemyBaseAI's constructor passes it to fn_8019F16C at 0x8019EE7C-0x8019EE8C, which stores
    // it at 0x8019F180).
    EnemyWalkerAI(const EnemyWalkerAI &);
    EnemyWalkerAI &operator=(const EnemyWalkerAI &);
};
CHECK_OFFSETOF(EnemyWalkerAI, m_walker, 0x74);
CHECK_OFFSETOF(EnemyWalkerAI, m_waitPointIndex, 0x78);
CHECK_SIZEOF(EnemyWalkerAI, 0x80);

/* Original RTTI names: states that the walking enemies' AI classes share. Each has one instance,
 * constructed on first use by its accessor (name inferred); the constructors and slots 0x0C-0x18
 * are defined in EnemyWalkerAI.cpp. */
class EnemyAIState_EnemyWalkerAI_ReturnHome : public TEnemyAIState {
  public:
    EnemyAIState_EnemyWalkerAI_ReturnHome();
    virtual ~EnemyAIState_EnemyWalkerAI_ReturnHome() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyWalkerAI_ReturnHome *Instance() {
        static EnemyAIState_EnemyWalkerAI_ReturnHome instance;
        return &instance;
    }

    /* 0x4 */ EnemyWalkerAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyWalkerAI_ReturnHome, 0x8);

class EnemyAIState_EnemyWalkerAI_ReturnHomeDash : public TEnemyAIState {
  public:
    EnemyAIState_EnemyWalkerAI_ReturnHomeDash();
    virtual ~EnemyAIState_EnemyWalkerAI_ReturnHomeDash() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyWalkerAI_ReturnHomeDash *Instance() {
        static EnemyAIState_EnemyWalkerAI_ReturnHomeDash instance;
        return &instance;
    }

    /* 0x4 */ EnemyWalkerAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyWalkerAI_ReturnHomeDash, 0x8);

class EnemyAIState_EnemyWalkerAI_WaitAction_Standing : public TEnemyAIState {
  public:
    EnemyAIState_EnemyWalkerAI_WaitAction_Standing();
    virtual ~EnemyAIState_EnemyWalkerAI_WaitAction_Standing() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyWalkerAI_WaitAction_Standing *Instance() {
        static EnemyAIState_EnemyWalkerAI_WaitAction_Standing instance;
        return &instance;
    }

    /* 0x4 */ EnemyWalkerAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyWalkerAI_WaitAction_Standing, 0x8);

class EnemyAIState_EnemyWalkerAI_WaitAction_Moving : public TEnemyAIState {
  public:
    EnemyAIState_EnemyWalkerAI_WaitAction_Moving();
    virtual ~EnemyAIState_EnemyWalkerAI_WaitAction_Moving() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyWalkerAI_WaitAction_Moving *Instance() {
        static EnemyAIState_EnemyWalkerAI_WaitAction_Moving instance;
        return &instance;
    }

    /* 0x4 */ EnemyWalkerAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyWalkerAI_WaitAction_Moving, 0x8);

class EnemyAIState_EnemyWalkerAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_EnemyWalkerAI_Caution();
    virtual ~EnemyAIState_EnemyWalkerAI_Caution() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyWalkerAI_Caution *Instance() {
        static EnemyAIState_EnemyWalkerAI_Caution instance;
        return &instance;
    }

    /* 0x4 */ EnemyWalkerAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyWalkerAI_Caution, 0x8);

#endif
