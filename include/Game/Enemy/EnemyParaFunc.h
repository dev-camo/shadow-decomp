#ifndef GAME_ENEMY_ENEMYPARAFUNC_H
#define GAME_ENEMY_ENEMYPARAFUNC_H

#include "Game/Enemy/EnemyGroup.h"
#include "layout_check.h"

struct MotionSequenceTable;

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
    /* The table is kept as a pointer. */
    /* 0x40 */ virtual void SetMotionTable(const MotionSequenceTable *table) {}
    /* 0x44 */ virtual const MotionSequenceTable *GetMotionTable() {
        return 0;
    }
    /* What an enemy plays while it waits, moves and so on, for EnemyStatFunc::SetMotion: the index
     * of a sequence of its table. The names are inferred from the motions that the enemies' tables
     * have there and from the AI states that ask for them. An enemy without a motion of its own for
     * one of them returns another. */
    // const is inferred: BkWormBase's override (0x80192B68) matches only with a const this (its
    // first load through this is scheduled above the link-register save).
    /* 0x48 */ virtual int GetWaitMotion() const {
        return -1;
    }
    /* 0x4C */ virtual int GetMoveMotion() {
        return -1;
    }
    /* 0x50 */ virtual int GetFallMotion() {
        return -1;
    }
    /* The AI states called Caution ask for it, and four enemies return it from GetWaitMotion.
     * const is inferred: BkGiant's GetWaitMotion (0x80288CD4, USA), which is const, calls this
     * function through the vtable. */
    /* 0x54 */ virtual int GetCautionMotion() const {
        return -1;
    }
    /* 0x58 */ virtual int GetAttackMotion() {
        return -1;
    }
    /* 0x5C */ virtual int GetDamageMotion() const {
        return -1;
    }
    /* 0x60 */ virtual int GetDeadMotion() const {
        return -1;
    }
    /* 0x64 */ virtual int GetGuardMotion() {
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
