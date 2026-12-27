#ifndef GAME_GADGETTYPEINFO_H
#define GAME_GADGETTYPEINFO_H

#include <dolphin/types.h>
#include "layout_check.h"

class SetAdapter;
class GadgetParamCursor;

/* How a parameter is stored and shown (name inferred). The Sample gadget has one parameter of each
 * type, named "Sint32", "Uint32", "Hex" and "Single". */
enum GadgetParamType { PARAM_END, PARAM_SINT32, PARAM_UINT32, PARAM_HEX, PARAM_SINGLE };

/* One parameter of a gadget type (name inferred); an entry of PARAM_END ends the table. An object
 * in a set file has one word for each entry of its type's table, in the same order: all but ten of
 * the 26536 objects on the USA disc (GUPE8P) do. The parameter's name is a text such as "range" or
 * "0:SOFT 1:HARD".
 *
 * The names of the values are inferred: in every entry the default lies between the other two, and
 * 126889 of the 126942 words of those objects lie between their entry's minimum and maximum. No
 * code reads the values. */
struct GadgetParamInfo {
    /* 0x00 */ GadgetParamType type;
    /* 0x04 */ const char *name;
    /* For PARAM_SINT32, PARAM_UINT32 and PARAM_HEX, else 0. */
    /* 0x08 */ s32 intDefault;
    /* 0x0C */ s32 intMin;
    /* 0x10 */ s32 intMax;
    /* For PARAM_SINGLE, else 0. */
    /* 0x14 */ float floatDefault;
    /* 0x18 */ float floatMin;
    /* 0x1C */ float floatMax;
    /* 0x20 */ const char *(*getLabel)(GadgetParamCursor *cursor); /* name inferred */
    /* 0x24 */ u32 field_0x24;                                     /* 0 in every entry */
};
CHECK_SIZEOF(GadgetParamInfo, 0x28);

/* The usual label callback: returns the name of the cursor's entry (name inferred). */
const char *GetParamName(GadgetParamCursor *cursor);

/* The descriptor of a gadget type (name inferred). Each gadget's file defines one, and
 * g_gadgetTypeInfos lists them all. */
struct GadgetTypeInfo {
    /* The present stage has objects of the type or needs what it loads
     * (SetDataControl::SelectGadgetTypes). */
    enum { FLAG_SELECTED = 0x1 };

    /* 0x00 */ const char *name; /* registered type name, e.g. "ELEC_EXIT" */
    /* The two hooks: the first loads what the gadgets of the type need, the second frees it. The
     * hooks that print their own name, those of the weapons and vehicles, print "%s::Initialize"
     * and "%s::Finalize" (names inferred from them). */
    /* 0x04 */ void (*initialize)(void);
    /* 0x08 */ void (*finalize)(void);
    /* 0x0C */ void (*create)(SetAdapter *owner);
    /* Null, or an empty function in the descriptors of the BLACK_BULL, HEAVY_DOG, BLACK_DOOM,
     * EGG_MECA, DEVIL_DOOM and DIABLON bosses. Nothing calls it, so its parameters and its result
     * are unknown. */
    /* 0x10 */ void (*field_0x10)(void);
    /* The flags (SetAdapter::Flag) that an object of the type gets as a rule. No code reads them;
     * the name is inferred from the set files of the USA disc (GUPE8P). FLAG_ALWAYS_IN_RANGE stands
     * in five descriptors: 128 of the 164 objects of these types have it, and 9 of the 26372
     * others. FLAG_SAVED stands in that of the save points: 27 of the 166 have it, and no other
     * object. 0x80 stands in 82 descriptors without a create function; the set files have no object
     * of these types. */
    /* 0x14 */ u32 defaultFlags;
    /* The number of the type in the set files (SetAdapterRecord::kind) and in setid.bin. */
    /* 0x18 */ u16 id;
    /* 1 for gadgets, 2 for enemies and bosses, 4 for types that only load resources, such as the
     * weapons and the partners. No code reads it (name inferred). */
    /* 0x1A */ u8 category;
    /* FLAG_SELECTED, or 0x80 from the start in the descriptors of EGG_BALLOON, BK_TANK and
     * ESCAPE_PLANE (meaning unknown). */
    /* 0x1B */ u8 flags;
    /* The range (SetAdapterRecord::range) that an object of the type gets as a rule. No code reads
     * it; the name is inferred from the set files. Of the types that have objects there, 10 of the
     * 15 with 5 here have 5 as the most frequent range of their objects, 3 of the 4 with 20 have 20
     * and 97 of the 168 with 10 have 10. */
    /* 0x1C */ u8 defaultRange;
    /* 0x20 */ const GadgetParamInfo *params; /* null or empty if no parameters */
};
CHECK_SIZEOF(GadgetTypeInfo, 0x24);

/* All gadget types (Game/GadgetList.cpp; name inferred), with a null entry at the end.
 * SetAdapter::m_typeIndex is an index into it. */
extern GadgetTypeInfo *g_gadgetTypeInfos[];

/* The table's descriptors in its order, each defined in the file of its gadget. The names are
 * placeholders after the addresses in USA (GUPE8P), or inferred; the table's comments have the
 * registered names. The descriptors that open and close a group are declared in GadgetCommonData.h,
 * GadgetStageData.h and VehicleResource.h, those of the cars in TVehicleCar.h. */
extern GadgetTypeInfo g_sampleGadgetTypeInfo;
extern GadgetTypeInfo lbl_80525470;
extern GadgetTypeInfo lbl_80525658;
extern GadgetTypeInfo lbl_805257A4;
extern GadgetTypeInfo lbl_805258A4;
extern GadgetTypeInfo g_containerSecretGadgetTypeInfo;
extern GadgetTypeInfo lbl_80524708;
extern GadgetTypeInfo lbl_80527898;
extern GadgetTypeInfo lbl_80525A14;
extern GadgetTypeInfo lbl_80526784;
extern GadgetTypeInfo lbl_80526BE4;
extern GadgetTypeInfo lbl_8052686C;
extern GadgetTypeInfo lbl_80526EA0;
extern GadgetTypeInfo lbl_80528344;
extern GadgetTypeInfo lbl_805261AC;
extern GadgetTypeInfo lbl_80527B40;
extern GadgetTypeInfo lbl_80525AFC;
extern GadgetTypeInfo lbl_80527D0C;
extern GadgetTypeInfo lbl_80524C78;
extern GadgetTypeInfo lbl_80525E24;
extern GadgetTypeInfo lbl_805271CC;
extern GadgetTypeInfo lbl_80527158;
extern GadgetTypeInfo lbl_805249F4;
extern GadgetTypeInfo lbl_80524E90;
extern GadgetTypeInfo lbl_80524FCC;
extern GadgetTypeInfo lbl_80525118;
extern GadgetTypeInfo lbl_80526490;
extern GadgetTypeInfo lbl_80527FC0;
extern GadgetTypeInfo lbl_805265B0;
extern GadgetTypeInfo lbl_80524840;
extern GadgetTypeInfo lbl_80524920;
extern GadgetTypeInfo lbl_80525FA4;
extern GadgetTypeInfo lbl_80525BBC;
extern GadgetTypeInfo lbl_805269C4;
extern GadgetTypeInfo lbl_805280DC;
extern GadgetTypeInfo lbl_80526D4C;
extern GadgetTypeInfo lbl_80527670;
extern GadgetTypeInfo lbl_80527734;
extern GadgetTypeInfo g_setCharacterGadgetTypeInfo;
extern GadgetTypeInfo lbl_80524BD4;
extern GadgetTypeInfo lbl_80525278;
extern GadgetTypeInfo lbl_805275B8;
extern GadgetTypeInfo lbl_80526234;
extern GadgetTypeInfo lbl_80527440;
extern GadgetTypeInfo lbl_805260A4;
extern GadgetTypeInfo g_lightColliGadgetTypeInfo;
extern GadgetTypeInfo g_hintCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_debugMissionClearCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_darkSpinEntranceGadgetTypeInfo;
extern GadgetTypeInfo g_setGeneratorGadgetTypeInfo;
extern GadgetTypeInfo g_missionClearCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_hintControllerGadgetTypeInfo;
extern GadgetTypeInfo lbl_80527E30;
extern GadgetTypeInfo g_setSeLoopGadgetTypeInfo;
extern GadgetTypeInfo g_setSeOneShotGadgetTypeInfo;
extern GadgetTypeInfo g_weaponDataStartGadgetTypeInfo;
extern GadgetTypeInfo g_handGunGadgetTypeInfo;
extern GadgetTypeInfo g_subMachineGunGadgetTypeInfo;
extern GadgetTypeInfo g_autoRifleGadgetTypeInfo;
extern GadgetTypeInfo g_antiAircraftRifleGadgetTypeInfo;
extern GadgetTypeInfo g_vulcanGadgetTypeInfo;
extern GadgetTypeInfo g_eggGunGadgetTypeInfo;
extern GadgetTypeInfo g_lightShotGadgetTypeInfo;
extern GadgetTypeInfo g_flashShotGadgetTypeInfo;
extern GadgetTypeInfo g_ringShotGadgetTypeInfo;
extern GadgetTypeInfo g_heavyShotGadgetTypeInfo;
extern GadgetTypeInfo g_grenadeGadgetTypeInfo;
extern GadgetTypeInfo g_bazookaGadgetTypeInfo;
extern GadgetTypeInfo g_tankCannonGadgetTypeInfo;
extern GadgetTypeInfo g_blackBarrelGadgetTypeInfo;
extern GadgetTypeInfo g_bigBarrelGadgetTypeInfo;
extern GadgetTypeInfo g_eggBazookaGadgetTypeInfo;
extern GadgetTypeInfo g_antiTankMissileGadgetTypeInfo;
extern GadgetTypeInfo g_rocketLauncher4GadgetTypeInfo;
extern GadgetTypeInfo g_rocketLauncher8GadgetTypeInfo;
extern GadgetTypeInfo g_wormShooterGadgetTypeInfo;
extern GadgetTypeInfo g_wideWormShooterGadgetTypeInfo;
extern GadgetTypeInfo g_bigWormShooterGadgetTypeInfo;
extern GadgetTypeInfo g_vacuumPodGadgetTypeInfo;
extern GadgetTypeInfo g_laserRifleGadgetTypeInfo;
extern GadgetTypeInfo g_splitterGadgetTypeInfo;
extern GadgetTypeInfo g_reflectorGadgetTypeInfo;
extern GadgetTypeInfo g_SurvivalKnifeGadgetTypeInfo;
extern GadgetTypeInfo g_blackSwordGadgetTypeInfo;
extern GadgetTypeInfo g_darkHammerGadgetTypeInfo;
extern GadgetTypeInfo g_EggSpearGadgetTypeInfo;
extern GadgetTypeInfo g_weaponDataEndGadgetTypeInfo;
extern GadgetTypeInfo lbl_80527A10;
extern GadgetTypeInfo lbl_80527E0C;
extern GadgetTypeInfo lbl_80524490;
extern GadgetTypeInfo lbl_805244B4;
extern GadgetTypeInfo lbl_80524340;
extern GadgetTypeInfo lbl_80524364;
extern GadgetTypeInfo lbl_80529D68;
extern GadgetTypeInfo lbl_8052A0B0;
extern GadgetTypeInfo lbl_80529CB0;
extern GadgetTypeInfo lbl_805299D4;
extern GadgetTypeInfo lbl_805297F8;
extern GadgetTypeInfo lbl_80525E48;
extern GadgetTypeInfo g_Stick0100GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0200GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0201GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0202GadgetTypeInfo;
extern GadgetTypeInfo g_Torch0300GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0301GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0302GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0400GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0401GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0402GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0403GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0404GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0501GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0502GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0503GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0504GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0600GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0601GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0602GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0603GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0604GadgetTypeInfo;
extern GadgetTypeInfo g_Stick0700GadgetTypeInfo;
extern GadgetTypeInfo lbl_8052A494;
extern GadgetTypeInfo lbl_80529534;
extern GadgetTypeInfo lbl_8052A2F0;
extern GadgetTypeInfo lbl_80529744;
extern GadgetTypeInfo lbl_80529AF4;
extern GadgetTypeInfo g_eggBalloonColiGadgetTypeInfo;
extern GadgetTypeInfo g_secretDiskGadgetTypeInfo;
extern GadgetTypeInfo lbl_80523E08;
extern GadgetTypeInfo lbl_80523F50;
extern GadgetTypeInfo lbl_805234EC;
extern GadgetTypeInfo lbl_8052383C;
extern GadgetTypeInfo lbl_80523BE0;
extern GadgetTypeInfo lbl_80523090;
extern GadgetTypeInfo lbl_80522E90;
extern GadgetTypeInfo lbl_805231C8;
extern GadgetTypeInfo lbl_805232D8;
extern GadgetTypeInfo g_testNakazawaGadgetTypeInfo;
extern GadgetTypeInfo lbl_80528744;
extern GadgetTypeInfo lbl_80528B74;
extern GadgetTypeInfo lbl_80528AB0;
extern GadgetTypeInfo lbl_805285D8;
extern GadgetTypeInfo lbl_80528DEC;
extern GadgetTypeInfo lbl_80528F9C;
extern GadgetTypeInfo g_giantLanternGadgetTypeInfo;
extern GadgetTypeInfo lbl_805289AC;
extern GadgetTypeInfo lbl_80529404;
extern GadgetTypeInfo lbl_805291B8;
extern GadgetTypeInfo lbl_805292FC;
extern GadgetTypeInfo lbl_80528C94;
extern GadgetTypeInfo lbl_805284B0;
extern GadgetTypeInfo lbl_80528804;
extern GadgetTypeInfo lbl_80529A04;
extern GadgetTypeInfo lbl_80523F9C;
extern GadgetTypeInfo lbl_805241D8;
extern GadgetTypeInfo lbl_805240A0;
extern GadgetTypeInfo g_cityGadgetGadgetTypeInfo;
extern GadgetTypeInfo g_helicopterGadgetTypeInfo;
extern GadgetTypeInfo g_cityBombBigGadgetTypeInfo;
extern GadgetTypeInfo g_cityBombSmallGadgetTypeInfo;
extern GadgetTypeInfo g_bkTankGadgetTypeInfo;
extern GadgetTypeInfo g_bkTankColiGadgetTypeInfo;
extern GadgetTypeInfo g_gunBuildingGadgetTypeInfo;
extern GadgetTypeInfo g_breakRoadGadgetTypeInfo;
extern GadgetTypeInfo g_fallRoadGadgetTypeInfo;
extern GadgetTypeInfo g_elecCircuitGadgetTypeInfo;
extern GadgetTypeInfo g_elecCircuitEntranceGadgetTypeInfo;
extern GadgetTypeInfo g_elecCircuitExitGadgetTypeInfo;
extern GadgetTypeInfo lbl_8052A8BC;
extern GadgetTypeInfo g_elecPanelGadgetTypeInfo;
extern GadgetTypeInfo lbl_8052A6E8;
extern GadgetTypeInfo lbl_8052AAF0;
extern GadgetTypeInfo lbl_8052ACC0;
extern GadgetTypeInfo g_elecCristalWallGadgetTypeInfo;
extern GadgetTypeInfo g_elecCristalWallSwitchGadgetTypeInfo;
extern GadgetTypeInfo g_elecBarrierGadgetTypeInfo;
extern GadgetTypeInfo g_elecCoreProgramGadgetTypeInfo;
extern GadgetTypeInfo g_elecBombGadgetTypeInfo;
extern GadgetTypeInfo g_elecAccessPanelGadgetTypeInfo;
extern GadgetTypeInfo g_elecFanGadgetTypeInfo;
extern GadgetTypeInfo lbl_8052ADE8;
extern GadgetTypeInfo g_elecFireWallGadgetTypeInfo;
extern GadgetTypeInfo g_elecCubeGadgetTypeInfo;
extern GadgetTypeInfo g_elecSmallCubeGadgetTypeInfo;
extern GadgetTypeInfo g_elecPillarGadgetTypeInfo;
extern GadgetTypeInfo g_elecSmallPillarGadgetTypeInfo;
extern GadgetTypeInfo g_elecWakkaGadgetTypeInfo;
extern GadgetTypeInfo g_elecKyuuGadgetTypeInfo;
extern GadgetTypeInfo g_elecRollHexaGadgetTypeInfo;
extern GadgetTypeInfo g_elecCoreWallGadgetTypeInfo;
extern GadgetTypeInfo g_elecFootingRotateGadgetTypeInfo;
extern GadgetTypeInfo g_elecCircuitColliGadgetTypeInfo;
extern GadgetTypeInfo g_bombingWallGadgetTypeInfo;
extern GadgetTypeInfo g_researcherGadgetTypeInfo;
extern GadgetTypeInfo g_bombServerGadgetTypeInfo;
extern GadgetTypeInfo g_gunLiftGadgetTypeInfo;
extern GadgetTypeInfo g_defenseSystemGadgetTypeInfo;
extern GadgetTypeInfo g_defenseShieldGadgetTypeInfo;
extern GadgetTypeInfo g_meteorGadgetTypeInfo;
extern GadgetTypeInfo g_meteorsHolderGadgetTypeInfo;
extern GadgetTypeInfo g_grindGadgetGadgetTypeInfo;
extern GadgetTypeInfo g_arkCannonGadgetTypeInfo;
extern GadgetTypeInfo g_spaceGadgetGadgetTypeInfo;
extern GadgetTypeInfo g_gravityChangeSwitchGadgetTypeInfo;
extern GadgetTypeInfo g_gravityChangeZoneGadgetTypeInfo;
extern GadgetTypeInfo g_gravityChangeCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_gravitySignBoardGadgetTypeInfo;
extern GadgetTypeInfo g_arkLaserGadgetTypeInfo;
extern GadgetTypeInfo g_backDropGadgetTypeInfo;
extern GadgetTypeInfo g_footingBreakGadgetTypeInfo;
extern GadgetTypeInfo g_footingRollGadgetTypeInfo;
extern GadgetTypeInfo g_securityLaserGadgetTypeInfo;
extern GadgetTypeInfo g_superComputerGadgetTypeInfo;
extern GadgetTypeInfo g_magmaGuardGadgetTypeInfo;
extern GadgetTypeInfo g_closeWallGadgetTypeInfo;
extern GadgetTypeInfo g_defenseWallGadgetTypeInfo;
extern GadgetTypeInfo g_popFootingGadgetTypeInfo;
extern GadgetTypeInfo g_railSwitchGadgetTypeInfo;
extern GadgetTypeInfo g_baseDoorGadgetTypeInfo;
extern GadgetTypeInfo g_escapePlaneGadgetTypeInfo;
extern GadgetTypeInfo g_escapePlaneColiGadgetTypeInfo;
extern GadgetTypeInfo g_escapePlaneRailGadgetTypeInfo;
extern GadgetTypeInfo g_watchCameraGadgetTypeInfo;
extern GadgetTypeInfo g_magmaGadgetTypeInfo;
extern GadgetTypeInfo g_baShieldGadgetTypeInfo;
extern GadgetTypeInfo g_bdHologramGadgetTypeInfo;
extern GadgetTypeInfo g_baSwitchGadgetTypeInfo;
extern GadgetTypeInfo g_baMineGadgetTypeInfo;
extern GadgetTypeInfo g_suctionPillarGadgetTypeInfo;
extern GadgetTypeInfo g_baGunShipGadgetTypeInfo;
extern GadgetTypeInfo g_bdTrueGadgetTypeInfo;
extern GadgetTypeInfo g_enemyEntryStartGadgetTypeInfo;
namespace GunSoldier {
extern GadgetTypeInfo lbl_80538760;
}
extern GadgetTypeInfo lbl_80536050;
namespace GunBigfoot {
extern GadgetTypeInfo g_gunBigfootGadgetTypeInfo;
}
extern GadgetTypeInfo lbl_805373A4;
namespace BkGiant {
extern GadgetTypeInfo g_bkGiantGadgetTypeInfo;
}
extern GadgetTypeInfo lbl_80530D68;
extern GadgetTypeInfo lbl_805326C0;
extern GadgetTypeInfo lbl_80533A98;
extern GadgetTypeInfo lbl_80534AE4;
extern GadgetTypeInfo lbl_8053081C;
namespace BkChaos {
extern GadgetTypeInfo g_bkChaosGadgetTypeInfo;
}
namespace BkNinja {
extern GadgetTypeInfo g_bkNinjaGadgetTypeInfo;
}
extern GadgetTypeInfo lbl_8052C3BC;
namespace EggPierrot {
extern GadgetTypeInfo g_eggPierrotGadgetTypeInfo;
}
namespace EggShadowAndroid {
extern GadgetTypeInfo g_eggShadowAndroidGadgetTypeInfo;
}
extern GadgetTypeInfo g_blackBull0210GadgetTypeInfo;
extern GadgetTypeInfo g_blackBull0412GadgetTypeInfo;
extern GadgetTypeInfo g_heavyDog0410GadgetTypeInfo;
extern GadgetTypeInfo g_heavyDog0510GadgetTypeInfo;
extern GadgetTypeInfo g_blackDoomGadgetTypeInfo;
extern GadgetTypeInfo g_eggMeca310GadgetTypeInfo;
extern GadgetTypeInfo g_eggMeca411GadgetTypeInfo;
extern GadgetTypeInfo g_eggMeca511GadgetTypeInfo;
extern GadgetTypeInfo g_diablonGadgetTypeInfo;
extern GadgetTypeInfo g_eggLastMechGadgetTypeInfo;
extern GadgetTypeInfo g_devilDoomGadgetTypeInfo;
extern GadgetTypeInfo g_enemyEntryEndGadgetTypeInfo;
extern GadgetTypeInfo g_walkerGadgetTypeInfo;
extern GadgetTypeInfo g_walkerCannonGadgetTypeInfo;
extern GadgetTypeInfo g_airSaucerGadgetTypeInfo;
extern GadgetTypeInfo g_airWingGadgetTypeInfo;
extern GadgetTypeInfo g_airBoltGadgetTypeInfo;
extern GadgetTypeInfo g_sonicGadgetTypeInfo;
extern GadgetTypeInfo g_tailsGadgetTypeInfo;
extern GadgetTypeInfo g_knucklesGadgetTypeInfo;
extern GadgetTypeInfo g_amyGadgetTypeInfo;
extern GadgetTypeInfo g_rougeGadgetTypeInfo;
extern GadgetTypeInfo g_omegaGadgetTypeInfo;
extern GadgetTypeInfo g_vectorGadgetTypeInfo;
extern GadgetTypeInfo g_espioGadgetTypeInfo;
extern GadgetTypeInfo g_mariaGadgetTypeInfo;
extern GadgetTypeInfo g_charmyGadgetTypeInfo;
extern GadgetTypeInfo g_eggmanGadgetTypeInfo;
extern GadgetTypeInfo g_doomsEyeGadgetTypeInfo;

#endif
