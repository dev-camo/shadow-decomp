#ifndef GAME_BOSSVARPARAM_H
#define GAME_BOSSVARPARAM_H

#include "Game/AttackLevel.h"
#include "Game/BossCharInfo.h"
#include "Game/CullingGroup.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class BossCtrlUnit;
class BossRender;
class UnkBossCharaColliImpl_8017956C;
class UnkBossTargetImpl_8017B218;
class UnkSphere_80035CEC;
struct RpClump;
struct MaterialParam;
struct _stMtnPlayWork;
template <class T> class UnkPtrList_80028B30;

/* The parameter tables that a boss's Init stores in BossVarParam::m_paramTable (type names are
 * placeholders; member names are inferred from BossCharaColli, BossMotion, BossRender and
 * BossTarget). */

/* An entry of the shape list that a record points to. The reader at 0x800C3778 walks the list in
 * steps of 0x10 bytes and stops at the entry whose word at 0x4 is null. It passes each entry to
 * CharaColliBase::fn_80037668 (0x800C378C), so the entry has the layout of UnkRangeDesc_80037668
 * (Game/UnkRangeDesc_80037668.h); the two types are not merged yet. */
struct UnkBossParamRecordData {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ UnkSphere_80035CEC *field_0x4;
    /* 0x08 */ s32 field_0x8;
    /* 0x0C */ s32 field_0xC;
};
CHECK_SIZEOF(UnkBossParamRecordData, 0x10);

/* A collision object of a boss (placeholder name; the members' names are inferred). Its shape is
 * the list ranges or the entry collisionDataIndex of the boss's archive; the list of records ends
 * with one that has neither (ranges == 0 && collisionDataIndex == -1). The members from damage on
 * go to its CharaColliAttack. */
struct UnkBossParamRecord {
    /* 0x00 */ const UnkBossParamRecordData *ranges;
    /* 0x04 */ s32 collisionDataIndex;
    /* 0x08 */ s32 cullingGroup;
    /* 0x0C */ float damage;
    /* 0x10 */ AttackLevel strength;
    /* 0x14 */ s32 kindFlags;
    /* 0x18 */ bool canAttack;
    /* 0x1C */ AttackLevel defense;
    /* 0x20 */ bool canBeHit;
};
CHECK_SIZEOF(UnkBossParamRecord, 0x24);

/* An entry of the list at UnkBossParamTable::targets (placeholder type name; member names
 * inferred). The constructor of the BossTarget task's object (0x8017B218) walks the list in steps
 * of 0xC bytes and stops at a null list or at the entry whose flags word is 0. */
struct UnkBossParamRecord2 {
    /* 0x00 */ u32 flags;
    /* 0x04 */ s32 nodeId;
    /* 0x08 */ Vector3 *offset;
};
CHECK_SIZEOF(UnkBossParamRecord2, 0xC);

/* The optional record at UnkBossParamTable::pushSphere (null-tested at 0x80179118; placeholder
 * type name, member names inferred): a sphere's centre and radius. BossCharaColli transforms
 * *center by the boss's matrix (0x8017917C) and passes the result and radius (0x80179198) to the
 * UnkSphere_80021C04 constructor; the HEAVY_DOG_0410 unit's record is an 8-byte object in
 * .sdata. */
struct UnkBossParamRecord3 {
    /* 0x00 */ Vector3 *center;
    /* 0x04 */ float radius;
};
CHECK_SIZEOF(UnkBossParamRecord3, 0x8);

/* Resource indices and collision/target tables for a boss (placeholder type name; member names
 * inferred from BossRender, BossMotion, BossCharaColli and BossTarget). */
struct UnkBossParamTable {
    /* 0x00 */ s32 modelIndex;
    /* 0x04 */ s32 boneIndex;
    /* 0x08 */ s32 motionIndex;
    /* 0x0C */ s32 firstMotionNumber;
    /* 0x10 */ s32 playerCount;
    /* 0x14 */ UnkBossParamRecord *collisions;
    /* 0x18 */ UnkBossParamRecord2 *targets;
    /* Optional (null-tested at 0x80179118). */
    /* 0x1C */ UnkBossParamRecord3 *pushSphere;
};
CHECK_SIZEOF(UnkBossParamTable, 0x20);

/* BossVarParam (class name from RTTI): the state that a boss task (BossRootTask) shares with its
 * control units. The layout comes from its constructor (0x802332D4); member names are inferred
 * from their uses in BossRootTask, BossCtrl, BossMotion, BossRender, BossCharaColli, BossTarget
 * and the boss control units. */
struct BossVarParam {
    /* Inline: the copy the linker keeps (USA (GUPE8P) 0x802332D4) is in BlackBull0210.cpp, the
     * first boss file that builds one. */
    BossVarParam()
        : m_fullHp(100.0f), m_mode(0), m_prevMode(0), m_nextMode(0), m_damageDisabled(0),
          m_invincible(0), m_battleActive(1), m_fadeOut(0), m_charInfo(), m_battleTime(0.0f),
          m_clump(0), m_materialParam(0), m_render(0), m_motion(0), field_0x40(1.0f),
          m_modelOffset(g_zeroVector), m_charaColli(0), m_pushRatioX(1.0f), m_pushRatioY(1.0f),
          m_pushRatioZ(1.0f), m_bossTarget(0), m_ctrlUnits(0), m_effectLaunchInfo() {}
    /* Inline (the copy the linker keeps is 0x80232440), which is why the boss units emit
     * BossVarParam's RTTI name ahead of the derived class's. */
    virtual ~BossVarParam() {}

    /* Wraps unit in a shared pointer and adds it to the control unit list m_ctrlUnits (behaviour
     * and name inferred). */
    void AddCtrlUnit(BossCtrlUnit *unit);

    /* 0x04 */ UnkBossParamTable *m_paramTable; /* not set by the constructor */
    /* 0x08 */ float m_fullHp;
    /* The next three words are used by BossModeCtrlUnit::Update (0x802925A0) as the current,
     * previous and requested mode (the word "mode" is inferred from the class names). When Update
     * has a unit, it calls the unit's Update unless m_nextMode is already non-zero; if m_nextMode
     * is then non-zero, it deletes the unit and copies m_mode to m_prevMode. Only this path copies
     * the previous mode. When Update has no unit (from the start or after that deletion), it moves
     * m_nextMode to m_mode, even when it is zero, clears m_nextMode and passes the value to
     * CreateUnit. If m_nextMode is non-zero after CreateUnit, it deletes the new unit and takes
     * the no-unit path again, without the copy. BossRootTask::Update also writes m_nextMode: once
     * its initialization is complete (it can complete in the same call) and it has an owner, it
     * stores 2 there when m_mode is 1 (on the branch where SetAdapter::IsEditing returns 0, which
     * is always). */
    /* 0x0C */ s32 m_mode;
    /* 0x10 */ s32 m_prevMode;
    /* 0x14 */ s32 m_nextMode;
    /* When it changes, BossCharaColli updates each probe's CharaColliAttack (m_damageEnabled is
     * cleared while non-zero and restored to record->canBeHit when zero; m_attackEnabled follows
     * m_battleActive). BossTarget clears target flag 1 while non-zero and sets it when zero. */
    /* 0x18 */ u8 m_damageDisabled;
    /* When non-zero, the damage callbacks that check this flag reply ATTACK_RESULT_BLOCKED without
     * taking HP; only the constructor writes it (0). */
    /* 0x19 */ u8 m_invincible;
    /* Non-zero during active play (cleared during opening, half-HP and death event modes).
     * Controls boss camera/timer units, BossCharaColli attack enablement (when m_damageDisabled
     * changes) and per-boss active checks. */
    /* 0x1A */ u8 m_battleActive;
    /* When set, BossRender lowers m_alpha and removes the clump if the result falls below zero.
     * BossCtrlUnit_Shadow suppresses the shadow. */
    /* 0x1B */ u8 m_fadeOut;
    /* 0x1C */ boost::shared_ptr<BossCharInfo> m_charInfo;
    /* 0x24 */ float m_hp; /* not set by the constructor */
    /* 0x28 */ float m_battleTime;
    /* The BossRender task's object stores the next two (0x8017AC38, 0x8017AC44). */
    /* 0x2C */ RpClump *m_clump;
    /* 0x30 */ MaterialParam *m_materialParam;
    /* A task constructed at 0x8017A880 (class BossRender from RTTI, with Task as its base; task
     * name "Render"). */
    /* 0x34 */ BossRender *m_render;
    /* Not set by the constructor. The BossRender task's object sets it to 1 when it has created
     * the clump at m_clump (0x8017ABF8). While the object has its parameters (the pointer it also
     * stores at m_materialParam), each of its updates subtracts the update's argument when
     * m_fadeOut is non-zero, setting a result below 0 to 0, and adds it otherwise, setting a
     * result above 1 to 1, and copies the result to the parameters' alpha. */
    /* 0x38 */ float m_alpha;
    /* 0x3C */ _stMtnPlayWork *m_motion; /* stMtnCreatePlayWork's result (0x8017A704) */
    /* 0x40 */ float field_0x40;         /* initialized to 1.0f; never read or written elsewhere */
    /* Not set by the constructor. BossMotion sets it to GetMotionId - firstMotionNumber; mode
     * units pass m_motionIdBase + n, as a 16-bit motion id, to stMtnRequestSingleMotion with
     * m_motion. The signedness is inferred. */
    /* 0x44 */ s32 m_motionIdBase;
    /* 0x48 */ Vector3 m_modelOffset;
    /* The object of the BossCharaColli task, which stores itself here (0x801797E4). */
    /* 0x54 */ UnkBossCharaColliImpl_8017956C *m_charaColli;
    /* Push-out scale factors applied by BossCharaColli::Update along x, y and z. */
    /* 0x58 */ float m_pushRatioX;
    /* 0x5C */ float m_pushRatioY;
    /* 0x60 */ float m_pushRatioZ;
    /* The object of the BossTarget task, which stores itself here (0x8017B2B8). */
    /* 0x64 */ UnkBossTargetImpl_8017B218 *m_bossTarget;
    /* The control unit list of BossCtrl's object, which stores its address here (0x8017A13C) and
     * clears it in its destructor (0x80179FE0). */
    /* 0x68 */ UnkPtrList_80028B30<BossCtrlUnit> *m_ctrlUnits;
    /* The pointee type is inferred: boss code converts this pointer to a shared pointer to
     * EffectLaunchInfo for EffectManager::Create, and each boss's Init copies the shared launcher
     * (g_bossEffectLaunchInfo) into it. */
    /* 0x6C */ boost::shared_ptr<SonicteamUSA::System::Effect::EffectLaunchInfoUSA>
        m_effectLaunchInfo;
};
CHECK_SIZEOF(BossVarParam, 0x74);

#endif
