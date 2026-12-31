#ifndef GAME_ENEMY_ENEMYSETFUNC_H
#define GAME_ENEMY_ENEMYSETFUNC_H

#include "layout_check.h"

class SetAdapter;

/* Placement interface. The class name comes from RTTI. Method names are inferred from the
 * overrides and callers. The base vtable at 0x8053A450 (USA) has ten methods and no destructor.
 * TEnemySetTask tests the low byte returned by IsFinishRequested and IsDeactivated. */
class EnemySetFunc {
  public:
    /* 0x08 */ virtual bool IsFinishRequested() {
        return false;
    }
    /* 0x0C */ virtual bool IsDeactivated() {
        return false;
    }
    // Defined in the class: the DOL keeps the BkWingLargeAI file's copy (0x80180BE4, USA), which
    // follows its first caller there; this class's vtable lists it.
    /* 0x10 */ virtual void RequestFinish() {}
    /* 0x14 */ virtual void DeactivateAndKeepState() {}
    /* Defined in the class like slot 0x2C: the DOL keeps the GunSoldierAI file's copy
     * (0x80187CB8, USA), which follows its first caller there; this class's vtable (0x8053A450,
     * USA) lists it. */
    /* 0x18 */ virtual void DeactivateUntilOutOfRange() {}
    /* The enemy overrides reload the placement, set the pose and reset the controls. */
    /* 0x1C */ virtual void ResetFromSetData(SetAdapter *) {}
    /* 0x20 */ virtual void LoadSetData(SetAdapter *) {}
    /* 0x24 */ virtual void UpdateSet(float) {}
    /* bool inferred: TEnemySetBase's override (0x8017B554, USA) returns a comparison without the
     * clrlwi this compiler adds when it converts a bool result to int. */
    /* 0x28 */ virtual bool IsSetupComplete() {
        return false;
    }
    /* EnemyTemplate returns the owner held by TEnemySetTask. The DOL keeps the base definition
     * from EggPawn (0x8017D788, USA), just after EggPawnBase's constructor. */
    /* 0x2C */ virtual SetAdapter *GetSetAdapter() {
        return 0;
    }
};
CHECK_SIZEOF(EnemySetFunc, 0x4);

#endif
