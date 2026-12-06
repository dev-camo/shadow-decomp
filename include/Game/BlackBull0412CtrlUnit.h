#ifndef GAME_BLACKBULL0412CTRLUNIT_H
#define GAME_BLACKBULL0412CTRLUNIT_H

#include "Game/BossCtrlUnit.h"
#include "Game/BossVarParam.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Partial layout of BlackBullVarParam / BlackBull0412VarParam (names inferred from
 * BlackBullCtrlUnit and BlackBull0412CtrlUnit) covering fields accessed by
 * BlackBull0412CtrlUnit.cpp. */
class BlackBullVarParam : public BossVarParam {
  public:
    /* 0x074 */ u8 field_0x74[0x88 - 0x74];
    /* 0x088 */ float field_0x88;
    /* 0x08C */ u8 field_0x8C[0xB0 - 0x8C];
    /* 0x0B0 */ float field_0xB0;
    /* 0x0B4 */ u8 field_0xB4[0xE0 - 0xB4];
    /* 0x0E0 */ float field_0xE0;
    /* 0x0E4 */ u8 field_0xE4[0xF4 - 0xE4];
    /* 0x0F4 */ float field_0xF4;
    /* 0x0F8 */ float field_0xF8;
    /* 0x0FC */ u8 field_0xFC[0x118 - 0xFC];
    /* 0x118 */ float field_0x118;
    /* 0x11C */ u8 field_0x11C[0x120 - 0x11C];
    /* 0x120 */ u8 field_0x120;
    /* 0x121 */ u8 field_0x121;
    /* 0x122 */ u8 field_0x122[0x154 - 0x122];
    /* 0x154 */ float field_0x154;
    /* 0x158 */ u8 field_0x158[0x15C - 0x158];
    /* 0x15C */ float field_0x15C;
};
CHECK_OFFSETOF(BlackBullVarParam, field_0x88, 0x88);
CHECK_OFFSETOF(BlackBullVarParam, field_0xB0, 0xB0);
CHECK_OFFSETOF(BlackBullVarParam, field_0xE0, 0xE0);
CHECK_OFFSETOF(BlackBullVarParam, field_0xF4, 0xF4);
CHECK_OFFSETOF(BlackBullVarParam, field_0xF8, 0xF8);
CHECK_OFFSETOF(BlackBullVarParam, field_0x118, 0x118);
CHECK_OFFSETOF(BlackBullVarParam, field_0x120, 0x120);
CHECK_OFFSETOF(BlackBullVarParam, field_0x121, 0x121);
CHECK_OFFSETOF(BlackBullVarParam, field_0x154, 0x154);
CHECK_OFFSETOF(BlackBullVarParam, field_0x15C, 0x15C);

class BlackBull0412VarParam : public BlackBullVarParam {};

/* Original RTTI names (BlackBullCtrlUnit, BlackBull0412CtrlUnit,
 * BlackBull0412CtrlUnit_MoveMotion, BlackBull0412CtrlUnit_FixLookCharCamera). Parameter pointers
 * are borrowed from the caller and must remain valid for the unit's lifetime. */
class BlackBullCtrlUnit : public virtual BossCtrlUnit {
  public:
    /* The native constructor copy reads m_blackBullParam (offset 0x8) on its virtual-base
     * construction branch before storing param at offset 0x8 afterward. All recovered concrete
     * constructors (BlackBull0210CtrlUnit, BlackBull0412CtrlUnit, and their MoveMotion and
     * FixLookCharCamera derivatives) initialize the virtual base BossCtrlUnit(param) directly and
     * invoke this constructor only as a base subobject (skipping the virtual-base branch and
     * storing param into m_blackBullParam); constructing a standalone BlackBullCtrlUnit directly
     * would pass an uninitialized m_blackBullParam to BossCtrlUnit. */
    BlackBullCtrlUnit(BlackBullVarParam *param)
        : BossCtrlUnit(m_blackBullParam), m_blackBullParam(param) {}
    virtual ~BlackBullCtrlUnit() {}

    /* 0x08 */ BlackBullVarParam *m_blackBullParam;
};
CHECK_SIZEOF(BlackBullCtrlUnit, 0x1C);

class BlackBull0412CtrlUnit : public BlackBullCtrlUnit {
  public:
    BlackBull0412CtrlUnit(BlackBull0412VarParam *param);
    virtual ~BlackBull0412CtrlUnit();

    /* 0x0C */ BlackBull0412VarParam *m_blackBull0412Param;
};
CHECK_SIZEOF(BlackBull0412CtrlUnit, 0x20);

/* Selects and blends movement motions from field_0x44 offsets based on field_0x118 (radians,
 * compared against field_0x88 and field_0xE0 in degrees) and motion flags. Update requires
 * non-null m_blackBull0412Param and m_blackBull0412Param->field_0x3C. */
class BlackBull0412CtrlUnit_MoveMotion : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412CtrlUnit_MoveMotion(BlackBull0412VarParam *param);
    virtual ~BlackBull0412CtrlUnit_MoveMotion();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412CtrlUnit_MoveMotion, 0x20);

/* Updates BossCtrlUnit_FixLookCharCamera fields (field_0x8, field_0xC, field_0x18) from a
 * three-state selector (field_0x40) driven by field_0x154 and field_0x15C vs field_0xB0.
 * fn_80291514 requires non-null m_blackBull0412Param. */
class BlackBull0412CtrlUnit_FixLookCharCamera : public BlackBull0412CtrlUnit,
                                                public BossCtrlUnit_FixLookCharCamera {
  public:
    BlackBull0412CtrlUnit_FixLookCharCamera(BlackBull0412VarParam *param);
    virtual ~BlackBull0412CtrlUnit_FixLookCharCamera();
    virtual bool Update(float arg);
    virtual bool fn_80291514();

    /* 0x40 */ s32 field_0x40;
};
CHECK_SIZEOF(BlackBull0412CtrlUnit_FixLookCharCamera, 0x54);

#endif
