#include "Game/EnemyDataFile.h"

/* Default names in EnemyKind order. Some differ from the files on disc. GunSoldier and
 * EggPierrot add suffixes to their archive names, and BkNinja uses NINJABK.BON. */
const char *const g_enemyFileNames[15][4] = {
    {"GunSoldierData.one", "SOLDIERGUN.DFF", "SOLDIERGUN.BON", "GUNSOLDIER.MTP"},
    {"GunBeetleData.one", "BEETLEBOMB.DFF", "BEETLEBOMB.BON", "GUNBEETLE.MTP"},
    {"GunBigFootData.one", "BIGFOOTA.DFF", "BIGFOOTA.BON", "GUNBIGFOOT.MTP"},
    {"GunRobotData.one", "GUNROBOA.DFF", "GUNROBOB.BON", "GUNROBOT.MTP"},
    {"BkGiantData.one", "GIANTBK.DFF", "GIANTBK.BON", "BKGIANT.MTP"},
    {"BkSoldierData.one", "SOLDIERBK.DFF", "SOLDIERBK.BON", "BKSOLDIER.MTP"},
    {"BkWingLargeData.one", "WINGBKLARGE.DFF", "WINGBKLARGE.BON", "BKWINGLARGE.MTP"},
    {"BkWingSmallData.one", "WINGBKSMALL.DFF", "WINGBKSMALL.BON", "BKWINGSMALL.MTP"},
    {"BkWormData.one", "BKWORM.DFF", "BKWORM6.BON", "BKWORM.MTP"},
    {"BkLarvaData.one", "BKLARVA.DFF", "BKLARVA.BON", "BKLARVA.MTP"},
    {"BkChaosData.one", "BKCHAOS.DFF", "BKCHAOS.BON", "BKCHAOS.MTP"},
    {"BkNinjaData.one", "NINJABK.DFF", "BKNINJA.BON", "BKNINJA.MTP"},
    {"EggPawnData.one", "PAWN.DFF", "PAWN.BON", "EGGPAWN.MTP"},
    {"EggPierrotData.one", "EGGPIERROT.DFF", "EGGPIERROT.BON", "EGGPIERROT.MTP"},
    {"EggShadowAndroidData.one", "SHADOW.DFF", "SHADOW.BON", ""},
};

/* ResourceOneFile::GetData counts from 2. BkLarva has no .CCL file. */
const int s_collisionDataIndices[15] = {
    6, 11, 9, 11, 5, 7, 6, 5, 9, -1, 12, 5, 6, 6, 6,
};

int GetEnemyCollisionDataIndex(EnemyKind kind) {
    return s_collisionDataIndices[kind];
}
