#ifndef GAME_GADGET_GADGETTYPEINFO_H
#define GAME_GADGET_GADGETTYPEINFO_H

#include "Game/System/TNumEdit.h"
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
    /* 0x24 */ TNumEdit *numEdit; /* the entry's control in a debug menu; null in every table */
};
CHECK_SIZEOF(GadgetParamInfo, 0x28);

/* What the label callback of a parameter table's entry receives (name inferred): the table, the
 * index of the entry and the parameter's value. GetParamName returns the name of the entry; a
 * callback that names values, such as CircusBall's for "type", returns a label for m_value
 * (behaviour inferred). */
class GadgetParamCursor {
  public:
    /* Give the entry's control, when it has one, a new range and with it a new value (names
     * inferred). No release calls them, but the compiler makes the RTTI records of their casts in
     * every file that includes this header. The linker keeps the whole .data or .rodata of 147 of
     * the game's C++ files, and in PAL (GUPP8P) of PalSel.cpp as well: the 78 of them that include
     * this header have the records, and the others do not. They stand in the order of the includes,
     * before or after those of CharaColliBase.h.
     *
     * The E3 2005 prototype (G9SJ8P) expands the one for integers in four label callbacks: that of
     * the Sample gadget's "Sint32" (0x801571FC) passes 100, 200 and 300, and those of BK_WINGLARGE,
     * BK_WINGSMALL and GUN_BEETLE (0x801E89D8, 0x801EA680 and 0x801ED7E4) limit a parameter to 0-3
     * or 0-8, depending on "AppearType". With this form the first one compiles to the prototype's
     * instructions; a const member would load m_index twice.
     *
     * Matching workaround: the one for floats is inferred. The records of TNumEditFloat follow
     * those of the other classes in each file, so a function here casts to it, and the prototype's
     * function does not. Revisit if a build with a call of it turns up. */
    void SetEditRange(float value, float min, float max) {
        const GadgetParamInfo &param = m_params[m_index];
        if (!param.numEdit || param.type != PARAM_SINGLE) {
            return;
        }
        if (TNumEditFloat *edit = dynamic_cast<TNumEditFloat *>(param.numEdit)) {
            edit->SetRange(value, min, max);
        }
    }
    void SetEditRange(int value, int min, int max) {
        const GadgetParamInfo &param = m_params[m_index];
        if (!param.numEdit) {
            return;
        }
        switch (param.type) {
        case PARAM_HEX:
            if (TNumEditHex *edit = dynamic_cast<TNumEditHex *>(param.numEdit)) {
                edit->SetRange(value, min, max);
            }
            break;
        case PARAM_SINT32:
        case PARAM_UINT32:
            if (TNumEditInt *edit = dynamic_cast<TNumEditInt *>(param.numEdit)) {
                edit->SetRange(value, min, max);
            }
            break;
        default:
            break;
        }
    }

    /* 0x0 */ const GadgetParamInfo *m_params;
    /* 0x4 */ s32 m_index;
    /* 0x8 */ s32 m_value;
    /* The label callbacks of the E_P_COLI and BK_TANK_COLI gadgets read this float when m_index
     * is 4, their fifth entry (USA (GUPE8P) 0x8025E860 and 0x80321320), and return a "no timer"
     * label unless it is above 0: the value of a PARAM_SINGLE entry, which both of them are (name
     * and meaning inferred from those two reads). */
    /* 0xC */ float m_floatValue;
};
/* The size covers the members that the reconstructed callbacks read. Nothing reconstructed creates
 * a cursor, so the full extent is unknown. */
CHECK_SIZEOF(GadgetParamCursor, 0x10);

/* The usual label callback: returns the name of the cursor's entry (name inferred). It is inline
 * because its address stands in the tables of many files and the linker keeps the copy of the first
 * one: FleetHolder.cpp's on the GameCube, PowerDeviceCage.cpp's in the PS2 release (SLUS-21261,
 * 0x2E95C0). */
inline const char *GetParamName(GadgetParamCursor *cursor) {
    return cursor->m_params[cursor->m_index].name;
}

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

/* All gadget types (GadgetList.cpp; name inferred), with a null entry at the end.
 * SetAdapter::m_typeIndex is an index into it. */
extern GadgetTypeInfo *g_gadgetTypeInfos[];

/* The table's descriptors in its order, each defined in the file of its gadget. The names are
 * inferred; the table's comments have the registered names. The descriptors that open and close a
 * group are declared in GadgetCommonData.h, GadgetStageData.h and VehicleResource.h, those of the
 * cars in TVehicleCar.h. */
extern GadgetTypeInfo g_sampleGadgetTypeInfo;
extern GadgetTypeInfo g_containerNormalGadgetTypeInfo;
extern GadgetTypeInfo g_containerHardGadgetTypeInfo;
extern GadgetTypeInfo g_containerUnbreakGadgetTypeInfo;
extern GadgetTypeInfo g_containerWeaponGadgetTypeInfo;
extern GadgetTypeInfo g_containerSecretGadgetTypeInfo;
extern GadgetTypeInfo g_balloonGadgetTypeInfo;
extern GadgetTypeInfo g_springGadgetTypeInfo;
extern GadgetTypeInfo g_dashPanelGadgetTypeInfo;
extern GadgetTypeInfo g_jumpBoardGadgetTypeInfo;
extern GadgetTypeInfo g_ringGadgetTypeInfo;
extern GadgetTypeInfo g_longSpringGadgetTypeInfo;
extern GadgetTypeInfo g_savePointGadgetTypeInfo;
extern GadgetTypeInfo g_weightGadgetTypeInfo;
extern GadgetTypeInfo g_goalRingGadgetTypeInfo;
extern GadgetTypeInfo g_switchGadgetTypeInfo;
extern GadgetTypeInfo g_dashRingGadgetTypeInfo;
extern GadgetTypeInfo g_targetSwitchGadgetTypeInfo;
extern GadgetTypeInfo g_bombGadgetTypeInfo;
extern GadgetTypeInfo g_fanGadgetTypeInfo;
extern GadgetTypeInfo g_secretKeyGadgetTypeInfo;
extern GadgetTypeInfo g_secretDoorGadgetTypeInfo;
extern GadgetTypeInfo g_blastBreakGadgetTypeInfo;
extern GadgetTypeInfo g_breakObjGadgetTypeInfo;
extern GadgetTypeInfo g_cageGadgetTypeInfo;
extern GadgetTypeInfo g_captureCageGadgetTypeInfo;
extern GadgetTypeInfo g_hintRingGadgetTypeInfo;
extern GadgetTypeInfo g_upDownReelGadgetTypeInfo;
extern GadgetTypeInfo g_itemBoxGadgetTypeInfo;
extern GadgetTypeInfo g_batteryArmyGadgetTypeInfo;
extern GadgetTypeInfo g_batteryBlackKillerGadgetTypeInfo;
extern GadgetTypeInfo g_fireGadgetTypeInfo;
extern GadgetTypeInfo g_energyCoreGadgetTypeInfo;
extern GadgetTypeInfo g_poisonGasGadgetTypeInfo;
extern GadgetTypeInfo g_warpHoleGadgetTypeInfo;
extern GadgetTypeInfo g_rocketBaseGadgetTypeInfo;
extern GadgetTypeInfo g_setVehicleGadgetTypeInfo;
extern GadgetTypeInfo g_setWeaponGadgetTypeInfo;
extern GadgetTypeInfo g_setCharacterGadgetTypeInfo;
extern GadgetTypeInfo g_blockChangeGadgetTypeInfo;
extern GadgetTypeInfo g_catchStickGadgetTypeInfo;
extern GadgetTypeInfo g_setParticleGadgetTypeInfo;
extern GadgetTypeInfo g_healingUnitGadgetTypeInfo;
extern GadgetTypeInfo g_setCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_fruitGadgetTypeInfo;
extern GadgetTypeInfo g_lightColliGadgetTypeInfo;
extern GadgetTypeInfo g_hintCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_debugMissionClearCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_darkSpinEntranceGadgetTypeInfo;
extern GadgetTypeInfo g_setGeneratorGadgetTypeInfo;
extern GadgetTypeInfo g_missionClearCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_hintControllerGadgetTypeInfo;
extern GadgetTypeInfo g_tankGadgetTypeInfo;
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
extern GadgetTypeInfo g_stickGadgetTypeInfo;
extern GadgetTypeInfo g_turnOverGadgetTypeInfo;
extern GadgetTypeInfo g_ornamentGadgetTypeInfo;
extern GadgetTypeInfo g_ornamentZoneGadgetTypeInfo;
extern GadgetTypeInfo g_breakableOrnamentGadgetTypeInfo;
extern GadgetTypeInfo g_breakableOrnamentZoneGadgetTypeInfo;
extern GadgetTypeInfo g_footingGadgetTypeInfo;
extern GadgetTypeInfo g_footingMovableGadgetTypeInfo;
extern GadgetTypeInfo g_elevatorGadgetTypeInfo;
extern GadgetTypeInfo g_doorGadgetTypeInfo;
extern GadgetTypeInfo g_damageBlockGadgetTypeInfo;
extern GadgetTypeInfo g_fanStageGadgetTypeInfo;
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
extern GadgetTypeInfo g_vineGadgetTypeInfo;
extern GadgetTypeInfo g_breakWallGadgetTypeInfo;
extern GadgetTypeInfo g_stretchGrassGadgetTypeInfo;
extern GadgetTypeInfo g_catapultGadgetTypeInfo;
extern GadgetTypeInfo g_eggBalloonGadgetTypeInfo;
extern GadgetTypeInfo g_eggBalloonColiGadgetTypeInfo;
extern GadgetTypeInfo g_secretDiskGadgetTypeInfo;
extern GadgetTypeInfo g_tornadoGadgetTypeInfo;
extern GadgetTypeInfo g_tornadoCollisionGadgetTypeInfo;
extern GadgetTypeInfo g_rollCircleGadgetTypeInfo;
extern GadgetTypeInfo g_poleHolderGadgetTypeInfo;
extern GadgetTypeInfo g_stoneStatueGadgetTypeInfo;
extern GadgetTypeInfo g_powerDeviceCageGadgetTypeInfo;
extern GadgetTypeInfo g_fleetHolderGadgetTypeInfo;
extern GadgetTypeInfo g_powerDeviceNakedGadgetTypeInfo;
extern GadgetTypeInfo g_rainEffectGadgetTypeInfo;
extern GadgetTypeInfo g_testNakazawaGadgetTypeInfo;
extern GadgetTypeInfo g_circusBallGadgetTypeInfo;
extern GadgetTypeInfo g_fireRingGadgetTypeInfo;
extern GadgetTypeInfo g_creamGadgetTypeInfo;
extern GadgetTypeInfo g_chaoHolderGadgetTypeInfo;
extern GadgetTypeInfo g_monsterGadgetTypeInfo;
extern GadgetTypeInfo g_monsterControlGadgetTypeInfo;
extern GadgetTypeInfo g_giantLanternGadgetTypeInfo;
extern GadgetTypeInfo g_coasterGadgetTypeInfo;
extern GadgetTypeInfo g_threatObjHolderGadgetTypeInfo;
extern GadgetTypeInfo g_shootingGameBalloonGadgetTypeInfo;
extern GadgetTypeInfo g_shootingGameScoreGadgetTypeInfo;
extern GadgetTypeInfo g_gongGadgetTypeInfo;
extern GadgetTypeInfo g_candleStickGadgetTypeInfo;
extern GadgetTypeInfo g_circusPoleGadgetTypeInfo;
extern GadgetTypeInfo g_morphDoorGadgetTypeInfo;
extern GadgetTypeInfo g_cityChaosEmeraldGadgetTypeInfo;
extern GadgetTypeInfo g_fallBuildingHolderGadgetTypeInfo;
extern GadgetTypeInfo g_cityLaserHolderGadgetTypeInfo;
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
extern GadgetTypeInfo g_elecSearchLightGadgetTypeInfo;
extern GadgetTypeInfo g_elecPanelGadgetTypeInfo;
extern GadgetTypeInfo g_elecBarGadgetTypeInfo;
extern GadgetTypeInfo g_elecSecurityCodeGeneratorGadgetTypeInfo;
extern GadgetTypeInfo g_elecBlockGadgetTypeInfo;
extern GadgetTypeInfo g_elecCristalWallGadgetTypeInfo;
extern GadgetTypeInfo g_elecCristalWallSwitchGadgetTypeInfo;
extern GadgetTypeInfo g_elecBarrierGadgetTypeInfo;
extern GadgetTypeInfo g_elecCoreProgramGadgetTypeInfo;
extern GadgetTypeInfo g_elecBombGadgetTypeInfo;
extern GadgetTypeInfo g_elecAccessPanelGadgetTypeInfo;
extern GadgetTypeInfo g_elecFanGadgetTypeInfo;
extern GadgetTypeInfo g_springPanelGadgetTypeInfo;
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
extern GadgetTypeInfo g_gunSoldierGadgetTypeInfo;
}
extern GadgetTypeInfo g_gunBeetleGadgetTypeInfo;
namespace GunBigfoot {
extern GadgetTypeInfo g_gunBigfootGadgetTypeInfo;
}
extern GadgetTypeInfo g_gunRobotGadgetTypeInfo;
namespace BkGiant {
extern GadgetTypeInfo g_bkGiantGadgetTypeInfo;
}
extern GadgetTypeInfo g_bkSoldierGadgetTypeInfo;
extern GadgetTypeInfo g_bkWingLargeGadgetTypeInfo;
extern GadgetTypeInfo g_bkWingSmallGadgetTypeInfo;
extern GadgetTypeInfo g_bkWormGadgetTypeInfo;
extern GadgetTypeInfo g_bkLarvaGadgetTypeInfo;
namespace BkChaos {
extern GadgetTypeInfo g_bkChaosGadgetTypeInfo;
}
namespace BkNinja {
extern GadgetTypeInfo g_bkNinjaGadgetTypeInfo;
}
extern GadgetTypeInfo g_eggPawnGadgetTypeInfo;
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
