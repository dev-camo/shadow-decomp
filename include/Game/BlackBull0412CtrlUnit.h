#ifndef GAME_BLACKBULL0412CTRLUNIT_H
#define GAME_BLACKBULL0412CTRLUNIT_H

#include "Game/BossCtrlUnit.h"
#include "Game/BossVarParam.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Partial layout of BlackBullVarParam / BlackBull0412VarParam (names inferred from
 * BlackBullCtrlUnit and BlackBull0412CtrlUnit) covering fields accessed by
 * BlackBull0412CtrlUnit.cpp. */
class BlackBullVarParam : public BossVarParam {
  public:
    /* Out of line in BlackBull0210.cpp (0x80232D90 in USA). */
    BlackBullVarParam();
    virtual ~BlackBullVarParam() {}

    /* 0x074 */ float field_0x74;
    /* 0x078 */ float field_0x78;
    /* 0x07C */ float field_0x7C;
    /* 0x080 */ float field_0x80;
    /* 0x084 */ float field_0x84;
    /* 0x088 */ float field_0x88;
    /* 0x08C */ float field_0x8C;
    /* 0x090 */ float field_0x90;
    /* 0x094 */ int field_0x94;
    /* 0x098 */ s32 field_0x98; // set to 3 with a word store; the type is inferred
    /* 0x09C */ float field_0x9C;
    /* 0x0A0 */ float field_0xA0;
    /* 0x0A4 */ float field_0xA4;
    /* 0x0A8 */ float field_0xA8;
    /* 0x0AC */ float field_0xAC;
    /* 0x0B0 */ float field_0xB0;
    /* 0x0B4 */ float field_0xB4;
    /* 0x0B8 */ float field_0xB8;
    /* 0x0BC */ float field_0xBC;
    /* 0x0C0 */ float field_0xC0;
    /* 0x0C4 */ s32 field_0xC4; // set to 3 with a word store; the type is inferred
    /* 0x0C8 */ float field_0xC8;
    /* 0x0CC */ float field_0xCC;
    /* 0x0D0 */ float field_0xD0;
    /* 0x0D4 */ float field_0xD4;
    /* 0x0D8 */ float field_0xD8;
    /* 0x0DC */ float field_0xDC;
    /* 0x0E0 */ float field_0xE0;
    /* 0x0E4 */ float field_0xE4;
    /* 0x0E8 */ float field_0xE8;
    /* 0x0EC */ float field_0xEC;
    /* 0x0F0 */ float field_0xF0;
    /* 0x0F4 */ float field_0xF4;
    /* 0x0F8 */ float field_0xF8;
    /* 0x0FC */ Fn8040Vector3 field_0xFC;
    /* 0x108 */ Fn8040Vector3 field_0x108;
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
    /* 0x128 */ Fn8040Vector3 field_0x128;
    /* 0x134 */ float field_0x134;
    /* 0x138 */ Fn8040Vector3 field_0x138;
    /* 0x144 */ Fn8040Vector3 field_0x144;
    /* 0x150 */ Fn8040Vector3 field_0x150;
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
CHECK_OFFSETOF(BlackBullVarParam, field_0x88, 0x88);
CHECK_OFFSETOF(BlackBullVarParam, field_0xB0, 0xB0);
CHECK_OFFSETOF(BlackBullVarParam, field_0xE0, 0xE0);
CHECK_OFFSETOF(BlackBullVarParam, field_0xF4, 0xF4);
CHECK_OFFSETOF(BlackBullVarParam, field_0xF8, 0xF8);
CHECK_OFFSETOF(BlackBullVarParam, field_0x118, 0x118);
CHECK_OFFSETOF(BlackBullVarParam, field_0x120, 0x120);
CHECK_OFFSETOF(BlackBullVarParam, field_0x121, 0x121);
CHECK_OFFSETOF(BlackBullVarParam, field_0x150, 0x150);
CHECK_OFFSETOF(BlackBullVarParam, field_0x15C, 0x15C);

/* The BlackBull0412 boss's own tuning values, set by its constructor (USA (GUPE8P) 0x80243BC4).
 * Placeholder name: the original type name is unknown. */
struct UnkBlackBull0412Params_80243BC4 {
    UnkBlackBull0412Params_80243BC4();

    /* 0x00 */ float field_0x0;
    /* 0x04 */ float field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* The points that BlackBull0412ModeCtrlUnit_ATK_CHARGE's two attack probes follow, in the
     * frames of its motion callback's model nodes. */
    /* 0x10 */ Fn8040Vector3 field_0x10;
    /* 0x1C */ Fn8040Vector3 field_0x1C;
    /* 0x28 */ float field_0x28;
};
CHECK_SIZEOF(UnkBlackBull0412Params_80243BC4, 0x2C);

class BlackBull0412VarParam : public BlackBullVarParam {
  public:
    BlackBull0412VarParam();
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
    BlackBull0412CtrlUnit(BlackBull0412VarParam *param);
    virtual ~BlackBull0412CtrlUnit();

    /* 0x0C */ BlackBull0412VarParam *m_blackBull0412Param;
};
CHECK_SIZEOF(BlackBull0412CtrlUnit, 0x20);

/* Inline: the original emits this destructor as a copy generated with its first use in
 * Game/BlackBull0412.cpp, which also places its vtable before the variables' one. */
inline BlackBull0412CtrlUnit::~BlackBull0412CtrlUnit() {}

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
