#ifndef GAME_ENEMYCTRLFUNC_H
#define GAME_ENEMYCTRLFUNC_H

#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

/* Original RTTI name. Seven virtual slots and no virtual destructor; the vptr follows 0x18 bytes
 * of data. Method placeholders name the base implementations in its original vtable. Slot 0x10's
 * base returns this, i.e. the vector at 0x0, and slot 0x14's returns the angles at 0xC (const
 * inferred for both); EnemyBaseAI's overrides return a character info's position and rotation
 * angles instead (or the enemy's, from fn_8017C690 and fn_8017C684), and its slot 0x18 that
 * rotation's y angle. Slot 0x1C returns a vector by value (its base copies the vector at 0x0). The
 * float parameters of slots 0x0C and 0x1C come from the callers, which pass f1, and the overrides,
 * which read it; slot 0x18 returns a float in f1. */
class EnemyCtrlFunc {
  public:
    /* The original (0x8019B370) sets the three angles at 0xC to the float slot 0x18's base returns
     * and leaves the vector at 0x0 uninitialised. */
    EnemyCtrlFunc();

    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ UnkRotation3 field_0xC;

    virtual void fn_8019B420();      // 0x08
    virtual void fn_8019B424(float); // 0x0C
    // 0x10 and 0x20 are defined in the class: the DOL keeps the EggPawn file's copies (0x8017C3C8
    // and 0x8017C680, USA), which follow their first callers there, and this class's vtable
    // (0x8053A4DC, USA) lists them.
    virtual const Fn8040Vector3 *fn_8017C3C8() { // 0x10
        return &field_0x0;
    }
    virtual const UnkRotation3 *fn_8019B428(); // 0x14
    virtual float fn_8019B430();               // 0x18
    /* Defined in the class: the DOL keeps the GunRobot file's copy (0x80196628, USA). */
    virtual Fn8040Vector3 fn_80196628(float) { // 0x1C
        return field_0x0;
    }
    virtual void fn_8017C680() {} // 0x20
};
CHECK_OFFSETOF(EnemyCtrlFunc, field_0xC, 0xC);
CHECK_SIZEOF(EnemyCtrlFunc, 0x1C);

#endif
