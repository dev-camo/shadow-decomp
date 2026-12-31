/* EnemyParamCommon and its parameter tables; original filename unknown. */
#include "Game/Enemy/EnemyParamCommon.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyFile.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Enemy/EnemyDataFile.h"
#include "Game/Enemy/EnemyMotionId.h"
#include "Game/Enemy/EnemyNode.h"
#include "Game/Common/Target.h"

/* Indexed by the enemy kind, in the order of s_enemyNames (table name inferred). */
const EnemyGroup s_enemyGroups[15] = {
    ENEMY_GROUP_GUN, ENEMY_GROUP_GUN, ENEMY_GROUP_GUN, ENEMY_GROUP_GUN, ENEMY_GROUP_BK,
    ENEMY_GROUP_BK,  ENEMY_GROUP_BK,  ENEMY_GROUP_BK,  ENEMY_GROUP_BK,  ENEMY_GROUP_BK,
    ENEMY_GROUP_BK,  ENEMY_GROUP_BK,  ENEMY_GROUP_EGG, ENEMY_GROUP_EGG, ENEMY_GROUP_EGG,
};

const short s_centerNodeIds[15] = {
    GunSoldierNode::ROOT, GunBeetleNode::ROOT,   GunBigfootNode::BODY,        GunRobotNode::CHEST,
    BkGiantNode::BODY,    BkSoldierNode::BODY,   BkWingLargeNode::BODY,       BkWingSmallNode::BODY,
    BkWormNode::HEAD,     BkLarvaNode::ROOT,     BkChaosNode::HEAD,           BkNinjaNode::BODY,
    EggPawnNode::CHEST,   EggPierrotNode::CHEST, EggShadowAndroidNode::CHEST,
};

const EnemyDimensions s_enemyDimensions[15] = {
    {7.0f, 22.0f, 0.0f, 10.0f, 5.0f, 4.0f},    {15.0f, 22.0f, -8.0f, 0.0f, 9.0f, 8.0f},
    {20.0f, 40.0f, 0.0f, 0.0f, 20.0f, 18.0f},  {18.0f, 30.0f, 0.0f, 0.0f, 15.0f, 12.0f},
    {15.0f, 50.0f, 0.0f, 20.0f, 13.0f, 12.0f}, {10.0f, 30.0f, 0.0f, 20.0f, 7.0f, 6.0f},
    {15.0f, 20.0f, -4.0f, 0.0f, 5.0f, 7.0f},   {10.0f, 15.0f, -4.0f, 0.0f, 3.0f, 4.0f},
    {10.0f, 40.0f, 0.0f, 0.0f, 10.0f, 10.0f},  {8.0f, 10.0f, 0.0f, 0.0f, 8.0f, 8.0f},
    {8.0f, 10.0f, 0.0f, 0.0f, 12.0f, 12.0f},   {8.0f, 40.0f, 0.0f, 15.0f, 8.0f, 7.0f},
    {12.0f, 24.0f, 0.0f, 12.0f, 8.0f, 8.0f},   {12.0f, 24.0f, 0.0f, 12.0f, 8.0f, 8.0f},
    {7.0f, 20.0f, 0.0f, 5.0f, 3.0f, 3.0f},
};

const EnemyMoveParams g_enemyMoveParams[15] = {
    {10.0f, 10.0f, 10.0f, 0.0f, 0.0f, 6.0f, 120.0f},
    {50.0f, 50.0f, 50.0f, 50.0f, 50.0f, 3.0f, 0.0f},
    {10.0f, 10.0f, 10.0f, 0.0f, 0.0f, 1.0f, 120.0f},
    {50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 3.0f, 120.0f},
    {10.0f, 10.0f, 10.0f, 0.0f, 0.0f, 3.0f, 120.0f},
    {10.0f, 10.0f, 10.0f, 0.0f, 0.0f, 6.0f, 120.0f},
    {50.0f, 50.0f, 50.0f, 50.0f, 50.0f, 6.0f, 0.0f},
    {50.0f, 50.0f, 50.0f, 50.0f, 50.0f, 6.0f, 0.0f},
    {10.0f, 10.0f, 10.0f, 0.0f, 0.0f, 6.0f, 120.0f},
    {10.0f, 10.0f, 10.0f, 0.0f, 0.0f, 6.0f, 120.0f},
    {10.0f, 10.0f, 10.0f, 0.0f, 0.0f, 8.0f, 0.0f},
    {50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 6.0f, 120.0f},
    {50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 3.0f, 120.0f},
    {50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 3.0f, 120.0f},
    {50.0f, 50.0f, 50.0f, 0.0f, 0.0f, 3.0f, 120.0f},
};

const float s_enemyMaxHp[15] = {
    2.0f, 2.0f, 18.0f, 8.0f, 24.0f, 4.0f, 6.0f, 2.0f, 12.0f, 1.0f, 1.0f, 16.0f, 4.0f, 10.0f, 8.0f,
};

const EnemyKnockbackParams g_enemyKnockbackParams[15] = {
    {50.0f, 1.3f, 1.0f}, {2.0f, 2.0f, 1.0f},  {0.0f, 0.0f, 0.0f},  {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},  {50.0f, 1.3f, 1.0f}, {0.0f, 0.0f, 1.0f},  {0.0f, 0.0f, 1.0f},
    {0.0f, 0.0f, 0.0f},  {50.0f, 1.2f, 1.0f}, {0.0f, 0.0f, 0.0f},  {50.0f, 1.3f, 1.0f},
    {40.0f, 1.2f, 1.0f}, {0.0f, 0.0f, 0.0f},  {50.0f, 1.3f, 1.0f},
};

/* Each list ends with {-1, 0}. EnemyTarget reads the terminator only for
 * enemies with a single target, since it checks at most two slots. */
const EnemyTargetDesc s_gunSoldierTargets[] = {
    {GunSoldierNode::ROOT,
     Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_bkSoldierTargets[] = {
    {BkSoldierNode::BODY, Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_eggPawnTargets[] = {
    {EggPawnNode::CHEST, Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_gunBeetleTargets[] = {
    {GunBeetleNode::ROOT, Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_bkWingSmallTargets[] = {
    {BkWingSmallNode::BODY,
     Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_bkWingLargeTargets[] = {
    {BkWingLargeNode::BODY,
     Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_bkLarvaTargets[] = {
    {BkLarvaNode::ROOT, Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_gunRobotTargets[] = {
    {GunRobotNode::HEAD, Target::Status::Homing | Target::Status::Lockon},
    {GunRobotNode::CHEST, Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_gunBigfootTargets[] = {
    {GunBigfootNode::HOMING_TARGET, Target::Status::Homing | Target::Status::Lockon},
    {GunBigfootNode::BODY, Target::Status::Weapon},
    {-1, 0x0},
};

/* Both targets use the worm's head node, with different flags. */
const EnemyTargetDesc s_bkWormTargets[] = {
    {BkWormNode::HEAD, Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {BkWormNode::HEAD, Target::Status::Lockon},
    {-1, 0x0},
};

const EnemyTargetDesc s_bkGiantTargets[] = {
    {BkGiantNode::HEAD, Target::Status::Homing | Target::Status::Lockon},
    {BkGiantNode::BODY, Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_bkChaosTargets[] = {
    {BkChaosNode::HEAD, Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_bkNinjaTargets[] = {
    {BkNinjaNode::HEAD, Target::Status::Homing | Target::Status::Lockon},
    {BkNinjaNode::BODY, Target::Status::Weapon},
    {-1, 0x0},
};

const EnemyTargetDesc s_eggPierrotTargets[] = {
    {EggPierrotNode::CHEST, Target::Status::Vacuum | Target::Status::Homing},
    {-1, 0x0},
};

const EnemyTargetDesc s_eggShadowAndroidTargets[] = {
    {EggShadowAndroidNode::CHEST,
     Target::Status::Vacuum | Target::Status::Homing | Target::Status::Weapon},
    {-1, 0x0},
};

/* The motions for GetEnemyVacuumBulletMotionId, by EnemyKind. The enemies with 0 have none. The
 * lookup bypasses the last entry for the Shadow Android (table name inferred). */
const unsigned short s_vacuumBulletMotionIds[15] = {
    SOLDIERGUN_BULLET,
    BEETLEBOMB_BULLET,
    0,
    GUNROBOA_BULLET,
    0,
    SOLDIERBK_BULLET,
    WINGBKLARGE_BULLET,
    WINGBKSMALL_BULLET,
    BKWORM_BULLET,
    0,
    0,
    NINJABK_BULLET,
    PAWN_BULLET,
    EGGHORROR_BULLET,
    SHADOW_BULLET,
};

const EnemyTargetDesc *g_enemyTargetDescs[15] = {
    s_gunSoldierTargets, s_gunBeetleTargets,  s_gunBigfootTargets,       s_gunRobotTargets,
    s_bkGiantTargets,    s_bkSoldierTargets,  s_bkWingLargeTargets,      s_bkWingSmallTargets,
    s_bkWormTargets,     s_bkLarvaTargets,    s_bkChaosTargets,          s_bkNinjaTargets,
    s_eggPawnTargets,    s_eggPierrotTargets, s_eggShadowAndroidTargets,
};

/* The table of an enemy that has not set its own yet: the first motion of its file, again and again
 * (names inferred). */
const MotionSequenceEntry s_defaultMotion = {1, -1, -1, 0, MOTION_ONCE};
const MotionSequence s_defaultMotionSequence = {&s_defaultMotion, 1, 0};
const MotionSequenceTable s_defaultMotionTable = {&s_defaultMotionSequence, 1};

EnemyParamCommon::EnemyParamCommon() : m_motionTable(&s_defaultMotionTable) {}

EnemyParamCommon::~EnemyParamCommon() {}

EnemyGroup EnemyParamCommon::GetGroup() const {
    return s_enemyGroups[m_enemy->GetKind()];
}

const char *EnemyParamCommon::GetArchiveFileName() const {
    return GetEnemyFileName(m_enemy->GetKind(), ENEMY_FILE_ARCHIVE);
}

const char *EnemyParamCommon::GetModelFileName() const {
    return GetEnemyFileName(m_enemy->GetKind(), ENEMY_FILE_MODEL);
}

const char *EnemyParamCommon::GetBoneFileName() const {
    return GetEnemyFileName(m_enemy->GetKind(), ENEMY_FILE_BONE);
}

const char *EnemyParamCommon::GetMotionFileName() const {
    return GetEnemyFileName(m_enemy->GetKind(), ENEMY_FILE_MOTION);
}

int EnemyParamCommon::GetCollisionDataIndex() const {
    return GetEnemyCollisionDataIndex(m_enemy->GetKind());
}

int EnemyParamCommon::GetCenterNodeId() const {
    return s_centerNodeIds[m_enemy->GetKind()];
}

const EnemyDimensions *EnemyParamCommon::GetDimensions() const {
    return &s_enemyDimensions[m_enemy->GetKind()];
}

float EnemyParamCommon::GetMoveSpeed() const {
    return g_enemyMoveParams[m_enemy->GetKind()].moveSpeed;
}

float EnemyParamCommon::fn_8019B494() const {
    return g_enemyMoveParams[m_enemy->GetKind()].field_0x04;
}

float EnemyParamCommon::fn_8019B49C() const {
    return g_enemyMoveParams[m_enemy->GetKind()].field_0x08;
}

float EnemyParamCommon::fn_8019B4A4() const {
    return g_enemyMoveParams[m_enemy->GetKind()].field_0x0C;
}

float EnemyParamCommon::fn_8019B4AC() const {
    // Slot 0x30 reads the first float again, as GetMoveSpeed does.
    return g_enemyMoveParams[m_enemy->GetKind()].moveSpeed;
}

float EnemyParamCommon::GetTurnSpeed() const {
    return g_enemyMoveParams[m_enemy->GetKind()].turnSpeed;
}

float EnemyParamCommon::GetGravity() const {
    return g_enemyMoveParams[m_enemy->GetKind()].gravity;
}

float EnemyParamCommon::GetMaxHp() const {
    return s_enemyMaxHp[m_enemy->GetKind()];
}

const EnemyKnockbackParams *EnemyParamCommon::GetKnockbackParams() const {
    return &g_enemyKnockbackParams[m_enemy->GetKind()];
}

const EnemyTargetDesc *EnemyParamCommon::GetTargetDescs() const {
    return g_enemyTargetDescs[m_enemy->GetKind()];
}

unsigned short GetEnemyVacuumBulletMotionId(EnemyKind kind) {
    if (kind == ENEMY_EGG_SHADOW_ANDROID) {
        return ResourceManager::Instance()->GetMotionId(RESOURCE_EGG_SHADOW_ANDROID,
                                                        EggShadowAndroidFile::EGGSHADOWANDROID_MTP);
    }
    return s_vacuumBulletMotionIds[kind];
}
