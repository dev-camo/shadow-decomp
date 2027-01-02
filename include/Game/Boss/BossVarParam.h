#ifndef GAME_BOSS_BOSSVARPARAM_H
#define GAME_BOSS_BOSSVARPARAM_H

#include "Game/Common/AttackLevel.h"
#include "Game/Boss/BossCharInfo.h"
#include "Game/Boss/BossCharaColli.h"
#include "Game/Boss/BossTarget.h"
#include "Game/Common/CullingGroup.h"
#include "Game/Effect/EffectLaunchInfoUSA.h"
#include "Game/Math/Geometry.h"
#include "Game/Collision/RangeDesc.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class BossCtrlUnit;
class BossRender;
struct RpClump;
struct MaterialParam;
struct _stMtnPlayWork;
template <class T> class SharedList;

/* The parameter tables that a boss's Init stores in BossVarParam::m_paramTable (type and member
 * names are inferred from BossCharaColli, BossMotion, BossRender and BossTarget). */

/* A collision object of a boss (type and member names inferred). Its shape is the list ranges
 * (ending with a null shape.data entry) or the entry collisionDataIndex of the boss's archive; the
 * list of records ends with one that has neither (ranges == 0 && collisionDataIndex == -1). The
 * members from damage on go to its CharaColliAttack. */
struct BossCollisionDesc {
    /* 0x00 */ const SonicteamUSA::System::Range::RangeDesc *ranges;
    /* 0x04 */ s32 collisionDataIndex;
    /* Unsigned: the PS2 release (SLUS-21261) loads cullingGroup before ranges for CreateGeneralBone
     * (0x441660 in BossCharaColli::Impl::Impl); with s32 the loads swap. */
    /* 0x08 */ u32 cullingGroup;
    /* 0x0C */ float damage;
    /* 0x10 */ AttackLevel strength;
    /* 0x14 */ s32 kindFlags;
    /* 0x18 */ bool canAttack;
    /* 0x1C */ AttackLevel defense;
    /* 0x20 */ bool canBeHit;
};
CHECK_SIZEOF_GC(BossCollisionDesc, 0x24);

/* An entry of the list at BossParamTable::targets (type and member names inferred). The
 * constructor of the BossTarget task's object (0x8017B218) walks the list in steps of 0xC bytes
 * and stops at a null list or at the entry whose flags word is 0. */
struct BossTargetDesc {
    /* 0x00 */ u32 flags; /* bits of Target::Status */
    /* 0x04 */ s32 nodeId;
    /* 0x08 */ Vector3 *offset;
};
CHECK_SIZEOF(BossTargetDesc, 0xC);

/* The optional record at BossParamTable::pushSphere (null-tested at 0x80179118; type and member
 * names inferred): a sphere's centre and radius. BossCharaColli transforms *center by the boss's
 * matrix (0x8017917C) and passes the result and radius (0x80179198) to the Sphere constructor; the
 * HEAVY_DOG_0410 unit's record is an 8-byte object in .sdata. */
struct BossPushSphereDesc {
    /* 0x00 */ Vector3 *center;
    /* 0x04 */ float radius;
};
CHECK_SIZEOF(BossPushSphereDesc, 0x8);

/* Resource indices and collision/target tables for a boss (type and member names inferred from
 * BossRender, BossMotion, BossCharaColli and BossTarget). */
struct BossParamTable {
    /* 0x00 */ s32 modelIndex;
    /* 0x04 */ s32 boneIndex;
    /* 0x08 */ s32 motionIndex;
    /* 0x0C */ s32 firstMotionNumber;
    /* 0x10 */ s32 playerCount;
    /* 0x14 */ BossCollisionDesc *collisions;
    /* 0x18 */ BossTargetDesc *targets;
    /* Optional (null-tested at 0x80179118). */
    /* 0x1C */ BossPushSphereDesc *pushSphere;
};
CHECK_SIZEOF(BossParamTable, 0x20);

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
          m_modelOffset(g_zeroVector), m_charaColli(0), m_pushRatio(1.0f, 1.0f, 1.0f),
          m_bossTarget(0), m_ctrlUnits(0), m_effectLaunchInfo() {}
    /* Inline (the copy the linker keeps is 0x80232440), which is why the boss units emit
     * BossVarParam's RTTI name ahead of the derived class's. */
    virtual ~BossVarParam() {}

    /* Wraps unit in a shared pointer and adds it to the control unit list m_ctrlUnits (behaviour
     * and name inferred). */
    void AddCtrlUnit(BossCtrlUnit *unit);

    /* Returns the 16-bit motion id for a boss motion number (name inferred). The PS2 releases keep
     * an out-of-line copy (SLUS_212.61 0x004FD570, SLPM_661.66 0x004FD990, SLES_535.42 0x004FDA10,
     * SLKA_253.35 0x004FD9C0) called from the boss mode unit constructors. */
    u16 GetMotionId(int id) const {
        return m_motionIdBase + id;
    }

    /* 0x04 */ BossParamTable *m_paramTable; /* not set by the constructor */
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
    /* BossCharaColli::Impl updates each live attack when this differs from the saved byte.
     * It clears m_damageEnabled when non-zero and restores record->canBeHit when zero.
     * m_attackEnabled follows m_battleActive on the same update. While the boss has a motion,
     * BossTarget::Impl enables its targets when this is zero and disables them otherwise. */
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
    /* BossRender::Impl stores the next two pointers (0x8017AC38, 0x8017AC44). */
    /* 0x2C */ RpClump *m_clump;
    /* 0x30 */ MaterialParam *m_materialParam;
    /* A task constructed at 0x8017A880 (class BossRender from RTTI, with Task as its base; task
     * name "Render"). */
    /* 0x34 */ BossRender *m_render;
    /* BossVarParam leaves this unset. BossRender::Impl sets it to 1 if it creates the clump
     * (0x8017ABF8). With material parameters, Update subtracts the character frame time on
     * fade-out, clamping values below 0 to 0. On fade-in it adds that time, clamping values
     * above 1 to 1. It then copies the result to the material parameters. */
    /* 0x38 */ float m_alpha;
    /* 0x3C */ _stMtnPlayWork *m_motion; /* stMtnCreatePlayWork's result (0x8017A704) */
    /* 0x40 */ float field_0x40;         /* initialized to 1.0f; never read or written elsewhere */
    /* BossVarParam leaves this unset. BossMotion::Impl subtracts firstMotionNumber from the result
     * of ResourceManager::GetMotionId. Mode and control units add the boss-relative motion number
     * through GetMotionId and pass the 16-bit result to stMtnRequestSingleMotion. Unsigned: the
     * PS2 release (SLUS_212.61) loads belowHalfMotion before m_motionIdBase (0x58819C in
     * EggMecaModeCtrlUnit_BELOW_HALF::Update); with s32 the loads swap. */
    /* 0x44 */ u32 m_motionIdBase;
    /* 0x48 */ Vector3 m_modelOffset;
    /* BossCharaColli::Impl sets this pointer (0x801797E4) and clears it on destruction. */
    /* 0x54 */ BossCharaColli::Impl *m_charaColli;
    /* Push-out scale factors applied by BossCharaColli::Impl::Update along x, y and z (Vector3 in
     * the PS2 release (SLUS-21261): BossVarParam::BossVarParam at 0x4FBD98-0x4FBDAC stores 1.0f
     * into 0x70-0x7C after 16-byte alignment padding from m_charaColli at 0x60). */
    /* 0x58 */ Vector3 m_pushRatio;
    /* BossTarget::Impl sets this pointer (0x8017B2B8) and clears it on destruction. */
    /* 0x64 */ BossTarget::Impl *m_bossTarget;
    /* BossCtrl::Impl stores the address of its control unit list here (0x8017A13C) and
     * clears the pointer in its destructor (0x80179FE0). */
    /* 0x68 */ SharedList<BossCtrlUnit> *m_ctrlUnits;
    /* The pointee type is inferred: boss code converts this pointer to a shared pointer to
     * EffectLaunchInfo for EffectManager::Create, and each boss's Init copies the shared launcher
     * (g_bossEffectLaunchInfo) into it. */
    /* 0x6C */ boost::shared_ptr<SonicteamUSA::System::Effect::EffectLaunchInfoUSA>
        m_effectLaunchInfo;
};
CHECK_SIZEOF_GC(BossVarParam, 0x74);

#endif
