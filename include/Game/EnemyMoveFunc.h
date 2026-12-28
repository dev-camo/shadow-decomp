#ifndef GAME_ENEMYMOVEFUNC_H
#define GAME_ENEMYMOVEFUNC_H

#include "Game/Geometry.h"
#include "layout_check.h"

/* EnemyMoveFunc is the original RTTI name. The method types and qualifiers are inferred.
 * There is no virtual destructor.
 *
 * In USA (GUPE8P), the vtable at 0x8053A500 uses GunSoldierAI's copy of slot 0x10, GunRobot's
 * IsOnGround (0x8019588C) and EggPawn's copies of slots 0x24, 0x2C and 0x30. The remaining
 * seven methods follow the static initializer in Enemy.cpp. */
class EnemyMoveFunc {
  public:
    /* 0x08 */ virtual void fn_8019B438() {}
    /* 0x0C */ virtual void fn_8019B43C(float deltaTime) {}
    /* 0x10 */ virtual bool fn_80187CBC() {
        return false;
    }
    /* 0x14 */ virtual bool fn_8019B440() {
        return false;
    }
    /* 0x18 */ virtual bool IsOnGround() {
        return false;
    }
    /* 0x1C */ virtual bool fn_8019B448() {
        return false;
    }
    /* 0x20 */ virtual bool fn_8019B450() {
        return false;
    }
    /* 0x24 */ virtual float fn_8017B5A0() {
        return 0.0f;
    }
    /* 0x28 */ virtual float fn_8019B458() {
        return 0.0f;
    }
    /* 0x2C */ virtual unsigned int fn_8017CAC0() {
        return 0;
    }
    /* 0x30 */ virtual const Vector3 *fn_8017CAC8() {
        return 0;
    }
    /* 0x34 */ virtual void fn_8019B460() {}
};
CHECK_SIZEOF(EnemyMoveFunc, 0x4);

#endif
