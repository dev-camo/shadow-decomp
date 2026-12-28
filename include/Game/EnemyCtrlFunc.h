#ifndef GAME_ENEMYCTRLFUNC_H
#define GAME_ENEMYCTRLFUNC_H

#include "Game/Geometry.h"
#include "layout_check.h"

/* Original RTTI name. The method and member names are inferred. The vptr follows
 * 0x18 bytes of data. There is no virtual destructor.
 *
 * The base returns its own target position and rotation and copies the position for GetAimPosition.
 * GetTargetYaw returns zero. EnemyBaseAI uses the nearest player for position and aim, but player
 * one for rotation and yaw. With no such player it uses the enemy's own position or rotation.
 *
 * The callers pass the time step and aim radius in f1. EnemyBaseAI reads both. The yaw also
 * returns in f1. */
class EnemyCtrlFunc {
  public:
    /* The constructor (USA (GUPE8P) 0x8019B370) stores the vtable and three zeros at 0xC. It
     * leaves m_targetPosition untouched. The default controller has static storage. */
    EnemyCtrlFunc();

    /* 0x00 */ Vector3 m_targetPosition;
    /* 0x0C */ Angle3 m_targetRotation;

    virtual void SetupCtrl();       // 0x08
    virtual void UpdateCtrl(float); // 0x0C
    // GetTargetPosition and ResetCtrl are defined in the class. EggPawn's copies follow their
    // first callers (USA 0x8017C3C8 and 0x8017C680). The vtable at 0x8053A4DC lists them.
    virtual const Vector3 &GetTargetPosition() { // 0x10
        return m_targetPosition;
    }
    virtual const Angle3 &GetTargetRotation(); // 0x14
    virtual float GetTargetYaw();              // 0x18
    /* Defined in the class: the DOL keeps the GunRobot file's copy (0x80196628, USA). */
    virtual Vector3 GetAimPosition(float) { // 0x1C
        return m_targetPosition;
    }
    virtual void ResetCtrl() {} // 0x20
};
CHECK_OFFSETOF(EnemyCtrlFunc, m_targetRotation, 0xC);
CHECK_SIZEOF(EnemyCtrlFunc, 0x1C);

#endif
