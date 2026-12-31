#ifndef GAME_ENEMY_ENEMYMOVEFUNC_H
#define GAME_ENEMY_ENEMYMOVEFUNC_H

#include "Game/Math/Geometry.h"
#include "layout_check.h"

/* EnemyMoveFunc is the original RTTI name. The method types and qualifiers are inferred.
 * There is no virtual destructor.
 *
 * In USA (GUPE8P), the vtable at 0x8053A500 uses GunSoldierAI's copy of slot 0x10, GunRobot's
 * IsOnGround (0x8019588C) and EggPawn's copies of slots 0x24, 0x2C and 0x30. The remaining
 * seven methods follow the static initializer in Enemy.cpp. */
class EnemyMoveFunc {
  public:
    /* 0x08 */ virtual void SetupMovement() {}
    /* 0x0C */ virtual void UpdateMovement(float deltaTime) {}
    /* PlayerCharaColli also tests flag 0x20 to detect a lethal surface.
     * IsOverDeadlyGround reports the flag even when the enemy is high above the surface. */
    /* 0x10 */ virtual bool IsOnDeadlyGround() {
        return false;
    }
    /* 0x14 */ virtual bool IsOverDeadlyGround() {
        return false;
    }
    /* 0x18 */ virtual bool IsOnGround() {
        return false;
    }
    /* 0x1C */ virtual bool IsTouchingWall() {
        return false;
    }
    /* 0x20 */ virtual bool IsFlyer() {
        return false;
    }
    /* 0x24 */ virtual float fn_8017B5A0() {
        return 0.0f;
    }
    /* 0x28 */ virtual float GetGroundHeight() {
        return 0.0f;
    }
    /* 0x2C */ virtual unsigned int GetGroundKind() {
        return 0;
    }
    /* 0x30 */ virtual const Vector3 *GetGroundNormal() {
        return 0;
    }
    /* 0x34 */ virtual void StartKnockback() {}
};
CHECK_SIZEOF(EnemyMoveFunc, 0x4);

#endif
