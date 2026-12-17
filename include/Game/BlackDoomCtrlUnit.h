#ifndef GAME_BLACKDOOMCTRLUNIT_H
#define GAME_BLACKDOOMCTRLUNIT_H

#include "Game/AttackCallbackContainer.h"
#include "Game/BlackDoomVarParam.h"
#include "Game/BossCtrlUnit.h"
#include "Game/EffectElement.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpClump;
struct RwFrame;
struct _stMtnPlayWork;
struct Unk801A35ACParameters;
class Unk80015A7C;

/* The control units of the BLACK_DOOM boss (class names and bases from RTTI). Except where noted,
 * the constructors and destructors are defined in the boss's control-unit file, which starts at
 * 0x8027F248; the parameter types are inferred from the boss task, which passes its
 * BlackDoomVarParam. */

/* The base of the boss's units. The constructor (0x8027F56C) keeps param at 0x8. When it
 * constructs the virtual base itself, it passes the word at 0x8 before storing param there; every
 * unit the boss creates constructs the virtual base itself, so that path is never taken. */
class BlackDoomCtrlUnit : public virtual BossCtrlUnit {
  public:
    BlackDoomCtrlUnit(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit();

    /* 0x08 */ BlackDoomVarParam *m_blackDoomParam;
};
CHECK_SIZEOF(BlackDoomCtrlUnit, 0x1C);

/* Constructor at 0x802822F8. */
class BlackDoomCtrlUnit_AttackCallback : public BlackDoomCtrlUnit, public AttackCallbackContainer {
  public:
    BlackDoomCtrlUnit_AttackCallback(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_AttackCallback();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_AttackCallback, 0x20);

/* Constructor at 0x8028284C. */
class BlackDoomCtrlUnit_GetStatus : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_GetStatus(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_GetStatus();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_GetStatus, 0x1C);

/* Constructor at 0x80281EEC. */
class BlackDoomCtrlUnit_Move : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_Move(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_Move();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_Move, 0x1C);

/* Constructor at 0x80281488. */
class BlackDoomCtrlUnit_FixLookCharCamera : public BlackDoomCtrlUnit,
                                            public BossCtrlUnit_FixLookCharCamera {
  public:
    BlackDoomCtrlUnit_FixLookCharCamera(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_FixLookCharCamera();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_FixLookCharCamera, 0x4C);

/* The constructor is inline; the linker keeps the copy in the BLACK_DOOM unit (0x802833BC). */
class BlackDoomCtrlUnit_CheckMotionAttribute : public BlackDoomCtrlUnit,
                                               public BossCtrlUnit_CheckMotionAttribute {
  public:
    BlackDoomCtrlUnit_CheckMotionAttribute(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param), BossCtrlUnit_CheckMotionAttribute(param) {}
    virtual ~BlackDoomCtrlUnit_CheckMotionAttribute();
    virtual bool Update(float arg);
    virtual void OnMotionEvent(u16 id, void *payload);
};
CHECK_SIZEOF(BlackDoomCtrlUnit_CheckMotionAttribute, 0x24);

/* Constructor at 0x8027F3C4. It keeps a clone of resource 7 of resource key 0x16 at 0xC and, when
 * the clone exists, its animation player at 0x10 (only when the variables' word at 0x3C is set)
 * and its render parameters at 0x14 (behaviour and member names inferred). */
class BlackDoomCtrlUnit_DispAura : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_DispAura(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_DispAura();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ Unk80015A7C *field_0x10;
    /* 0x14 */ Unk801A35ACParameters *field_0x14;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_DispAura, 0x28);

/* Constructor at 0x8027F770. It keeps a clone of resource 6 of resource key 0x16 at 0xC and, when
 * the clone exists, the clone's frame (its word at 0x4) at 0x10 and its render parameters at 0x14
 * (behaviour and member names inferred). */
class BlackDoomCtrlUnit_DispEye : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_DispEye(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_DispEye();
    virtual bool Update(float arg);

    /* 0x0C */ RpClump *m_clump;
    /* 0x10 */ RwFrame *m_frame;
    /* 0x14 */ Unk801A35ACParameters *field_0x14;
};
CHECK_SIZEOF(BlackDoomCtrlUnit_DispEye, 0x28);

/* An alter ego of the boss (constructor 0x802C0B2C, in a separate file). The constructor takes the
 * next slot of BlackDoomVarParam::m_alterEgos while fewer than lbl_805F81E8 are in use and keeps
 * its index at 0xC (-1 when none is free, then it does nothing else). Otherwise it clones the
 * resource of key 0x16 whose index is the first word of the boss's parameter table, and creates
 * the clone's render parameters, the motion named by the table's second word and an animation
 * player for them (behaviour and member names inferred). */
class BlackDoomCtrlUnit_AlterEgo : public BlackDoomCtrlUnit {
  public:
    BlackDoomCtrlUnit_AlterEgo(BlackDoomVarParam *param);
    virtual ~BlackDoomCtrlUnit_AlterEgo();
    virtual bool Update(float arg);

    /* 0x0C */ s32 m_slot;
    /* 0x10 */ u8 field_0x10[0x14 - 0x10]; /* unknown */
    /* 0x14 */ RpClump *m_clump;
    /* 0x18 */ Unk801A35ACParameters *field_0x18;
    /* 0x1C */ _stMtnPlayWork *field_0x1C; /* the motion fn_8041B908 returns */
    /* 0x20 */ Unk80015A7C *field_0x20;
    /* 0x24 */ u8 field_0x24[0x28 - 0x24]; /* unknown */
    /* 0x28 */ Fn8040Vector3 field_0x28[5];
    /* 0x64 */ boost::weak_ptr<Effect::System::EffectElement> field_0x64[5];
    /* 0x8C */ u8 field_0x8C[0x9C - 0x8C]; /* unknown */
};
CHECK_SIZEOF(BlackDoomCtrlUnit_AlterEgo, 0xAC);

#endif
