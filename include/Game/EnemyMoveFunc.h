#ifndef GAME_ENEMYMOVEFUNC_H
#define GAME_ENEMYMOVEFUNC_H

#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

/* Original RTTI name. Method placeholders identify the original base-vtable implementations.
 * Types and qualifiers are inferred; there is no virtual destructor. */
class EnemyMoveFunc {
  public:
    /* 0x08 */ virtual void fn_8019B438();
    /* 0x0C */ virtual void fn_8019B43C(float deltaTime);
    /* Defined in the class like slot 0x24: the DOL keeps the GunSoldierAI file's copy (0x80187CBC,
     * USA), which follows its first caller there; this class's vtable lists it. */
    /* 0x10 */ virtual bool fn_80187CBC() {
        return false;
    }
    /* 0x14 */ virtual bool fn_8019B440();
    /* Defined in the class: the DOL keeps the GunRobot file's copy (0x8019588C, USA). */
    /* 0x18 */ virtual bool fn_8019588C() {
        return false;
    }
    /* 0x1C */ virtual bool fn_8019B448();
    /* 0x20 */ virtual bool fn_8019B450();
    /* Slots 0x24, 0x2C and 0x30 are defined in the class: the DOL keeps the EggPawn file's copies
     * (0x8017B5A0, 0x8017CAC0 and 0x8017CAC8, USA), the first among that file's copies for
     * EggPawn's vtable and the other two after their first caller there; this class's vtable
     * (0x8053A500, USA) lists them. */
    /* 0x24 */ virtual float fn_8017B5A0() {
        return 0.0f;
    }
    /* 0x28 */ virtual float fn_8019B458();
    /* 0x2C */ virtual unsigned int fn_8017CAC0() {
        return 0;
    }
    /* 0x30 */ virtual const Fn8040Vector3 *fn_8017CAC8() {
        return 0;
    }
    /* 0x34 */ virtual void fn_8019B460();
};
CHECK_SIZEOF(EnemyMoveFunc, 0x4);

#endif
