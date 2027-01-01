#ifndef GAME_ENEMY_ENEMYBASEAI_H
#define GAME_ENEMY_ENEMYBASEAI_H

/* Matching workaround: this header uses no declarations from CharaColliAttack.h. The include puts
 * the destructor record of the attack list's node pool before the AI states in .bss, alongside the
 * records of the enemy and sound managers from Enemy.h (see Singleton.h). In GunRobotAI.cpp six
 * states precede Caution. Its record at 0x6C leaves room for three records before the states.
 *
 * OnStart in EggPawnAI.cpp and GunRobotAI.cpp and the static initializer in BkWingLarge.cpp use
 * addresses relative to the start of .bss, so the linker keeps the whole section in each file.
 * Without this include the first two files lose the pool's record and object (0xC and 0x10 bytes).
 * In BkWingLarge.cpp the record moves behind the states. Revisit when the original source of the
 * pool's record is known. */
#include "Game/Enemy/Enemy.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CountdownTimer.h"
#include "Game/Enemy/EnemyCtrlFunc.h"
#include "Game/Enemy/EnemyReferer.h"
#include "Game/Enemy/AI/EnemyAIState.h"
#include "layout_check.h"

class CharCommand;
class EnemyBaseAI;
class TEnemyAIState;

/* Each EnemyBaseAI has its own state machine. States can serve several enemies, so SetOwner
 * selects the AI before Enter, Update or Exit. Names and const qualifiers inferred.
 *
 * EnemyBaseAI.cpp defines the three Initialize methods beside their only caller. In USA
 * (GUPE8P) their copies follow the constructor in reverse call order, starting at 0x8019F114.
 * The PS2 release (SLUS-21261) expands them there, with calls to SetEnemy for the target and
 * turn helpers at 0x3BDFF8 and 0x3BE00C. */
struct EnemyAIStateMachine {
    /* EnemyBaseAI's constructor clears the three pointers inline (USA (GUPE8P)
     * 0x8019EE60-0x8019EE68). */
    EnemyAIStateMachine();

    /* Binds the AI, tries to enter None and then clears the lock. See the constructor. */
    inline void Initialize(EnemyBaseAI *ai);
    /* A null state never matches, even when there is no current state. */
    bool IsState(const TEnemyAIState *state) const;
    void ReturnToPreviousState();
    /* The lock blocks transitions but allows Update. When unlocked, ChangeState(0) calls Exit on
     * the current state, if any, and keeps both pointers. */
    void ChangeState(TEnemyAIState *state);
    void Unlock();
    void Lock();

    /* 0x0 */ EnemyBaseAI *m_ai;
    /* 0x4 */ TEnemyAIState *m_current;
    /* 0x8 */ TEnemyAIState *m_previous;
    /* 0xC */ unsigned char m_locked;

  private:
    // A copy would still point to the original AI, so the reconstruction disallows it.
    EnemyAIStateMachine(const EnemyAIStateMachine &);
    EnemyAIStateMachine &operator=(const EnemyAIStateMachine &);
};
CHECK_SIZEOF(EnemyAIStateMachine, 0x10);

/* The first getter after EnemyBaseAI::PreUpdate computes all four results. The names and reference
 * types are inferred. */
struct EnemyTargetInfo : public EnemyReferer {
    EnemyTargetInfo();
    inline void Initialize(Enemy *enemy, EnemyBaseAI *ai);
    /* Target position minus enemy position, including height. */
    const Vector3 &GetDirection();
    float GetYawError();
    float GetYaw();
    float GetDistanceXZ();

    /* At an XZ distance above 0.1, m_yaw faces the target. m_yawError is the enemy's yaw minus
     * m_yaw, wrapped to the range -pi to pi. m_angleFromBack uses the opposite direction and is
     * never read. At or below 0.1, the code keeps the current yaw and uses pi for the error and
     * zero for the angle from the back. */
    void Update();

    /* 0x04 */ EnemyBaseAI *m_ai;
    /* 0x08 */ bool m_isUpdated;
    /* 0x0C */ Vector3 m_direction;
    /* 0x18 */ float m_distanceXZ;
    /* 0x1C */ float m_angleFromBack;
    /* 0x20 */ float m_yawError;
    /* 0x24 */ float m_yaw;

  private:
    // A copy would keep the original enemy and AI pointers, so the reconstruction disallows it.
    EnemyTargetInfo(const EnemyTargetInfo &);
    EnemyTargetInfo &operator=(const EnemyTargetInfo &);
};
CHECK_OFFSETOF(EnemyTargetInfo, m_enemy, 0x0);
CHECK_OFFSETOF(EnemyTargetInfo, m_ai, 0x4);
CHECK_OFFSETOF(EnemyTargetInfo, m_isUpdated, 0x8);
CHECK_OFFSETOF_GC(EnemyTargetInfo, m_direction, 0xC);
CHECK_OFFSETOF_GC(EnemyTargetInfo, m_distanceXZ, 0x18);
CHECK_OFFSETOF_GC(EnemyTargetInfo, m_angleFromBack, 0x1C);
CHECK_OFFSETOF_GC(EnemyTargetInfo, m_yawError, 0x20);
CHECK_OFFSETOF_GC(EnemyTargetInfo, m_yaw, 0x24);
CHECK_SIZEOF_GC(EnemyTargetInfo, 0x28);

/* The AI takes its turn speed from slot 0x34 of the enemy's parameters. Names and reference types
 * inferred. */
struct EnemyTurnControl : public EnemyReferer {
    EnemyTurnControl() {}
    inline void Initialize(Enemy *enemy, EnemyBaseAI *ai);

    /* Each pitch or yaw step covers half the remaining angle, capped at the turn speed times the
     * elapsed time and then raised to at least one degree. AdjustAngle stops at the target if it is
     * closer. Completion requires an error below one degree after turning, without wrapping the
     * difference. TurnToDirection limits the target pitch to 45 degrees either way. Roll returns to
     * zero by at most the turn speed times the elapsed time and does not count for completion. */
    bool TurnToDirection(const Vector3 &direction);
    /* Turns only the yaw. */
    bool TurnYawToDirection(const Vector3 &direction);

    /* 0x4 */ EnemyBaseAI *m_ai;
    /* 0x8 */ float m_turnSpeed;

  private:
    // A copy would keep the original enemy and AI pointers, so the reconstruction disallows it.
    EnemyTurnControl(const EnemyTurnControl &);
    EnemyTurnControl &operator=(const EnemyTurnControl &);
};
CHECK_OFFSETOF(EnemyTurnControl, m_enemy, 0x0);
CHECK_OFFSETOF(EnemyTurnControl, m_ai, 0x4);
CHECK_OFFSETOF(EnemyTurnControl, m_turnSpeed, 0x8);
CHECK_SIZEOF(EnemyTurnControl, 0xC);

/* Original RTTI name. EnemyBaseAI overrides the seven EnemyCtrlFunc slots, then adds the
 * virtual destructor at 0x24 and fifteen more slots. The constructor binds OnCommand (0x28)
 * to the enemy's character info when available. The handler name is inferred. */
class EnemyBaseAI : public virtual EnemyReferer, public EnemyCtrlFunc {
  public:
    /* OnCommand calls OnIdle through OnRecover in this order. The releases have no command
     * classes or known senders for these numbers. The names are inferred from the states and
     * the other callers. No enemy overrides the three handlers whose purpose is still unknown. */
    enum CommandType {
        COMMAND_IDLE = 0x201,
        COMMAND_START,
        COMMAND_WAIT,
        COMMAND_UNKNOWN_204,
        COMMAND_CAUTION,
        COMMAND_ATTACK,
        COMMAND_UNKNOWN_207,
        COMMAND_GUARD,
        COMMAND_DAMAGED,
        COMMAND_DEAD,
        COMMAND_UNKNOWN_20B,
        COMMAND_RECOVER
    };

    // TEnemySetBase calls SetupCtrl before the first update. SetupCtrl and ResetCtrl both call
    // OnStart to choose the starting state.
    virtual void SetupCtrl();
    // UpdateCtrl calls PreUpdate and PostUpdate even without a current state (names inferred).
    // A state can serve several enemies. UpdateCtrl sets its owner before calling Update.
    virtual void UpdateCtrl(float);
    // The position and rotation belong to the selected player or to the enemy. The return
    // types are inferred.
    virtual const Vector3 &GetTargetPosition();
    virtual const Angle3 &GetTargetRotation();
    virtual float GetTargetYaw();
    virtual Vector3 GetAimPosition(float radius);
    /* Defined in the class: the DOL keeps the EggPawn file's copy (USA 0x8017B50C), among
     * that file's copies for EggPawn's vtable. */
    virtual void ResetCtrl() {
        OnStart();
    }
    virtual ~EnemyBaseAI() {}
    virtual void OnCommand(CharCommand &command);
    virtual void PreUpdate();
    virtual void PostUpdate();

    /* Slots 0x34 through 0x60. OnStart calls OnWait by default. Several enemies choose an
     * appearance state on start and a different state when they return to waiting. */
    virtual void OnIdle();
    virtual void OnStart();
    virtual void OnWait();
    // Both 0x204 and 0x207 request the base Wait state directly, bypassing OnWait.
    virtual void OnCommand0x204();
    virtual void OnCaution();
    // The base implementation requests Wait directly.
    virtual void OnAttack();
    virtual void OnCommand0x207();
    virtual void OnGuard();
    // Requests WaitFinishDamaged when PreUpdate handles knockback.
    virtual void OnDamaged();
    // An AI can handle defeat without entering Dead. GunSoldierAI requests ToHinshi,
    // while FlyerCommonAI plays the death effect and requests removal.
    virtual void OnDefeat();
    virtual void OnCommand0x20B(); // Does nothing.
    virtual void OnRecover();

  protected:
    /* The constructor passes the enemy to EnemyTargetInfo::Initialize, EnemyTurnControl::Initialize
     * and Enemy::GetCharInfo without checking for null (USA 0x8019EEA0-0x8019EEC4). As the most
     * derived class it would first clear EnemyReferer's pointer (0x8019EE40). All ten calls
     * construct it as a base after the derived class binds the enemy. */
    EnemyBaseAI();

  public:
    // UpdateCtrl stores its argument here (USA 0x8019E724). PreUpdate subtracts it from m_timer.
    /* 0x20 */ float m_deltaTime;
    // The step belongs to the AI. EggPierrotAI Wait and GunBigfootAI GunAttack start at -1.
    /* 0x24 */ int m_step;
    /* 0x28 */ EnemyAIStateMachine m_stateMachine;
    /* 0x38 */ EnemyTargetInfo m_targetInfo;
    /* 0x60 */ EnemyTurnControl m_turnControl;
    /* 0x6C */ CountdownTimer m_timer;

    /* BkWingSmallAI's Attack state calls this getter three times (USA (GUPE8P) 0x80181F28,
     * SLUS-21261 0x41E4A0). Name inferred. */
    float GetDeltaTime() const {
        return m_deltaTime;
    }

  private:
    // The reconstruction disables copying because m_stateMachine would keep the original AI.
    // EnemyBaseAI passes this to Initialize at USA (GUPE8P) 0x8019EE7C-0x8019EE8C.
    // Initialize stores it at 0x8019F180.
    EnemyBaseAI(const EnemyBaseAI &);
    EnemyBaseAI &operator=(const EnemyBaseAI &);
};
CHECK_OFFSETOF_GC(EnemyBaseAI, m_deltaTime, 0x20);
CHECK_OFFSETOF_GC(EnemyBaseAI, m_timer, 0x6C);
CHECK_SIZEOF_GC(EnemyBaseAI, 0x78);

/* Original RTTI names: states that the enemy AI classes share, in the order of their instance
 * statics in the DOL's .sbss (USA (GUPE8P) 0x805EF348-0x805EF3D8). Each has one instance,
 * constructed on first use by its accessor (name inferred; the DOL keeps out-of-line copies of the
 * accessors, for example Recover's at 0x8019CC04); the constructors and slots 0x0C-0x18 are defined
 * in EnemyBaseAI.cpp. */
class EnemyAIState_EnemyBaseAI_None : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_None();
    virtual ~EnemyAIState_EnemyBaseAI_None() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_None *Instance() {
        static EnemyAIState_EnemyBaseAI_None instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_None, 0x8);

class EnemyAIState_EnemyBaseAI_Idle : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_Idle();
    virtual ~EnemyAIState_EnemyBaseAI_Idle() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_Idle *Instance() {
        static EnemyAIState_EnemyBaseAI_Idle instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_Idle, 0x8);

class EnemyAIState_EnemyBaseAI_CaptureWait : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_CaptureWait();
    virtual ~EnemyAIState_EnemyBaseAI_CaptureWait() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_CaptureWait *Instance() {
        static EnemyAIState_EnemyBaseAI_CaptureWait instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_CaptureWait, 0x8);

class EnemyAIState_EnemyBaseAI_WarpWait : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_WarpWait();
    virtual ~EnemyAIState_EnemyBaseAI_WarpWait() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_WarpWait *Instance() {
        static EnemyAIState_EnemyBaseAI_WarpWait instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_WarpWait, 0x8);

class EnemyAIState_EnemyBaseAI_Wait : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_Wait();
    virtual ~EnemyAIState_EnemyBaseAI_Wait() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_Wait *Instance() {
        static EnemyAIState_EnemyBaseAI_Wait instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_Wait, 0x8);

class EnemyAIState_EnemyBaseAI_Guard : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_Guard();
    virtual ~EnemyAIState_EnemyBaseAI_Guard() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_Guard *Instance() {
        static EnemyAIState_EnemyBaseAI_Guard instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_Guard, 0x8);

class EnemyAIState_EnemyBaseAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_Caution();
    virtual ~EnemyAIState_EnemyBaseAI_Caution() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_Caution *Instance() {
        static EnemyAIState_EnemyBaseAI_Caution instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_Caution, 0x8);

/* Matching workaround: placeholder for a state that no enemy uses and no build names. The DOL has
 * two traces of it (USA (GUPE8P) addresses):
 * - The compiler puts the copy of an inline function behind the first function that calls it, and
 *   it generates a file's last function first. The copy of GoHome's accessor (0x8019BC58) stands
 *   between GoHome's Enter (0x8019BBD4) and Wait's Exit (0x8019BCA8), which do not call it, so the
 *   linker removed a function between the two that did. The PS2 release (SLUS-21261) has the copy
 *   at the same place (0x3BA970).
 * - EggPawnAI.cpp, GunRobotAI.cpp and BkWingLarge.cpp hold in .bss, behind the destructor record of
 *   Caution's accessor, one record more than the states with known names give. BkWingLarge.cpp, for
 *   example, has 18 records in front of its first own static (at 0xD8): the three of the includes
 *   at the top of this header, those of the twelve states with known names, the two of
 *   FlyerCommonAI.h and this one. The object that belongs to it is in .sbss, as the states' are,
 *   and nothing in the DOL reads or writes the record.
 * That one state left both is inferred. So are its members, which are those of the other states,
 * and its place in this list, which follows that of the removed function. Only that function is
 * defined (EnemyBaseAI.cpp). Revisit if a build that uses the state is found. */
class UnkEnemyAIState_8019BC58 : public TEnemyAIState {
  public:
    UnkEnemyAIState_8019BC58();
    virtual ~UnkEnemyAIState_8019BC58() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static UnkEnemyAIState_8019BC58 *Instance() {
        static UnkEnemyAIState_8019BC58 instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(UnkEnemyAIState_8019BC58, 0x8);

class EnemyAIState_EnemyBaseAI_GoHome : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_GoHome();
    virtual ~EnemyAIState_EnemyBaseAI_GoHome() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_GoHome *Instance() {
        static EnemyAIState_EnemyBaseAI_GoHome instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_GoHome, 0x8);

class EnemyAIState_EnemyBaseAI_WaitFinishDamaged : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_WaitFinishDamaged();
    virtual ~EnemyAIState_EnemyBaseAI_WaitFinishDamaged() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_WaitFinishDamaged *Instance() {
        static EnemyAIState_EnemyBaseAI_WaitFinishDamaged instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_WaitFinishDamaged, 0x8);

class EnemyAIState_EnemyBaseAI_WaitFinishFalling : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_WaitFinishFalling();
    virtual ~EnemyAIState_EnemyBaseAI_WaitFinishFalling() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_WaitFinishFalling *Instance() {
        static EnemyAIState_EnemyBaseAI_WaitFinishFalling instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_WaitFinishFalling, 0x8);

class EnemyAIState_EnemyBaseAI_Dead : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_Dead();
    virtual ~EnemyAIState_EnemyBaseAI_Dead() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_Dead *Instance() {
        static EnemyAIState_EnemyBaseAI_Dead instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_Dead, 0x8);

class EnemyAIState_EnemyBaseAI_Recover : public TEnemyAIState {
  public:
    EnemyAIState_EnemyBaseAI_Recover();
    virtual ~EnemyAIState_EnemyBaseAI_Recover() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EnemyBaseAI_Recover *Instance() {
        static EnemyAIState_EnemyBaseAI_Recover instance;
        return &instance;
    }

    /* 0x4 */ EnemyBaseAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EnemyBaseAI_Recover, 0x8);

#endif
