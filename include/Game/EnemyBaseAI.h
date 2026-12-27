#ifndef GAME_ENEMYBASEAI_H
#define GAME_ENEMYBASEAI_H

#include "Game/CountdownTimer.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/EnemyReferer.h"
#include "Game/TEnemyAIState.h"
#include "layout_check.h"

class CharCommand;
class EnemyBaseAI;
class TEnemyAIState;

class Enemy;

/* The state holder at EnemyBaseAI 0x28 (type name unknown). The current state is at 0x4
 * and the previous one at 0x8. While the byte at 0xC is set, fn_8019F944 leaves them alone.
 * If there is a current state, EnemyBaseAI::UpdateCtrl passes the AI at 0x0 to SetOwner
 * before calling Update. */
struct Unk8019F944 {
    /* Clears the words at 0x0-0x8. The DOL has no copy: EnemyBaseAI's constructor has it expanded
     * (0x8019EE60-0x8019EE68), before it constructs field_0x38. */
    Unk8019F944();

    /* Stores ai at 0x0, passes EnemyBaseAI's None state to fn_8019F944 and then clears the byte
     * at 0xC (0x8019F16C). The original tests the byte before its first write. Portable builds
     * clear it in the constructor. */
    void fn_8019F16C(EnemyBaseAI *ai);
    /* True when a state is stored at 0x4 and it is state, which is not null (0x8019F86C). */
    bool fn_8019F86C(TEnemyAIState *state);
    /* Passes the state at 0x8 to fn_8019F944 (0x8019F898). */
    void fn_8019F898();
    /* Unless the byte at 0xC is set: when a state is stored at 0x4, passes the word at 0x0 to its
     * slot 0x0C and calls its slot 0x18; then, when state is not null, moves the word at 0x4 to 0x8,
     * stores state at 0x4, passes the word at 0x0 to its slot 0x0C and calls its slot 0x10. */
    void fn_8019F944(TEnemyAIState *state);
    /* Clear (0x8019F9F0) and set (0x8019F9FC) the byte at 0xC. */
    void fn_8019F9F0();
    void fn_8019F9FC();

    /* 0x0 */ EnemyBaseAI *field_0x0;
    /* 0x4 */ TEnemyAIState *field_0x4;
    /* 0x8 */ TEnemyAIState *field_0x8;
    /* 0xC */ unsigned char field_0xC;

  private:
    // Reconstruction safeguard: a copy would keep the pointer to the AI at 0x0.
    Unk8019F944(const Unk8019F944 &);
    Unk8019F944 &operator=(const Unk8019F944 &);
};
CHECK_SIZEOF(Unk8019F944, 0x10);

/* The object at EnemyBaseAI 0x38 (type name unknown). fn_8019F74C computes values for the
 * vector from the enemy's position (fn_8017C690) to the point returned by fn_8017C3C8.
 * The getters reuse them until EnemyBaseAI::PreUpdate clears the byte at 0x8. */
struct Unk8019F85C {
    /* Clears the word at 0x0 and the byte at 0x8 (0x8019F85C). */
    Unk8019F85C();
    /* Stores enemy at 0x0 and ai at 0x4 (0x8019F160). */
    void fn_8019F160(Enemy *enemy, EnemyBaseAI *ai);
    /* When the byte at 0x8 is clear, each first calls fn_8019F74C. fn_8019F65C returns the address
     * of the vector at 0xC and fn_8019F698, fn_8019F6D4 and fn_8019F710 the floats at 0x20, 0x24
     * and 0x18 (const of the returned vector inferred). */
    const Vector3 *fn_8019F65C();
    float fn_8019F698();
    float fn_8019F6D4();
    float fn_8019F710();
    /* Sets the byte at 0x8 and stores the vector in field_0xC and the length of its x and z
     * components in field_0x18. When that length is above 0.1, also stores fn_8019B184 of the
     * vector and of its negation in field_0x1C and field_0x20 and std::atan2 of its negated x and z
     * in field_0x24; otherwise 0, pi and the y angle of the enemy's fn_8017C684 (0x8019F74C). */
    void fn_8019F74C();

    /* 0x00 */ Enemy *field_0x0;
    /* 0x04 */ EnemyBaseAI *field_0x4;
    /* 0x08 */ unsigned char field_0x8;
    /* 0x0C */ Vector3 field_0xC;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
    /* 0x24 */ float field_0x24;

  private:
    // Reconstruction safeguard: a copy would keep the pointers to the enemy and the AI at 0x0
    // and 0x4.
    Unk8019F85C(const Unk8019F85C &);
    Unk8019F85C &operator=(const Unk8019F85C &);
};
CHECK_OFFSETOF(Unk8019F85C, field_0x0, 0x0);
CHECK_OFFSETOF(Unk8019F85C, field_0x4, 0x4);
CHECK_OFFSETOF(Unk8019F85C, field_0x8, 0x8);
CHECK_OFFSETOF(Unk8019F85C, field_0xC, 0xC);
CHECK_OFFSETOF(Unk8019F85C, field_0x18, 0x18);
CHECK_OFFSETOF(Unk8019F85C, field_0x1C, 0x1C);
CHECK_OFFSETOF(Unk8019F85C, field_0x20, 0x20);
CHECK_OFFSETOF(Unk8019F85C, field_0x24, 0x24);
CHECK_SIZEOF(Unk8019F85C, 0x28);

/* The object at EnemyBaseAI 0x60 (placeholder type name). */
struct Unk8019F2D4 {
    /* Clears the word at 0x0 (0x8019F2D4). */
    Unk8019F2D4();
    /* Stores enemy at 0x0 and ai at 0x4 and the float that the enemy's parameter object's slot 0x34
     * returns at 0x8 (0x8019F114). */
    void fn_8019F114(Enemy *enemy, EnemyBaseAI *ai);
    /* Turn the enemy's fn_8017C684 angles towards direction with AdjustAngle, which returns the
     * target when it is within the step. The step is half the remaining difference, first capped
     * at field_0x8 times the AI's m_deltaTime and then raised to at least one degree (in
     * fn_8019F53C, 0x8019F5A8-0x8019F5D0), so a cap below one degree is exceeded.
     * fn_8019F2E0 (0x8019F2E0) turns the x and y angles towards the two angles that ForwardToAngles
     * gives for direction, the first limited to 45 degrees either way, and the z angle towards 0
     * by field_0x8 times m_deltaTime. It returns true when both the x and the y angle are within
     * one degree. fn_8019F53C (0x8019F53C) turns the y angle towards std::atan2 of direction's
     * negated x and z and returns true when it is within one degree. */
    bool fn_8019F2E0(const Vector3 *direction);
    bool fn_8019F53C(const Vector3 *direction);

    /* 0x0 */ Enemy *field_0x0;
    /* 0x4 */ EnemyBaseAI *field_0x4;
    /* 0x8 */ float field_0x8;

  private:
    // Reconstruction safeguard: a copy would keep the pointers to the enemy and the AI at 0x0
    // and 0x4.
    Unk8019F2D4(const Unk8019F2D4 &);
    Unk8019F2D4 &operator=(const Unk8019F2D4 &);
};
CHECK_OFFSETOF(Unk8019F2D4, field_0x0, 0x0);
CHECK_OFFSETOF(Unk8019F2D4, field_0x4, 0x4);
CHECK_OFFSETOF(Unk8019F2D4, field_0x8, 0x8);
CHECK_SIZEOF(Unk8019F2D4, 0xC);

/* Original RTTI name. Replaces all seven EnemyCtrlFunc slots, then adds the virtual destructor
 * (0x24) and fifteen slots. Method placeholders name the implementations in its original vtable.
 * The constructor binds slot 0x28 as the command handler of the enemy's character info (a
 * boost::function1<void, CharCommand &>); commands 0x201 to 0x20C call slots 0x34 to 0x60, each of
 * which makes a state current (slot 0x38 through slot 0x3C) except the empty slot 0x5C. */
class EnemyBaseAI : public virtual EnemyReferer, public EnemyCtrlFunc {
  public:
    virtual void fn_8019B420();
    // UpdateCtrl calls PreUpdate and PostUpdate even without a current state (names inferred).
    // A state can serve several enemies. UpdateCtrl sets its owner before calling Update.
    virtual void UpdateCtrl(float);
    virtual const Vector3 *fn_8017C3C8();
    virtual const UnkRotation3 *fn_8019B428();
    virtual float fn_8019B430();
    virtual Vector3 fn_80196628(float);
    /* Calls slot 0x38. Defined in the class: the DOL keeps the EggPawn file's copy (0x8017B50C,
     * USA), among that file's copies for EggPawn's vtable. */
    virtual void fn_8017C680() {
        fn_8019D4D8();
    }
    virtual ~EnemyBaseAI() {}
    virtual void fn_8019DC9C(CharCommand &command);
    virtual void PreUpdate();
    virtual void PostUpdate();
    virtual void fn_8019D504();
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019D378();
    virtual void fn_8019D278();
    virtual void fn_8019D1C8();
    virtual void fn_8019D0C8();
    virtual void fn_8019CF6C();
    virtual void fn_8019CE10();
    virtual void fn_8019CCB4();
    virtual void fn_8019CCB0();
    virtual void fn_8019CB4C();

  protected:
    /* The original (0x8019EE18) passes the enemy pointer to fn_8019F160, fn_8019F114 and
     * fn_8017D014 (0x8019EEA0-0x8019EEC4) without a null test. Constructed as the most-derived
     * class, it first zeroes the virtual EnemyReferer's pointer (0x8019EE40), so only a derived
     * class that has already bound the enemy may construct it (protected); all ten calls in the
     * DOL construct it as a base. */
    EnemyBaseAI();

  public:
    // UpdateCtrl stores its argument here (USA 0x8019E724). PreUpdate subtracts it from m_timer.
    /* 0x20 */ float m_deltaTime;
    // The step of the Dead, Wait and Caution states and of the EggPawnAI attack states.
    /* 0x24 */ int field_0x24;
    /* 0x28 */ Unk8019F944 field_0x28;
    /* 0x38 */ Unk8019F85C field_0x38;
    /* 0x60 */ Unk8019F2D4 field_0x60;
    /* 0x6C */ CountdownTimer m_timer;

    /* BkWingSmallAI's Attack state calls this getter three times (USA (GUPE8P) 0x80181F28,
     * SLUS-21261 0x41E4A0). Name inferred. */
    float GetDeltaTime() const {
        return m_deltaTime;
    }

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (the constructor passes this AI to fn_8019F16C at 0x8019EE7C-0x8019EE8C, which stores it at
    // 0x8019F180).
    EnemyBaseAI(const EnemyBaseAI &);
    EnemyBaseAI &operator=(const EnemyBaseAI &);
};
CHECK_OFFSETOF(EnemyBaseAI, m_deltaTime, 0x20);
CHECK_OFFSETOF(EnemyBaseAI, m_timer, 0x6C);
CHECK_SIZEOF(EnemyBaseAI, 0x78);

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
 *   Caution's accessor, one record more than the states with known names give
 *   (UnkEnemyBaseAIRecords.h).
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
