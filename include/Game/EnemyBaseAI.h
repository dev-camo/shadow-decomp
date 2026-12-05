#ifndef GAME_ENEMYBASEAI_H
#define GAME_ENEMYBASEAI_H

#include "Game/EnemyCtrlFunc.h"
#include "Game/EnemyReferer.h"
#include "Game/TEnemyAIState.h"
#include "layout_check.h"

class CharCommand;
class EnemyBaseAI;
class TEnemyAIState;

/* The state holder at EnemyBaseAI 0x28 (placeholder type name). EnemyBaseAI's constructor
 * (0x8019EE18) clears the words at 0x0-0x8, then fn_8019F16C stores the AI at 0x0. */
struct Unk8019F944 {
    /* Unless the byte at 0xC is set: when a state is stored at 0x4, passes the word at 0x0 to its
     * slot 0x0C and calls its slot 0x18; then, when state is not null, moves the word at 0x4 to 0x8,
     * stores state at 0x4, passes the word at 0x0 to its slot 0x0C and calls its slot 0x10. */
    void fn_8019F944(TEnemyAIState *state);

    /* 0x0 */ EnemyBaseAI *field_0x0;
    /* 0x4 */ TEnemyAIState *field_0x4;
    /* 0x8 */ TEnemyAIState *field_0x8;
    /* 0xC */ unsigned char field_0xC;
};
CHECK_SIZEOF(Unk8019F944, 0x10);

/* The object at EnemyBaseAI 0x38 (placeholder type name; the constructor 0x8019F85C clears the
 * word at 0x0 and the byte at 0x8). EnemyBaseAI's constructor stores the enemy and the AI at 0x0
 * and 0x4 through fn_8019F160 (0x8019EEA0), and the refresh 0x8019F74C loads them for calls
 * (0x8019F768: the enemy as fn_8017C690's argument; 0x8019F774: the AI for a virtual call). */
struct Unk8019F85C {
    /* When the byte at 0x8 is clear, both first refresh the object (0x8019F74C, which sets it).
     * fn_8019F65C returns the address of the vector at 0xC and fn_8019F710 the float at 0x18
     * (const of the returned vector inferred). */
    const Fn8040Vector3 *fn_8019F65C();
    float fn_8019F710();

    /* 0x00 */ Enemy *field_0x0;
    /* 0x04 */ EnemyBaseAI *field_0x4;
    // Unclassified storage.
    /* 0x08 */ unsigned char field_0x8[0x20];
};
CHECK_OFFSETOF(Unk8019F85C, field_0x0, 0x0);
CHECK_OFFSETOF(Unk8019F85C, field_0x4, 0x4);
CHECK_SIZEOF(Unk8019F85C, 0x28);

/* Original RTTI name. Replaces all seven EnemyCtrlFunc slots, then adds the virtual destructor
 * (0x24) and fifteen slots. Method placeholders name the base implementations in its original
 * vtable. Slot 0x28 is bound as a boost::function1<void, CharCommand &> handler (0x8019EF04); the
 * parameter lists and returns of the other added slots are not recovered. */
class EnemyBaseAI : public virtual EnemyReferer, public EnemyCtrlFunc {
  public:
    /* The original (0x8019EE18) also constructs the members and binds slot 0x28. */
    EnemyBaseAI();

    virtual void fn_8019B420();
    virtual void fn_8019B424(float);
    virtual const Fn8040Vector3 *fn_8017C3C8();
    virtual const Fn8040Vector3 *fn_8019B428();
    virtual float fn_8019B430();
    virtual Fn8040Vector3 fn_80196628(float);
    virtual void fn_8017C680();
    virtual ~EnemyBaseAI() {}
    virtual void fn_8019DC9C(CharCommand &command);
    virtual void fn_8019E798();
    virtual void fn_8019E794();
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

    /* 0x20 */ float field_0x20; // slot 0x0C's override stores its argument here (0x8019E724)
    /* 0x24 */ int field_0x24;   // the EggPawnAI attack states keep their step here
    /* 0x28 */ Unk8019F944 field_0x28;
    /* 0x38 */ Unk8019F85C field_0x38;
    // Unclassified storage: the constructor constructs an object here (0x8019F2D4) whose type is
    // not recovered.
    /* 0x60 */ unsigned char field_0x60[0xC];
    /* 0x6C */ float field_0x6C;
    /* 0x70 */ float field_0x70;
};
CHECK_OFFSETOF(EnemyBaseAI, field_0x20, 0x20);
CHECK_OFFSETOF(EnemyBaseAI, field_0x70, 0x70);
CHECK_SIZEOF(EnemyBaseAI, 0x78);

/* Matching workaround: placeholder storage for 18 unidentified twelve-byte .bss slots of the
 * EggPawnAI and GunRobotAI files (USA (GUPE8P) .bss 0x805803F8 and 0x80580780). Each file's .bss
 * holds the destructor records of the state accessors' instance statics (12 bytes each, in
 * declaration order), and the linker keeps it whole because the file's fn_8019D4D8 (0x8017E91C,
 * 0x80186498) forms the address of the start of its .bss as a base. Nothing in the DOL reads or
 * writes the 18 slots and nothing identifies what they hold; the element type only gives a slot's
 * size (12 bytes) and alignment (4), those of the records around them. The code pins how many slots
 * each span holds (both files lay out the same header records, so the GunRobotAI file's code also
 * fixes the split around Caution for the EggPawnAI file): fn_8019D4D8 adds 0xCC for ReturnHome's
 * record and offsets up to 0xF0 (Moving's) to the base, so 17 slots precede ReturnHome's;
 * GunRobotAI's fn_8019D278 (0x80186318) registers EnemyBaseAI Caution's record at 0x6C, so 9
 * precede it; each file's own states' records start at 0x114; and the .bss sizes (0x1C8, 0x1B0)
 * leave 12 slots after them. Which records fill each span follows from declaration order: the 6
 * states before Caution and 3 placeholders, Caution, the other 5 states below and 2 placeholders
 * before ReturnHome's, and EnemyWalkerAI Caution's record and 1 placeholder between Moving's and
 * the own records. Where the placeholders sit among the identified records within each span is not
 * pinned, as no code addresses them: s_unkRecords0 precedes None, s_unkRecords1 follows Recover,
 * s_unkRecords2 follows EnemyWalkerAI Caution and s_unkRecordsTail ends each file. The arrays need
 * no construction. A file whose code does not address its .bss through such a base loses them, like
 * its unreferenced records, at link time. Revisit when the objects these slots belong to are
 * identified. */
typedef void *UnkEnemyAIRecord[3];
CHECK_SIZEOF(UnkEnemyAIRecord, 0xC);

/* Matching workaround: placeholder storage, see UnkEnemyAIRecord. */
static UnkEnemyAIRecord s_unkRecords0[3];

/* Original RTTI names: states that the enemy AI classes share, in the order of their instance
 * statics in the DOL's .sbss (USA (GUPE8P) 0x805EF348-0x805EF3D8). Each has one instance,
 * constructed on first use by its accessor (name inferred; the DOL keeps out-of-line copies of some
 * accessors, for example Recover's at 0x8019CC04); the constructors and slots 0x0C-0x18 are defined
 * elsewhere (USA 0x8019B500-0x8019FC78). */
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

/* Matching workaround: placeholder storage, see UnkEnemyAIRecord. */
static UnkEnemyAIRecord s_unkRecords1[2];

#endif
