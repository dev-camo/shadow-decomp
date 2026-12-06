#ifndef GAME_BLACKBULL0210CTRLUNIT_H
#define GAME_BLACKBULL0210CTRLUNIT_H

#include "Game/BlackBull0412CtrlUnit.h"
#include "Game/BossCtrlUnit.h"
#include "layout_check.h"

/* Partial layout of BlackBull0210VarParam (name from RTTI; extends BlackBullVarParam). */
class BlackBull0210VarParam : public BlackBullVarParam {};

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

/* Selects and blends movement motions from field_0x44 offsets based on field_0x118 (radians,
 * compared against field_0x88 and field_0xE0 in degrees) and motion flags, after clearing
 * fn_8006F754()->field_0xC. Update requires non-null fn_8006F754(), m_blackBull0210Param, and
 * m_blackBull0210Param->field_0x3C. */
class BlackBull0210CtrlUnit_MoveMotion : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210CtrlUnit_MoveMotion(BlackBull0210VarParam *param);
    virtual ~BlackBull0210CtrlUnit_MoveMotion();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210CtrlUnit_MoveMotion, 0x20);

/* Configures BossCtrlUnit_FixLookCharCamera defaults in its constructor and checks field_0x15C
 * against field_0xF4 / field_0xF8 and field_0x154 against m_charInfo->m_position.y in
 * fn_80291514. fn_80291514 requires non-null m_blackBull0210Param (and non-null m_charInfo when
 * field_0x15C < field_0xF4). */
class BlackBull0210CtrlUnit_FixLookCharCamera : public BlackBull0210CtrlUnit,
                                                public BossCtrlUnit_FixLookCharCamera {
  public:
    BlackBull0210CtrlUnit_FixLookCharCamera(BlackBull0210VarParam *param);
    virtual ~BlackBull0210CtrlUnit_FixLookCharCamera();
    virtual bool Update(float arg);
    virtual bool fn_80291514();
};
CHECK_SIZEOF(BlackBull0210CtrlUnit_FixLookCharCamera, 0x50);

#endif
