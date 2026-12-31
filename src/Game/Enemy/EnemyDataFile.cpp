#include "Game/Enemy/EnemyDataFile.h"
#include "Game/Enemy/EnemyFile.h"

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

/* The collision data of each kind, a file of its archive. BkLarva has no .CCL file. */
const int s_collisionDataIndices[15] = {
    GunSoldierFile::SOLDIERGUN_CCL,
    GunBeetleFile::GUNBEETLE_CCL,
    GunBigfootFile::GUNBIGFOOT_CCL,
    GunRobotFile::GUNROBO_CCL,
    BkGiantFile::GIANTBK_CCL,
    BkSoldierFile::SOLDIERBK_CCL,
    BkWingLargeFile::BKWINGLARGE_CCL,
    BkWingSmallFile::BKWINGSMALL_CCL,
    BkWormFile::BKWORM_CCL,
    -1,
    BkChaosFile::BKCHAOS_CCL,
    BkNinjaFile::NINJABK_CCL,
    EggPawnFile::EGGPAWN_CCL,
    EggPierrotFile::EGGPIERROT_CCL,
    EggShadowAndroidFile::SHADOWROBO_CCL,
};

int GetEnemyCollisionDataIndex(EnemyKind kind) {
    return s_collisionDataIndices[kind];
}
