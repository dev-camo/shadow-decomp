#ifndef GAME_COMMON_CHARACTERFILE_H
#define GAME_COMMON_CHARACTERFILE_H

/* The files of the characters' archives, which CharacterResourceManager loads, by the index that
 * the functions of ResourceManager take: a file's place in its archive, counted from 2. The manager
 * also has character/eshadow.one, which has no list here because nothing takes a file of it. The
 * three GameCube releases have the same archives. The names are those of the files, with their
 * misspellings; that the original has enumerations for them is inferred. */

/* character/sonic.one */
namespace SonicFile {
enum Id {
    SN_DFF = 0x2,
    SONIC_L_TE1_DFF = 0x3,
    SONIC_L_TE2_DFF = 0x4,
    SONIC_R_TE1_DFF = 0x5,
    SONIC_R_TE2_DFF = 0x6,
    SONIC_TXD = 0x7,
    SN_BON = 0x8,
    SONIC_MTP = 0x9,
    CAM_SN_MEET_CAMERA1_SNB = 0xA
};
} // namespace SonicFile

/* character/tails.one */
namespace TailsFile {
enum Id {
    TAILS_DFF = 0x2,
    TAILSTAIL_DFF = 0x3,
    TAILS_HAND_L01_DFF = 0x4,
    TAILS_HAND_L02_DFF = 0x5,
    TAILS_HAND_R01_DFF = 0x6,
    TAILS_HAND_R02_DFF = 0x7,
    TAILS_TXD = 0x8,
    TAILS_BON = 0x9,
    TAILSTAIL_BON = 0xA,
    TAILS_MTP = 0xB,
    CAM_TAILS_MEET_CAMERA1_SNB = 0xC
};
} // namespace TailsFile

/* character/knuckles.one */
namespace KnucklesFile {
enum Id {
    KNUCKLES_DFF = 0x2,
    KNUCKLES_HAND_L01_DFF = 0x3,
    KNUCKLES_HAND_R01_DFF = 0x4,
    KNUCKLES_TXD = 0x5,
    KNUCKLES_BON = 0x6,
    KNUCKLES_MTP = 0x7,
    CAM_KNUCKLES_MEET_CAMERA1_SNB = 0x8
};
} // namespace KnucklesFile

/* character/amy.one */
namespace AmyFile {
enum Id {
    AMY_DFF = 0x2,
    AMY_HAND_L01_DFF = 0x3,
    AMY_HAND_L02_DFF = 0x4,
    AMY_HAND_R01_DFF = 0x5,
    AMY_HAND_R02_DFF = 0x6,
    AMY_TXD = 0x7,
    AMY_BON = 0x8,
    AMY_MTP = 0x9,
    CAM_AMY_MEET_CAMERA1_SNB = 0xA
};
} // namespace AmyFile

/* character/rouge.one */
namespace RougeFile {
enum Id {
    ROUGE_DFF = 0x2,
    ROUGE_TXD = 0x3,
    ROUGE_BON = 0x4,
    ROUGE_MTP = 0x5,
    CAM_ROUGE_MEET_CAMERA1_SNB = 0x6
};
} // namespace RougeFile

/* character/omega.one */
namespace OmegaFile {
enum Id {
    OMEGA_DFF = 0x2,
    OMEGA_TXD = 0x3,
    OMEGA_BON = 0x4,
    OMEGA_MTP = 0x5,
    CAM_OMEGA_MEET_CAMERA1_SNB = 0x6
};
} // namespace OmegaFile

/* character/vector.one */
namespace VectorFile {
enum Id {
    VECTOR_DFF = 0x2,
    VECTOR_HAND_L01_DFF = 0x3,
    VECTOR_HAND_L02_DFF = 0x4,
    VECTOR_HAND_R01_DFF = 0x5,
    VECTOR_HAND_R02_DFF = 0x6,
    VECTOR_TXD = 0x7,
    VECTOR_BON = 0x8,
    VECTOR_MTP = 0x9,
    CAM_VECTOR_MEET_CAMERA1_SNB = 0xA
};
} // namespace VectorFile

/* character/espio.one */
namespace EspioFile {
enum Id {
    ESPIO_DFF = 0x2,
    ESPIO_HAND_L01_DFF = 0x3,
    ESPIO_HAND_L02_DFF = 0x4,
    ESPIO_HAND_L03_DFF = 0x5,
    ESPIO_HAND_R01_DFF = 0x6,
    ESPIO_HAND_R02_DFF = 0x7,
    ESPIO_HAND_R03_DFF = 0x8,
    ESPIO_TXD = 0x9,
    ESPIO_BON = 0xA,
    ESPIO_MTP = 0xB,
    CAM_ESPIO_MEET_CAMERA1_SNB = 0xC
};
} // namespace EspioFile

/* character/maria.one */
namespace MariaFile {
enum Id {
    MARIA_DFF = 0x2,
    MARIA_HAND_L01_DFF = 0x3,
    MARIA_HAND_L02_DFF = 0x4,
    MARIA_HAND_R01_DFF = 0x5,
    MARIA_HAND_R02_DFF = 0x6,
    MARIA_TXD = 0x7,
    MARIA_BON = 0x8,
    MARIA_MTP = 0x9,
    CAM_MARIA_MEET_CAMERA1_SNB = 0xA
};
} // namespace MariaFile

/* character/bee.one */
namespace BeeFile {
enum Id {
    BEE_DFF = 0x2,
    BEEWING_DFF = 0x3,
    BEE_HAND_L01_DFF = 0x4,
    BEE_HAND_L02_DFF = 0x5,
    BEE_HAND_R01_DFF = 0x6,
    BEE_HAND_R02_DFF = 0x7,
    BEE_TXD = 0x8,
    BEE_BON = 0x9,
    BEEWING_BON = 0xA,
    BEE_MTP = 0xB,
    CAM_BEE_MEET_CAMERA1_SNB = 0xC
};
} // namespace BeeFile

/* character/eggmonitor.one */
namespace EggMonitorFile {
enum Id {
    EGGMONITOREFF_UVA = 0x2,
    EGGMONITORMONA_UVA = 0x3,
    EGGMONITORMONB_UVA = 0x4,
    EGGMONITOR_DFF = 0x5,
    EGGMONITOREFF_DFF = 0x6,
    EGGMONITORMONA_DFF = 0x7,
    EGGMONITORMONB_DFF = 0x8,
    EGGMONITORNZL_DFF = 0x9,
    EGGMONITOR_TXD = 0xA,
    EGGMONITOR_BON = 0xB,
    EGGMONITOR_MTP = 0xC,
    CAM_EGGMONITOR_MEET_CAMERA1_SNB = 0xD
};
} // namespace EggMonitorFile

/* character/doomseye.one */
namespace DoomsEyeFile {
enum Id {
    DOOMSEYE_DFF = 0x2,
    DOOMSEYE_TXD = 0x3,
    DOOMSEYE_BON = 0x4,
    DOOMSEYE_MTP = 0x5,
    CAM_DOOMSEYE_MEET_CAMERA1_SNB = 0x6
};
} // namespace DoomsEyeFile

/* character/shadow.one */
namespace ShadowFile {
enum Id {
    EFFSHADOWEVIL_UVA = 0x2,
    EFFSHADOWHERO_UVA = 0x3,
    EFFSHADOWEVIL_DFF = 0x4,
    EFFSHADOWEYEEVIL_DFF = 0x5,
    EFFSHADOWEYEHERO_DFF = 0x6,
    EFFSHADOWHERO_DFF = 0x7,
    SDW_ALL_DFF = 0x8,
    SHADOW_BODY_DFF = 0x9,
    SHADOW_EYE_L_DFF = 0xA,
    SHADOW_EYE_R_DFF = 0xB,
    SHADOW_FOOTEFF_F_DFF = 0xC,
    SHADOW_FOOTEFF_R_DFF = 0xD,
    SHADOW_HAND_BAR_DFF = 0xE,
    SHADOW_HAND_GUN_DFF = 0xF,
    SHADOW_HAND_L_DFF = 0x10,
    SHADOW_HAND_R_DFF = 0x11,
    SHADOW_HAND_SWORD_DFF = 0x12,
    SHADOW_MABUTA01_DFF = 0x13,
    SHADOW_MABUTA02_DFF = 0x14,
    SHADOW_MABUTA03_DFF = 0x15,
    SHADOW_MABUTA04_DFF = 0x16,
    SHADOW_TXD = 0x17,
    LTE_BON = 0x18,
    RTE_BON = 0x19,
    SH_BON = 0x1A,
    SHADOW_MTP = 0x1B,
    CAM_CB_CAMERA1_SNB = 0x1C,
    CAM_CC_CAMERA1_SNB = 0x1D
};
} // namespace ShadowFile

/* character/supershadow.one */
namespace SuperShadowFile {
enum Id {
    EFFSUPERSHADOW_UVA = 0x2,
    EFFSUPERSHADOW_DFF = 0x3,
    SUPERSHADOW_DFF = 0x4,
    SUPERSHADOWLTE_DFF = 0x5,
    SUPERSHADOWRTE_DFF = 0x6,
    SUPERSHADOW_EYE_L_DFF = 0x7,
    SUPERSHADOW_EYE_R_DFF = 0x8,
    SUPERSHADOW_MABUTA01_DFF = 0x9,
    SUPERSHADOW_MABUTA02_DFF = 0xA,
    SUPERSHADOW_MABUTA03_DFF = 0xB,
    SUPERSHADOW_MABUTA04_DFF = 0xC,
    SUPERSHADOW_TXD = 0xD,
    SUPERSHADOW_MTP = 0xE
};
} // namespace SuperShadowFile

/* character/shadow2py.one */
namespace Shadow2PYellowFile {
enum Id {
    SW2PY_DFF = 0x2,
    SW2PY_HAND_BAR_DFF = 0x3,
    SW2PY_HAND_GUN_DFF = 0x4,
    SW2PY_HAND_L_DFF = 0x5,
    SW2PY_HAND_R_DFF = 0x6,
    SW2PY_HAND_SWORD_DFF = 0x7,
    SW2PY_MABUTA01_DFF = 0x8,
    SW2PY_MABUTA02_DFF = 0x9,
    SW2PY_MABUTA03_DFF = 0xA,
    SW2PY_MABUTA04_DFF = 0xB,
    SHADOW2PY_TXD = 0xC
};
} // namespace Shadow2PYellowFile

/* character/shadow2pmtlp.one */
namespace Shadow2PGunPinkFile {
enum Id {
    SWMTLP_BON = 0x2,
    SWMTLPRTE_BON = 0x3,
    SWMTLP_DFF = 0x4,
    SWMTLPEYEGLARE_DFF = 0x5,
    SWMTLPEYEL_DFF = 0x6,
    SWMTLPEYER_DFF = 0x7,
    SWMTLPGUNGLARE_DFF = 0x8,
    SWMTLPGUNLIGHT_DFF = 0x9,
    SWMTLPRTE_DFF = 0xA,
    SHADOW2PMTLP_TXD = 0xB
};
} // namespace Shadow2PGunPinkFile

/* character/shadow2pmtlb.one */
namespace Shadow2PGunBlueFile {
enum Id {
    SWMTLB_BON = 0x2,
    SWMTLBRTE_BON = 0x3,
    SWMTLB_DFF = 0x4,
    SWMTLBEYEGLARE_DFF = 0x5,
    SWMTLBEYEL_DFF = 0x6,
    SWMTLBEYER_DFF = 0x7,
    SWMTLBGUNGLARE_DFF = 0x8,
    SWMTLBGUNLIGHT_DFF = 0x9,
    SWMTLBRTE_DFF = 0xA,
    SHADOW2PMTLB_TXD = 0xB
};
} // namespace Shadow2PGunBlueFile

/* character/shadow2pcnno.one */
namespace Shadow2PCannonOrangeFile {
enum Id {
    SWCNNO_BON = 0x2,
    SWCNNORTE_BON = 0x3,
    SWCNNO_DFF = 0x4,
    SWCNNOEYEGLARE_DFF = 0x5,
    SWCNNOEYEL_DFF = 0x6,
    SWCNNOEYER_DFF = 0x7,
    SWCNNOGUNLIGHT_DFF = 0x8,
    SWCNNORTE_DFF = 0x9,
    SHADOW2PCNNO_TXD = 0xA
};
} // namespace Shadow2PCannonOrangeFile

/* character/shadow2pcnng.one */
namespace Shadow2PCannonGreenFile {
enum Id {
    SWCNNG_BON = 0x2,
    SWCNNGRTE_BON = 0x3,
    SWCNNG_DFF = 0x4,
    SWCNNGEYEGLARE_DFF = 0x5,
    SWCNNGEYEL_DFF = 0x6,
    SWCNNGEYER_DFF = 0x7,
    SWCNNGGUNLIGHT_DFF = 0x8,
    SWCNNGRTE_DFF = 0x9,
    SHADOW2PCNNG_TXD = 0xA
};
} // namespace Shadow2PCannonGreenFile

#endif
