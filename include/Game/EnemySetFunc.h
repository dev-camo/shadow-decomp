#ifndef GAME_ENEMYSETFUNC_H
#define GAME_ENEMYSETFUNC_H

#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

/* Original RTTI name. Ten virtual slots (all defined inline with trivial defaults matching the
 * base vtable at 0x8053A450, USA) and no virtual destructor. Method placeholders name the base
 * implementations; bool returns for slots 0x08/0x0C/0x28 follow callers (clrlwi. r0, r3, 24) and
 * TEnemySetBase's overrides. */
class EnemySetFunc {
  public:
    /* 0x08 */ virtual bool fn_8018EBA0() {
        return false;
    }
    /* 0x0C */ virtual bool fn_8019B350() {
        return false;
    }
    // Defined in the class: the DOL keeps the BkWingLargeAI file's copy (0x80180BE4, USA), which
    // follows its first caller there; this class's vtable lists it.
    /* 0x10 */ virtual void fn_80180BE4() {}
    /* 0x14 */ virtual void fn_8019B358() {}
    /* Defined in the class like slot 0x2C: the DOL keeps the GunSoldierAI file's copy
     * (0x80187CB8, USA), which follows its first caller there; this class's vtable (0x8053A450,
     * USA) lists it. */
    /* 0x18 */ virtual void fn_80187CB8() {}
    /* 0x1C */ virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *) {}
    /* 0x20 */ virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *) {}
    /* 0x24 */ virtual void fn_8019B364(float) {}
    /* bool inferred: TEnemySetBase's override (0x8017B554, USA) returns a comparison without the
     * clrlwi this compiler adds when it converts a bool result to int. */
    /* 0x28 */ virtual bool fn_8019B368() {
        return false;
    }
    /* Returns null in the base; EnemyTemplate's override returns TEnemySetTask's field_0x2C, the
     * gadget owner (the pointer return is inferred from that member's type). Defined in the class:
     * the DOL keeps the EggPawn file's copy (0x8017D788, USA), after EggPawnBase's constructor,
     * and the vtables of the bases that do not replace it list it. */
    /* 0x2C */ virtual UnkGadgetOwner_800C9CD0 *fn_8017D788() {
        return 0;
    }
};
CHECK_SIZEOF(EnemySetFunc, 0x4);

#endif
