#ifndef GAME_ENEMY_ENEMYPARAMCOMMON_H
#define GAME_ENEMY_ENEMYPARAMCOMMON_H

#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyReferer.h"
#include "Game/Motion/MotionSequence.h"
#include "Game/Enemy/EnemyKind.h"

/* Original class and base names come from RTTI. */
class EnemyParamCommon : public virtual EnemyReferer, public EnemyParaFunc {
  public:
    EnemyParamCommon();
    ~EnemyParamCommon();

    virtual EnemyGroup GetGroup() const;
    virtual const char *GetArchiveFileName() const;
    virtual const char *GetModelFileName() const;
    virtual const char *GetBoneFileName() const;
    virtual const char *GetMotionFileName() const;
    virtual const EnemyDimensions *GetDimensions() const;
    virtual float GetMoveSpeed() const;
    virtual float fn_8019B494() const;
    virtual float fn_8019B49C() const;
    virtual float fn_8019B4A4() const;
    virtual float fn_8019B4AC() const;
    virtual float GetTurnSpeed() const;
    virtual int GetCollisionDataIndex() const;
    virtual int GetCenterNodeId() const;
    // Slots 0x40 and 0x44 are defined in the class: the DOL keeps the EggPawn file's copies
    // (0x8017B8E4 and 0x8017B8EC, USA), among that file's copies for EggPawn's vtable.
    virtual void SetMotionTable(const MotionSequenceTable *table) {
        m_motionTable = table;
    }
    virtual const MotionSequenceTable *GetMotionTable() {
        return m_motionTable;
    }
    // Defined in the class like EnemyParaFunc's: the DOL keeps the FlyerCommonAI file's copy
    // (0x80183F5C, USA), which follows its first caller there.
    virtual int GetWaitMotion() const {
        return 0;
    }
    virtual int GetMoveMotion() {
        return 0;
    }
    virtual int GetFallMotion() {
        return 0;
    }
    virtual int GetCautionMotion() const {
        return 0;
    }
    virtual int GetAttackMotion() {
        return 0;
    }
    virtual int GetDamageMotion() const {
        return 0;
    }
    virtual int GetDeadMotion() const {
        return 0;
    }
    virtual int GetGuardMotion() {
        return 0;
    }
    virtual float GetGravity() const;
    virtual float GetMaxHp() const;
    virtual const EnemyKnockbackParams *GetKnockbackParams() const;
    virtual const EnemyTargetDesc *GetTargetDescs() const;

    /* 0x08 */ const MotionSequenceTable *m_motionTable;
};
CHECK_SIZEOF(EnemyParamCommon, 0x10);

/* One row per enemy kind. The field names are inferred from the callers. */
struct EnemyMoveParams {
    /* 0x00 */ float moveSpeed;
    /* 0x04 */ float field_0x04;
    /* 0x08 */ float field_0x08;
    /* 0x0C */ float field_0x0C;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float turnSpeed;
    /* 0x18 */ float gravity;
};
CHECK_SIZEOF(EnemyMoveParams, 0x1C);

/* BkLarva reads these two tables directly. */
extern const EnemyMoveParams g_enemyMoveParams[15];
extern const EnemyKnockbackParams g_enemyKnockbackParams[15];

/* Motion to loop on the vacuumed enemy's model. Zero skips playback
 * (USA 0x801A61E4, name inferred). */
unsigned short GetEnemyVacuumBulletMotionId(EnemyKind kind);

#endif
