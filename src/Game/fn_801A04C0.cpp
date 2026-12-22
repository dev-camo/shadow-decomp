/* Per-kind enemy resource file names, and a per-kind int with its accessor; original filename
 * unknown. */
#include "Game/fn_801A04C0.h"

const char *const lbl_804CBF2C[15][4] = {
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

/* One int per enemy kind, returned by fn_801A04C0 (meaning unknown). */
const int lbl_804CC01C[15] = {
    6, 11, 9, 11, 5, 7, 6, 5, 9, -1, 12, 5, 6, 6, 6,
};

int fn_801A04C0(UnkEnemyKind kind) {
    return lbl_804CC01C[kind];
}
