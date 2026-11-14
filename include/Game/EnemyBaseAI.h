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
 * word at 0x0 and the byte at 0x8). */
struct Unk8019F85C {
    /* When the byte at 0x8 is clear, both first refresh the object (0x8019F74C, which sets it).
     * fn_8019F65C returns the address of the vector at 0xC and fn_8019F710 the float at 0x18
     * (const of the returned vector inferred). */
    const Fn8040Vector3 *fn_8019F65C();
    float fn_8019F710();

    // Unclassified storage.
    /* 0x00 */ unsigned char field_0x0[0x28];
};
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

/* Original RTTI name: a state that the enemy AI classes share. It has one instance, constructed on
 * first use by its accessor (name inferred); the constructor (0x8019FB1C) and slots 0x0C-0x18
 * (0x8019FB0C, 0x8019C3C4, 0x8019C188, 0x8019C184) are defined elsewhere. */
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

#endif
