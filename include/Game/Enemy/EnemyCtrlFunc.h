#ifndef GAME_ENEMY_ENEMYCTRLFUNC_H
#define GAME_ENEMY_ENEMYCTRLFUNC_H

#include "Game/Math/Geometry.h"
#include "layout_check.h"

/* Original RTTI name. The method and member names are inferred. The vptr follows
 * 0x18 bytes of data. There is no virtual destructor.
 *
 * The base returns references to the stored position and rotation. EnemyBaseAI uses the nearest
 * player for position and aim, but player one for rotation and yaw. With no such player it uses
 * the enemy's own position or rotation. Callers pass the time step and aim radius in f1.
 * EnemyBaseAI reads both and returns the yaw in f1.
 *
 * In USA (GUPE8P), the vtable at 0x8053A4DC uses EggPawn's copies of GetTargetPosition and
 * ResetCtrl (0x8017C3C8 and 0x8017C680) and GunRobot's copy of GetAimPosition (0x80196628).
 * The other four methods follow the static initializer in Enemy.cpp. */
class EnemyCtrlFunc {
  public:
    /* The constructor at 0x8019B370 leaves the position untouched. Angle3's default constructor
     * clears the rotation. The default controller has static storage. */
    /* 0x00 */ Vector3 m_targetPosition;
    /* 0x0C */ Angle3 m_targetRotation;

    virtual void SetupCtrl() {}                  // 0x08
    virtual void UpdateCtrl(float) {}            // 0x0C
    virtual const Vector3 &GetTargetPosition() { // 0x10
        return m_targetPosition;
    }
    virtual const Angle3 &GetTargetRotation() { // 0x14
        return m_targetRotation;
    }
    virtual float GetTargetYaw() { // 0x18
        return 0.0f;
    }
    virtual Vector3 GetAimPosition(float) { // 0x1C
        return m_targetPosition;
    }
    virtual void ResetCtrl() {} // 0x20
};
CHECK_OFFSETOF_GC(EnemyCtrlFunc, m_targetRotation, 0xC);
CHECK_SIZEOF_GC(EnemyCtrlFunc, 0x1C);

#endif
