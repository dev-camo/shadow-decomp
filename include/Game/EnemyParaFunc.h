#ifndef GAME_ENEMYPARAFUNC_H
#define GAME_ENEMYPARAFUNC_H

#include "Game/EnemyGroup.h"
#include "layout_check.h"

/* Original type name unknown. The parameter setters retain a borrowed pointer to
 * an immutable per-enemy record; the record layout is not needed here. */
struct UnkEnemyParaData_8017B8E4;

/* One row per EnemyKind. The names and grouping are inferred from the parameter query
 * and its callers. */
struct EnemyDimensions {
    /* 0x00 */ float radius; /* Wall probe and fallback collision sphere. */
    /* 0x04 */ float height;
    /* 0x08 */ float groundProbeOffsetY;
    /* 0x0C */ float wallSphereOffsetY; /* Used when the center node is missing. */
    /* 0x10 */ float shadowWidth;
    /* 0x14 */ float shadowLength;
};
CHECK_SIZEOF(EnemyDimensions, 0x18);

/* StartKnockback scales the horizontal direction by speed and gravity by verticalScale.
 * The names and the grouping into a record are inferred. */
struct EnemyKnockbackParams {
    /* 0x00 */ float speed;
    /* 0x04 */ float verticalScale;
    /* 0x08 */ float field_0x08;
};
CHECK_SIZEOF(EnemyKnockbackParams, 0x0C);

/* EnemyTarget uses the node's translation as the target position. A negative node id
 * leaves that slot empty. The names are inferred. */
struct EnemyTargetDesc {
    /* 0x00 */ int nodeId;
    /* 0x04 */ unsigned int flags; /* bits of Target::Status */
};
CHECK_SIZEOF(EnemyTargetDesc, 0x08);

/* EnemyParaFunc is the original RTTI name. The query names and types are inferred from
 * the implementations, the resource tables and the callers.
 *
 * In USA (GUPE8P), the vtable at 0x8053A538 uses seven defaults from files linked before
 * Enemy.cpp. BkWingSmallAI supplies slot 0x20, BkWorm 0x3C, EggPawnAI 0x48, BkSoldierAI
 * 0x4C, 0x54 and 0x58, and BkWingLargeAI 0x60. The default for slot 0x34 follows the turn
 * routine at 0x8019ABF4. The other 20 follow the static initializer in Enemy.cpp. */
class EnemyParaFunc {
  public:
    /* 0x08 */ virtual EnemyGroup GetGroup() const {
        return ENEMY_GROUP_NONE;
    }
    /* 0x0C */ virtual const char *GetArchiveFileName() const {
        return 0;
    }
    /* 0x10 */ virtual const char *GetModelFileName() const {
        return 0;
    }
    /* 0x14 */ virtual const char *GetBoneFileName() const {
        return 0;
    }
    /* 0x18 */ virtual const char *GetMotionFileName() const {
        return 0;
    }
    /* 0x1C */ virtual const EnemyDimensions *GetDimensions() const {
        return 0;
    }
    /* 0x20 */ virtual float GetMoveSpeed() const {
        return 0.0f;
    }
    /* 0x24 */ virtual float fn_8019B494() const {
        return 0.0f;
    }
    /* 0x28 */ virtual float fn_8019B49C() const {
        return 0.0f;
    }
    /* 0x2C */ virtual float fn_8019B4A4() const {
        return 0.0f;
    }
    /* 0x30 */ virtual float fn_8019B4AC() const {
        return 0.0f;
    }
    /* 0x34 */ virtual float GetTurnSpeed() const {
        return 0.0f;
    }
    /* 0x38 */ virtual int GetCollisionDataIndex() const {
        return 0;
    }
    /* The attachment point used for collision, effects and shadows. Depending on the
     * model this can be the root, chest, body or head. */
    /* 0x3C */ virtual int GetCenterNodeId() const {
        return 0;
    }
    /* 0x40 */ virtual void fn_8019B4BC(const UnkEnemyParaData_8017B8E4 *data) {}
    /* 0x44 */ virtual const UnkEnemyParaData_8017B8E4 *fn_8019B4C0() {
        return 0;
    }
    // const is inferred: BkWormBase's override (0x80192B68) matches only with a const this (its
    // first load through this is scheduled above the link-register save).
    /* 0x48 */ virtual int fn_8017E14C() const {
        return -1;
    }
    /* 0x4C */ virtual int fn_8017EE98() {
        return -1;
    }
    /* 0x50 */ virtual int fn_8019B4C8() {
        return -1;
    }
    // const is inferred: BkGiant's override of slot 0x48 (0x80288CD4, USA), which is const,
    // calls this slot through the vtable.
    /* 0x54 */ virtual int fn_8018019C() const {
        return -1;
    }
    /* 0x58 */ virtual int fn_8017FA78() {
        return -1;
    }
    /* 0x5C */ virtual int fn_8019B4D0() const {
        return -1;
    }
    /* 0x60 */ virtual int fn_80180C58() const {
        return -1;
    }
    /* 0x64 */ virtual int fn_8019B4D8() {
        return -1;
    }
    /* 0x68 */ virtual float GetGravity() const {
        return 0.0f;
    }
    /* 0x6C */ virtual float GetMaxHp() const {
        return 0.0f;
    }
    /* 0x70 */ virtual const EnemyKnockbackParams *GetKnockbackParams() const {
        return 0;
    }
    /* 0x74 */ virtual const EnemyTargetDesc *GetTargetDescs() const {
        return 0;
    }
};
CHECK_SIZEOF(EnemyParaFunc, 0x4);

#endif
