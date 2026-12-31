#ifndef GAME_ENEMY_ENEMYFILE_H
#define GAME_ENEMY_ENEMYFILE_H

/* The files of the enemies' archives, which are loaded as RESOURCE_ENEMY_PATH, RESOURCE_GUN_SOLDIER
 * and so on, by the index that the functions of ResourceManager take: a file's place in its
 * archive, counted from 2. The three GameCube releases have the same archives. The names are those
 * of the files, with their misspellings; that the original has enumerations for them is
 * inferred. */

/* enemy/EnemyPath.one */
namespace EnemyPathFile {
enum Id {
    ENEPATH01_EN_PTB = 0x2,
    ENEPATH02_EN_PTB = 0x3,
    ENEPATH03_EN_PTB = 0x4,
    ENEPATH04_EN_PTB = 0x5,
    ENEPATH05_EN_PTB = 0x6,
    ENEPATH06_EN_PTB = 0x7,
    ENEPATH07_EN_PTB = 0x8,
    ENEPATH08_EN_PTB = 0x9,
    ENEPATH09_CR_EN_PTB = 0xA
};
} // namespace EnemyPathFile

/* enemy/GunSoldierData_%s.one, one archive for each GunSoldierData. The names of the eye and the
 * body end with the stage's name in the archives (SOLDIERGUNEYE_ARK00.DFF). */
namespace GunSoldierFile {
enum Id {
    SHIELDGUN_DFF = 0x2,
    SOLDIERGUNEYE_DFF = 0x3,
    SOLDIERGUN_DFF = 0x4,
    GUNSOLDIER_TXD = 0x5,
    SOLDIERGUN_CCL = 0x6,
    SOLDIERGUN_BON = 0x7,
    GUNSOLDIER_MTP = 0x8
};
} // namespace GunSoldierFile

/* enemy/GunBeetleData.one */
namespace GunBeetleFile {
enum Id {
    GUNBEETLE_TXD = 0x2,
    BEETLEBOMB_DFF = 0x3,
    BEETLEBOMBLIGHT_DFF = 0x4,
    BEETLEGOLD_DFF = 0x5,
    BEETLEGOLDLIGHT_DFF = 0x6,
    BOMB_DFF = 0x7,
    BOMBLIGHT_DFF = 0x8,
    BEETLEBOMB_BON = 0x9,
    BEETLEGOLD_BON = 0xA,
    GUNBEETLE_CCL = 0xB,
    GUNBEETLE_MTP = 0xC
};
} // namespace GunBeetleFile

/* enemy/GunBigFootData.one. The original has an enumeration for at least the two .BON files: the
 * PS2 release (SLUS-21261) cuts the choice between them to one byte (0x5604AC), the size that its
 * compiler gives such an enumeration. */
namespace GunBigfootFile {
enum Id {
    GUNBIGFOOT_TXD = 0x2,
    BIGFOOTA_DFF = 0x3,
    BIGFOOTB_DFF = 0x4,
    BIGFOOTCANOPY_DFF = 0x5,
    EFFBFMISSILE_DFF = 0x6,
    BIGFOOTA_BON = 0x7,
    BIGFOOTB_BON = 0x8,
    GUNBIGFOOT_CCL = 0x9,
    GUNBIGFOOT_MTP = 0xA
};
} // namespace GunBigfootFile

/* enemy/GunRobotData.one */
namespace GunRobotFile {
enum Id {
    GUNROBOT_TXD = 0x2,
    GUNROBOA_DFF = 0x3,
    GUNROBOAEYE_DFF = 0x4,
    GUNROBOALIGHT_DFF = 0x5,
    GUNROBOB_DFF = 0x6,
    GUNROBOBEYE_DFF = 0x7,
    GUNROBOBLIGHT_DFF = 0x8,
    GUNROBOA_BON = 0x9,
    GUNROBOB_BON = 0xA,
    GUNROBO_CCL = 0xB,
    GUNROBOT_MTP = 0xC
};
} // namespace GunRobotFile

/* enemy/BkGiantData.one */
namespace BkGiantFile {
enum Id {
    BKGIANT_TXD = 0x2,
    GIANTBK_DFF = 0x3,
    GIANTBK_BON = 0x4,
    GIANTBK_CCL = 0x5,
    BKGIANT_MTP = 0x6
};
} // namespace BkGiantFile

/* enemy/BkSoldierData.one */
namespace BkSoldierFile {
enum Id {
    BKSOLDIER_TXD = 0x2,
    BKSHIELD0_DFF = 0x3,
    BKSHIELD1_DFF = 0x4,
    SOLDIERBK_DFF = 0x5,
    SOLDIERBK_BON = 0x6,
    SOLDIERBK_CCL = 0x7,
    BKSOLDIER_MTP = 0x8
};
} // namespace BkSoldierFile

/* enemy/BkWingLargeData.one */
namespace BkWingLargeFile {
enum Id {
    BKWINGLARGE_TXD = 0x2,
    WINGBKABOLT_DFF = 0x3,
    WINGBKLARGE_DFF = 0x4,
    WINGBKLARGE_BON = 0x5,
    BKWINGLARGE_CCL = 0x6,
    EFFWINGCUTTER_COL_DMG_CCL = 0x7,
    BKWINGLARGE_MTP = 0x8
};
} // namespace BkWingLargeFile

/* enemy/BkWingSmallData.one */
namespace BkWingSmallFile {
enum Id {
    BKWINGSMALL_TXD = 0x2,
    WINGBKSMALL_DFF = 0x3,
    WINGBKSMALL_BON = 0x4,
    BKWINGSMALL_CCL = 0x5,
    BKWINGSMALL_MTP = 0x6
};
} // namespace BkWingSmallFile

/* enemy/BkWormData.one */
namespace BkWormFile {
enum Id {
    BKWORM_TXD = 0x2,
    BKWORM_DFF = 0x3,
    BKWORM6_DFF = 0x4,
    BKWORMBIG_DFF = 0x5,
    BKWORM_BON = 0x6,
    BKWORM6_BON = 0x7,
    BKWORMBIG_BON = 0x8,
    BKWORM_CCL = 0x9,
    BKWORM_MTP = 0xA
};
} // namespace BkWormFile

/* enemy/BkLarvaData.one */
namespace BkLarvaFile {
enum Id { BKLARVA_TXD = 0x2, BKLARVA_DFF = 0x3, BKLARVA_BON = 0x4, BKLARVA_MTP = 0x5 };
} // namespace BkLarvaFile

/* enemy/BkChaosData.one */
namespace BkChaosFile {
enum Id {
    BKCHAOS_TXD = 0x2,
    CHAOSBODY_UVA = 0x3,
    CHAOSBODY_DFF = 0x4,
    CHIBI_DROP_UVA = 0x5,
    CHIBI_DROP_DFF = 0x6,
    CHAOSEYE_DFF = 0x7,
    CHAOSHEAD_DFF = 0x8,
    CHIBI_DFF = 0x9,
    CHIBI_EYE_DFF = 0xA,
    CHAOS_BON = 0xB,
    BKCHAOS_CCL = 0xC,
    BKCHIBICHAOS_CCL = 0xD,
    BKCHAOS_MTP = 0xE
};
} // namespace BkChaosFile

/* enemy/BkNinjaData.one */
namespace BkNinjaFile {
enum Id {
    BKNINJA_TXD = 0x2,
    NINJABK_DFF = 0x3,
    NINJABK_BON = 0x4,
    NINJABK_CCL = 0x5,
    BKNINJA_MTP = 0x6
};
} // namespace BkNinjaFile

/* enemy/EggPawnData.one */
namespace EggPawnFile {
enum Id {
    EGGPAWN_TXD = 0x2,
    EGGSHIELD_DFF = 0x3,
    PAWN_DFF = 0x4,
    PAWN_BON = 0x5,
    EGGPAWN_CCL = 0x6,
    EGGPAWN_MTP = 0x7
};
} // namespace EggPawnFile

/* enemy/EggPierrotData_%s.one, one archive for each type (horror, busou, pierro). The ball, the
 * bomb and the body have names of their own in each archive. */
namespace EggPierrotFile {
enum Id {
    BALL_DFF = 0x2, /* HORRORPUMPKIN, BUSOUIRONBALL or PIERROBALL.DFF */
    BOMB_DFF = 0x3, /* HORRORFIREBALL, BUSOUBOMB or PIERROPIN.DFF */
    BODY_DFF = 0x4, /* EGGHORROR, EGGBUSOU or EGGPIERROT.DFF */
    EGGPIERROT_TXD = 0x5,
    EGGPIERROT_CCL = 0x6,
    EGGHORROR_BON = 0x7,
    EGGPIERROT_MTP = 0x8
};
} // namespace EggPierrotFile

/* enemy/EggShadowAndroidData.one */
namespace EggShadowAndroidFile {
enum Id {
    EGGSHADOWANDROID_TXD = 0x2,
    SHADOW_DFF = 0x3,
    SHADOWROBOROCKET_DFF = 0x4,
    SHADOW_BON = 0x5,
    SHADOWROBO_CCL = 0x6,
    EGGSHADOWANDROID_MTP = 0x7
};
} // namespace EggShadowAndroidFile

#endif
