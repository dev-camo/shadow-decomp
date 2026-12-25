#ifndef GAME_BLACKBULL0412CTRLUNIT_H
#define GAME_BLACKBULL0412CTRLUNIT_H

#include "Game/BossCtrlUnit.h"
#include "Game/BossVarParam.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The settings of both Black Bull bosses at 0x74 of BlackBullVarParam (placeholder name; the
 * meanings of the values are unknown). In the PS2 release (SLUS-21261) the record has a constructor
 * of its own (0x4FBC00). */
struct UnkBlackBullParams_80232D90 {
    UnkBlackBullParams_80232D90() {
        field_0x0 = 0.55f;
        field_0x4 = 1.2f;
        field_0x8 = 20.0f;
        field_0xC = 1.5f;
        field_0x10 = 1.5f;
        field_0x14 = 10.0f;
        field_0x18 = 5.0f;
        field_0x1C = 0.5f;
        field_0x20 = 500;
        field_0x24 = 3;
        field_0x28 = 3.0f;
        field_0x2C = 2.0f;
        field_0x30 = 200.0f;
        field_0x34 = 10.0f;
        field_0x38 = 0.0f;
        field_0x3C = 80.0f;
        field_0x40 = 300.0f;
        field_0x44 = 200.0f;
        field_0x48 = 15.0f;
        field_0x4C = 40.0f;
        field_0x50 = 3;
        field_0x54 = 80.0f;
        field_0x58 = 20.0f;
        field_0x5C = 180.0f;
        field_0x60 = 700.0f;
        field_0x64 = 50.0f;
        field_0x68 = 280.0f;
        field_0x6C = 30.0f;
        field_0x70 = 40.0f;
        field_0x74 = 10.0f;
        field_0x78 = 5.0f;
        field_0x7C = 30.0f;
        field_0x80 = 100.0f;
        field_0x84 = 500.0f;
    }

    /* 0x00 */ float field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ int field_0x20;
    /* 0x24 */ s32 field_0x24; // set to 3 with a word store; the type is inferred
    /* 0x28 */ float field_0x28;
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* 0x44 */ float field_0x44;
    /* 0x48 */ float field_0x48;
    /* 0x4C */ float field_0x4C;
    /* 0x50 */ s32 field_0x50; // set to 3 with a word store; the type is inferred
    /* 0x54 */ float field_0x54;
    /* 0x58 */ float field_0x58;
    /* 0x5C */ float field_0x5C;
    /* 0x60 */ float field_0x60;
    /* 0x64 */ float field_0x64;
    /* 0x68 */ float field_0x68;
    /* 0x6C */ float field_0x6C;
    /* 0x70 */ float field_0x70;
    /* 0x74 */ float field_0x74;
    /* 0x78 */ float field_0x78;
    /* 0x7C */ float field_0x7C;
    /* 0x80 */ float field_0x80;
    /* 0x84 */ float field_0x84;
};
CHECK_SIZEOF(UnkBlackBullParams_80232D90, 0x88);

/* Partial layout of BlackBullVarParam / BlackBull0412VarParam (names inferred from
 * BlackBullCtrlUnit and BlackBull0412CtrlUnit) covering fields accessed by
 * BlackBull0412CtrlUnit.cpp. */
class BlackBullVarParam : public BossVarParam {
  public:
    BlackBullVarParam() {
        m_charInfo = boost::shared_ptr<BossCharInfo>(new BossCharInfo(0xA8));
        field_0x16C = -31.0f;
        field_0x170 = 1;
        field_0x171 = 1;
        field_0x168 = 0;
        field_0x169 = 0;
        field_0x120 = 0;
        field_0x121 = 0;
        field_0x122 = 0;
        field_0x123 = 1;
        field_0x172 = 0;
        field_0x125 = 0;
        field_0x124 = 0;
        field_0x17C = 0;
        field_0x174 = 0.0f;
        field_0x178 = 0.0f;
        field_0x180 = -1;
        field_0x184 = 0;
    }
    virtual ~BlackBullVarParam() {}

    /* 0x074 */ UnkBlackBullParams_80232D90 m_params;
    /* 0x0FC */ Vector3 field_0xFC;
    /* 0x108 */ Vector3 field_0x108;
    /* 0x114 */ float field_0x114;
    /* 0x118 */ float field_0x118;
    /* 0x11C */ float field_0x11C;
    /* 0x120 */ u8 field_0x120;
    /* 0x121 */ u8 field_0x121;
    /* 0x122 */ u8 field_0x122;
    /* 0x123 */ u8 field_0x123;
    /* 0x124 */ u8 field_0x124;
    /* 0x125 */ u8 field_0x125;
    /* 0x126 */ u8 field_0x126[0x128 - 0x126];
    /* 0x128 */ Vector3 field_0x128;
    /* 0x134 */ float field_0x134;
    /* 0x138 */ Vector3 field_0x138;
    /* 0x144 */ Vector3 field_0x144;
    /* 0x150 */ Vector3 field_0x150;
    /* 0x15C */ float field_0x15C;
    /* 0x160 */ float field_0x160;
    /* 0x164 */ float field_0x164;
    /* 0x168 */ u8 field_0x168;
    /* 0x169 */ u8 field_0x169;
    /* 0x16A */ u8 field_0x16A[0x16C - 0x16A];
    /* 0x16C */ float field_0x16C;
    /* 0x170 */ u8 field_0x170;
    /* 0x171 */ u8 field_0x171;
    /* 0x172 */ u8 field_0x172;
    /* 0x173 */ u8 field_0x173; // not accessed by the decompiled code
    /* 0x174 */ float field_0x174;
    /* 0x178 */ float field_0x178;
    /* The constructor stores 0 at 0x17C and -1 at 0x180 with word stores; the types are
     * inferred. */
    /* 0x17C */ s32 field_0x17C;
    /* 0x180 */ s32 field_0x180;
    /* The payload of motion event 0x5000 (see BlackBullCtrlUnit_CheckMotionAttribute). */
    /* 0x184 */ void *field_0x184;
};
CHECK_SIZEOF(BlackBullVarParam, 0x188);
CHECK_OFFSETOF(BlackBullVarParam, field_0x118, 0x118);
CHECK_OFFSETOF(BlackBullVarParam, field_0x120, 0x120);
CHECK_OFFSETOF(BlackBullVarParam, field_0x121, 0x121);
CHECK_OFFSETOF(BlackBullVarParam, field_0x150, 0x150);
CHECK_OFFSETOF(BlackBullVarParam, field_0x15C, 0x15C);

/* The BlackBull0412 boss's own tuning values, set by its constructor (USA (GUPE8P) 0x80243BC4).
 * Placeholder name: the original type name is unknown. */
struct UnkBlackBull0412Params_80243BC4 {
    UnkBlackBull0412Params_80243BC4()
        : field_0x0(40.0f), field_0x4(95.0f), field_0x8(1000.0f), field_0xC(20.0f),
          field_0x10(-6.0f, 2.0f, 0.0f), field_0x1C(6.0f, 2.0f, 0.0f), field_0x28(15.0f) {}

    /* 0x00 */ float field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* The points that BlackBull0412ModeCtrlUnit_ATK_CHARGE's two attack probes follow, in the
     * frames of its motion callback's model nodes. */
    /* 0x10 */ Vector3 field_0x10;
    /* 0x1C */ Vector3 field_0x1C;
    /* 0x28 */ float field_0x28;
};
CHECK_SIZEOF(UnkBlackBull0412Params_80243BC4, 0x2C);

class BlackBull0412VarParam : public BlackBullVarParam {
  public:
    BlackBull0412VarParam() {}
    virtual ~BlackBull0412VarParam() {}

    /* 0x188 */ UnkBlackBull0412Params_80243BC4 field_0x188;
    /* 0x1B4 */ u8 field_0x1B4[0x1B8 - 0x1B4]; // not accessed by the decompiled code
};
CHECK_SIZEOF(BlackBull0412VarParam, 0x1B8);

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
    BlackBull0412CtrlUnit(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBullCtrlUnit(param), m_blackBull0412Param(param) {}
    virtual ~BlackBull0412CtrlUnit() {}

    /* 0x0C */ BlackBull0412VarParam *m_blackBull0412Param;
};
CHECK_SIZEOF(BlackBull0412CtrlUnit, 0x20);

/* Selects and blends movement motions from field_0x44 offsets based on field_0x118 (radians,
 * compared against m_params.field_0x14 and m_params.field_0x6C in degrees) and motion flags. Update
 * requires non-null m_blackBull0412Param and m_blackBull0412Param->field_0x3C. */
class BlackBull0412CtrlUnit_MoveMotion : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412CtrlUnit_MoveMotion(BlackBull0412VarParam *param);
    virtual ~BlackBull0412CtrlUnit_MoveMotion();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0412CtrlUnit_MoveMotion, 0x20);

/* Updates BossCtrlUnit_FixLookCharCamera fields (field_0x8, field_0xC, field_0x18) from a
 * three-state selector (field_0x40) driven by field_0x154 and field_0x15C vs m_params.field_0x3C.
 * UpdateCondition requires non-null m_blackBull0412Param. */
class BlackBull0412CtrlUnit_FixLookCharCamera : public BlackBull0412CtrlUnit,
                                                public BossCtrlUnit_FixLookCharCamera {
  public:
    BlackBull0412CtrlUnit_FixLookCharCamera(BlackBull0412VarParam *param);
    virtual ~BlackBull0412CtrlUnit_FixLookCharCamera();
    virtual bool Update(float arg);
    virtual bool UpdateCondition();

    /* 0x40 */ s32 field_0x40;
};
CHECK_SIZEOF(BlackBull0412CtrlUnit_FixLookCharCamera, 0x54);

/* BlackBull0412ModeCtrlUnit (class name from RTTI): the BlackBull0412 boss's mode unit. Its
 * Update and CreateUnit are out of line elsewhere. */
class BlackBull0412ModeCtrlUnit : public BlackBull0412CtrlUnit, public BossModeCtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), BossModeCtrlUnit(param) {}
    virtual ~BlackBull0412ModeCtrlUnit();
    virtual bool Update(float arg);
    virtual BossCtrlUnit *CreateUnit(int mode);
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit, 0x2C);

#endif
