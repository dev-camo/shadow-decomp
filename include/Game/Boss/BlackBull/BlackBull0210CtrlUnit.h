#ifndef GAME_BOSS_BLACKBULL_BLACKBULL0210CTRLUNIT_H
#define GAME_BOSS_BLACKBULL_BLACKBULL0210CTRLUNIT_H

#include "Game/Boss/BlackBull/BlackBull0412CtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "layout_check.h"

/* BlackBull0210VarParam (name from RTTI; extends BlackBullVarParam): the variables of the
 * BLACK_BULL_0210 boss. Its size comes from the boss task's allocation (0x1C8 bytes, the variables
 * at 0x38). */
struct BlackBull0210VarParam : public BlackBullVarParam {
    BlackBull0210VarParam() {
        m_waypointIndex = -1;
    }
    virtual ~BlackBull0210VarParam() {}

    /* 0x188 */ u8 field_0x188[0x18C - 0x188]; // not accessed by the decompiled code
    /* Current index (0..7) into g_blackBull0210Waypoints, or -1 initially (name and signedness
     * inferred). */
    /* 0x18C */ s32 m_waypointIndex;
};
CHECK_SIZEOF_GC(BlackBull0210VarParam, 0x190);

/* Original RTTI names (BlackBull0210CtrlUnit, BlackBull0210CtrlUnit_MoveMotion,
 * BlackBull0210CtrlUnit_FixLookCharCamera). Parameter pointers are borrowed from the caller and
 * must remain valid for the unit's lifetime. */
class BlackBull0210CtrlUnit : public BlackBullCtrlUnit {
  public:
    BlackBull0210CtrlUnit(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBullCtrlUnit(param), m_blackBull0210Param(param) {}
    virtual ~BlackBull0210CtrlUnit() {}

    /* 0x0C */ BlackBull0210VarParam *m_blackBull0210Param;
};
CHECK_SIZEOF(BlackBull0210CtrlUnit, 0x20);

/* Selects and blends the flying motions (BKBOSS2C_FLY, _HOVERA to _HOVERC, _TURN and _TURNR of
 * BlackBull0210Motion) based on m_remainingTurn (radians, compared against m_params.turnMotionAngle
 * and m_params.turnHardAngle in degrees) and motion flags, after clearing
 * NpcManager::Instance()->m_canAttack. Update requires non-null NpcManager::Instance(),
 * m_blackBull0210Param, and m_blackBull0210Param->m_motion. */
class BlackBull0210CtrlUnit_MoveMotion : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210CtrlUnit_MoveMotion(BlackBull0210VarParam *param);
    virtual ~BlackBull0210CtrlUnit_MoveMotion();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210CtrlUnit_MoveMotion, 0x20);

/* Configures BossCtrlUnit_FixLookCharCamera defaults in its constructor and checks m_targetDistance
 * against m_params.cameraMinDistance / m_params.cameraMaxDistance and m_playerPosition.y against
 * m_charInfo->m_position.y in UpdateCondition. UpdateCondition requires non-null
 * m_blackBull0210Param (and non-null m_charInfo when m_targetDistance < cameraMinDistance). */
class BlackBull0210CtrlUnit_FixLookCharCamera : public BlackBull0210CtrlUnit,
                                                public BossCtrlUnit_FixLookCharCamera {
  public:
    BlackBull0210CtrlUnit_FixLookCharCamera(BlackBull0210VarParam *param);
    virtual ~BlackBull0210CtrlUnit_FixLookCharCamera();
    virtual bool Update(float arg);
    virtual bool UpdateCondition();
};
CHECK_SIZEOF_GC(BlackBull0210CtrlUnit_FixLookCharCamera, 0x50);
CHECK_SIZEOF_PS2(BlackBull0210CtrlUnit_FixLookCharCamera, 0x60);

/* BlackBull0210ModeCtrlUnit (class name from RTTI): the BlackBull0210 boss's mode unit. Its
 * Update and CreateUnit are out of line elsewhere. */
class BlackBull0210ModeCtrlUnit : public BlackBull0210CtrlUnit, public BossModeCtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param), BossModeCtrlUnit(param) {}
    virtual ~BlackBull0210ModeCtrlUnit();
    virtual bool Update(float arg);
    virtual BossCtrlUnit *CreateUnit(int mode);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit, 0x2C);

#endif
