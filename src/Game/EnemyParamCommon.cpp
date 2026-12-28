/* EnemyParamCommon and its parameter tables; original filename unknown. */
#include "Game/EnemyParamCommon.h"
#include "Game/Enemy.h"
#include "Game/ResourceManager.h"
#include "Game/EnemyDataFile.h"

/* Indexed by the enemy kind, in the order of s_enemyNames (table name inferred). */
const EnemyGroup s_enemyGroups[15] = {
    ENEMY_GROUP_GUN, ENEMY_GROUP_GUN, ENEMY_GROUP_GUN, ENEMY_GROUP_GUN, ENEMY_GROUP_BK,
    ENEMY_GROUP_BK,  ENEMY_GROUP_BK,  ENEMY_GROUP_BK,  ENEMY_GROUP_BK,  ENEMY_GROUP_BK,
    ENEMY_GROUP_BK,  ENEMY_GROUP_BK,  ENEMY_GROUP_EGG, ENEMY_GROUP_EGG, ENEMY_GROUP_EGG,
};

const short s_centerNodeIds[15] = {
    40, 1000, 3201, 10, 10, 10, 3151, 4101, 3007, 2000, 5000, 10, 10, 10, 10,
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

const float lbl_804CC424[15][7] = {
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

const float lbl_804CC5C8[15] = {
    2.0f, 2.0f, 18.0f, 8.0f, 24.0f, 4.0f, 6.0f, 2.0f, 12.0f, 1.0f, 1.0f, 16.0f, 4.0f, 10.0f, 8.0f,
};

const float lbl_804CC604[15][3] = {
    {50.0f, 1.3f, 1.0f}, {2.0f, 2.0f, 1.0f},  {0.0f, 0.0f, 0.0f},  {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},  {50.0f, 1.3f, 1.0f}, {0.0f, 0.0f, 1.0f},  {0.0f, 0.0f, 1.0f},
    {0.0f, 0.0f, 0.0f},  {50.0f, 1.2f, 1.0f}, {0.0f, 0.0f, 0.0f},  {50.0f, 1.3f, 1.0f},
    {40.0f, 1.2f, 1.0f}, {0.0f, 0.0f, 0.0f},  {50.0f, 1.3f, 1.0f},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC6B8[] = {
    {40, 0xc80},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC6C8[] = {
    {10, 0xc80},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC6D8[] = {
    {10, 0xc80},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC6E8[] = {
    {1000, 0xc80},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC6F8[] = {
    {4101, 0xc80},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC708[] = {
    {3151, 0xc80},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC718[] = {
    {2000, 0xc80},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC728[] = {
    {30, 0x1400},
    {10, 0x800},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC740[] = {
    {9000, 0x1400},
    {3201, 0x800},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC758[] = {
    {3007, 0xc80},
    {3007, 0x1000},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC770[] = {
    {30, 0x1400},
    {10, 0x800},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC788[] = {
    {5000, 0xc80},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC798[] = {
    {30, 0x1400},
    {10, 0x800},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC7B0[] = {
    {10, 0x480},
    {-1, 0x0},
};

const UnkEnemyParaEntry_801A6230 lbl_804CC7C0[] = {
    {10, 0xc80},
    {-1, 0x0},
};

const unsigned short lbl_804CC7D0[15] = {
    48, 3, 0, 12, 0, 22, 6, 5, 8, 0, 0, 5, 22, 8, 1,
};

const UnkEnemyParaEntry_801A6230 *lbl_8053AA40[15] = {
    lbl_804CC6B8, lbl_804CC6E8, lbl_804CC740, lbl_804CC728, lbl_804CC770,
    lbl_804CC6C8, lbl_804CC708, lbl_804CC6F8, lbl_804CC758, lbl_804CC718,
    lbl_804CC788, lbl_804CC798, lbl_804CC6D8, lbl_804CC7B0, lbl_804CC7C0,
};

const UnkEnemyParaEntry_800C9178 lbl_805F5800 = {1, -1, -1, 0, 0};
const UnkEnemyParaGroup_800C961C lbl_805F5808 = {&lbl_805F5800, 1, 0};
const UnkEnemyParaData_8017B8E4 lbl_805F5810 = {&lbl_805F5808, 1};

EnemyParamCommon::EnemyParamCommon() : field_0x8(&lbl_805F5810) {}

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
    return lbl_804CC424[m_enemy->GetKind()][0];
}

float EnemyParamCommon::fn_8019B494() const {
    return lbl_804CC424[m_enemy->GetKind()][1];
}

float EnemyParamCommon::fn_8019B49C() const {
    return lbl_804CC424[m_enemy->GetKind()][2];
}

float EnemyParamCommon::fn_8019B4A4() const {
    return lbl_804CC424[m_enemy->GetKind()][3];
}

float EnemyParamCommon::fn_8019B4AC() const {
    return lbl_804CC424[m_enemy->GetKind()][0];
}

float EnemyParamCommon::GetTurnSpeed() const {
    return lbl_804CC424[m_enemy->GetKind()][5];
}

float EnemyParamCommon::fn_8019B4E0() const {
    return lbl_804CC424[m_enemy->GetKind()][6];
}

float EnemyParamCommon::fn_8019B4E8() const {
    return lbl_804CC5C8[m_enemy->GetKind()];
}

const float *EnemyParamCommon::fn_8019B4F0() const {
    return lbl_804CC604[m_enemy->GetKind()];
}

const UnkEnemyParaEntry_801A6230 *EnemyParamCommon::fn_8019B4F8() const {
    return lbl_8053AA40[m_enemy->GetKind()];
}

unsigned short fn_801A61E4(EnemyKind kind) {
    if (kind == ENEMY_EGG_SHADOW_ANDROID) {
        return ResourceManager::Instance()->GetMotionId(RESOURCE_EGG_SHADOW_ANDROID, 7);
    }
    return lbl_804CC7D0[kind];
}
