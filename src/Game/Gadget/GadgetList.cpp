/* The table of all gadget types, and two functions that gadgets use. The file name is inferred:
 * here the files are linked in alphabetical order, and this one lies between GadgetCrash3D and
 * GadgetModelInfo. That the table belongs to it is inferred too: in USA (GUPE8P) and in the PS2
 * release (SLUS-21261, 0x789230) it lies between the data of those two, and no other file's code
 * stands between theirs. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Common/CharInfo.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetCommonData.h"
#include "Game/Gadget/GadgetStageData.h"
#include "Game/Gadget/GadgetTypeInfo.h"
/* Nothing here uses LightColli.h. The file's .sbss is the instance pointer of its manager class
 * (USA (GUPE8P) 0x805EF208), so the original file includes the class (see Singleton.h). */
#include "Game/Gadget/Common/LightColli.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Vehicle/TVehicleCar.h"
#include "Game/Vehicle/VehicleResource.h"

using Sonicteam::System::Geometry::Line;

/* Behind each entry stands its index, and for most types the name in the descriptor. */
GadgetTypeInfo *g_gadgetTypeInfos[] = {
    &g_gadgetCommonDataStartGadgetTypeInfo,              /* 0x000 GadgetCommonDataStart */
    &g_sampleGadgetTypeInfo,                             /* 0x001 Sample */
    &g_containerNormalGadgetTypeInfo,                    /* 0x002 CONTAINER */
    &g_containerHardGadgetTypeInfo,                      /* 0x003 HRD_CONTAINER */
    &g_containerUnbreakGadgetTypeInfo,                   /* 0x004 UNBRK_CONTAINER */
    &g_containerWeaponGadgetTypeInfo,                    /* 0x005 WEAPON_CONTAINER */
    &g_containerSecretGadgetTypeInfo,                    /* 0x006 SECRET CONTAINER */
    &g_balloonGadgetTypeInfo,                            /* 0x007 BALLOON */
    &g_springGadgetTypeInfo,                             /* 0x008 SPRING */
    &g_dashPanelGadgetTypeInfo,                          /* 0x009 DASHPANEL */
    &g_jumpBoardGadgetTypeInfo,                          /* 0x00A JUMP_BOARD */
    &g_ringGadgetTypeInfo,                               /* 0x00B RING */
    &g_longSpringGadgetTypeInfo,                         /* 0x00C LONGSPRING */
    &g_savePointGadgetTypeInfo,                          /* 0x00D SAVEPOINT */
    &g_weightGadgetTypeInfo,                             /* 0x00E WEIGHT */
    &g_goalRingGadgetTypeInfo,                           /* 0x00F GOALRING */
    &g_switchGadgetTypeInfo,                             /* 0x010 SWITCH */
    &g_dashRingGadgetTypeInfo,                           /* 0x011 DASHRING */
    &g_targetSwitchGadgetTypeInfo,                       /* 0x012 TARGETSWITCH */
    &g_bombGadgetTypeInfo,                               /* 0x013 BOMB */
    &g_fanGadgetTypeInfo,                                /* 0x014 FAN */
    &g_secretKeyGadgetTypeInfo,                          /* 0x015 SECRETKEY */
    &g_secretDoorGadgetTypeInfo,                         /* 0x016 SECRETDOOR */
    &g_blastBreakGadgetTypeInfo,                         /* 0x017 BREAK_BLAST */
    &g_breakObjGadgetTypeInfo,                           /* 0x018 BRK_OBJ */
    &g_cageGadgetTypeInfo,                               /* 0x019 CAGE */
    &g_captureCageGadgetTypeInfo,                        /* 0x01A CAPTURE_CAGE */
    &g_hintRingGadgetTypeInfo,                           /* 0x01B HINTRING */
    &g_upDownReelGadgetTypeInfo,                         /* 0x01C UD_REEL */
    &g_itemBoxGadgetTypeInfo,                            /* 0x01D ITEM_BOX */
    &g_batteryArmyGadgetTypeInfo,                        /* 0x01E */
    &g_batteryBlackKillerGadgetTypeInfo,                 /* 0x01F */
    &g_fireGadgetTypeInfo,                               /* 0x020 FIRE */
    &g_energyCoreGadgetTypeInfo,                         /* 0x021 ENERGY_CORE */
    &g_poisonGasGadgetTypeInfo,                          /* 0x022 POISON_GAS */
    &g_warpHoleGadgetTypeInfo,                           /* 0x023 WARP_HOLE */
    &g_rocketBaseGadgetTypeInfo,                         /* 0x024 ROCKET */
    &g_setVehicleGadgetTypeInfo,                         /* 0x025 SET_VEHICLE */
    &g_setWeaponGadgetTypeInfo,                          /* 0x026 SET_WEAPON */
    &g_setCharacterGadgetTypeInfo,                       /* 0x027 SET_CHARACTOR */
    &g_blockChangeGadgetTypeInfo,                        /* 0x028 BlockChange */
    &g_catchStickGadgetTypeInfo,                         /* 0x029 CATCHSTICK */
    &g_setParticleGadgetTypeInfo,                        /* 0x02A PARTICLE */
    &g_healingUnitGadgetTypeInfo,                        /* 0x02B HEALING_UNIT */
    &g_setCollisionGadgetTypeInfo,                       /* 0x02C SETCOLLISION */
    &g_fruitGadgetTypeInfo,                              /* 0x02D Fruit */
    &g_lightColliGadgetTypeInfo,                         /* 0x02E LIGHT_COLI */
    &g_hintCollisionGadgetTypeInfo,                      /* 0x02F HINT COLLISION */
    &g_debugMissionClearCollisionGadgetTypeInfo,         /* 0x030 DebugDebugMissionClearCollision */
    &g_darkSpinEntranceGadgetTypeInfo,                   /* 0x031 DARKSPINENTRANCE */
    &g_setGeneratorGadgetTypeInfo,                       /* 0x032 SET GENERATOR */
    &g_missionClearCollisionGadgetTypeInfo,              /* 0x033 MissionClearCollision */
    &g_hintControllerGadgetTypeInfo,                     /* 0x034 HINT CONTROLLER */
    &g_tankGadgetTypeInfo,                               /* 0x035 TANK */
    &g_setSeLoopGadgetTypeInfo,                          /* 0x036 SET_SE_LOOP */
    &g_setSeOneShotGadgetTypeInfo,                       /* 0x037 SET_SE_ONESHOT */
    &g_gadgetCommonDataEndGadgetTypeInfo,                /* 0x038 GadgetCommonDataEnd */
    &g_weaponDataStartGadgetTypeInfo,                    /* 0x039 WeaponDataStart */
    &g_handGunGadgetTypeInfo,                            /* 0x03A */
    &g_subMachineGunGadgetTypeInfo,                      /* 0x03B */
    &g_autoRifleGadgetTypeInfo,                          /* 0x03C */
    &g_antiAircraftRifleGadgetTypeInfo,                  /* 0x03D */
    &g_vulcanGadgetTypeInfo,                             /* 0x03E */
    &g_eggGunGadgetTypeInfo,                             /* 0x03F */
    &g_lightShotGadgetTypeInfo,                          /* 0x040 */
    &g_flashShotGadgetTypeInfo,                          /* 0x041 */
    &g_ringShotGadgetTypeInfo,                           /* 0x042 */
    &g_heavyShotGadgetTypeInfo,                          /* 0x043 */
    &g_grenadeGadgetTypeInfo,                            /* 0x044 */
    &g_bazookaGadgetTypeInfo,                            /* 0x045 */
    &g_tankCannonGadgetTypeInfo,                         /* 0x046 */
    &g_blackBarrelGadgetTypeInfo,                        /* 0x047 */
    &g_bigBarrelGadgetTypeInfo,                          /* 0x048 */
    &g_eggBazookaGadgetTypeInfo,                         /* 0x049 */
    &g_antiTankMissileGadgetTypeInfo,                    /* 0x04A */
    &g_rocketLauncher4GadgetTypeInfo,                    /* 0x04B */
    &g_rocketLauncher8GadgetTypeInfo,                    /* 0x04C */
    &g_wormShooterGadgetTypeInfo,                        /* 0x04D */
    &g_wideWormShooterGadgetTypeInfo,                    /* 0x04E */
    &g_bigWormShooterGadgetTypeInfo,                     /* 0x04F */
    &g_vacuumPodGadgetTypeInfo,                          /* 0x050 */
    &g_laserRifleGadgetTypeInfo,                         /* 0x051 */
    &g_splitterGadgetTypeInfo,                           /* 0x052 */
    &g_reflectorGadgetTypeInfo,                          /* 0x053 */
    &g_SurvivalKnifeGadgetTypeInfo,                      /* 0x054 */
    &g_blackSwordGadgetTypeInfo,                         /* 0x055 */
    &g_darkHammerGadgetTypeInfo,                         /* 0x056 */
    &g_EggSpearGadgetTypeInfo,                           /* 0x057 */
    &g_weaponDataEndGadgetTypeInfo,                      /* 0x058 WeaponDataEnd */
    &g_gadgetStageDataStartGadgetTypeInfo,               /* 0x059 GadgetStageDataStart */
    &g_stickGadgetTypeInfo,                              /* 0x05A STICK */
    &g_turnOverGadgetTypeInfo,                           /* 0x05B TURNOVER */
    &g_ornamentGadgetTypeInfo,                           /* 0x05C ART WORK */
    &g_ornamentZoneGadgetTypeInfo,                       /* 0x05D ART WORK ZONE */
    &g_breakableOrnamentGadgetTypeInfo,                  /* 0x05E ART GADGET */
    &g_breakableOrnamentZoneGadgetTypeInfo,              /* 0x05F ART GADGET ZONE */
    &g_footingGadgetTypeInfo,                            /* 0x060 FOOTING */
    &g_footingMovableGadgetTypeInfo,                     /* 0x061 MOVE_FOOTING */
    &g_elevatorGadgetTypeInfo,                           /* 0x062 ELEVATOR */
    &g_doorGadgetTypeInfo,                               /* 0x063 DOOR */
    &g_damageBlockGadgetTypeInfo,                        /* 0x064 DAMAGE BLOCK */
    &g_fanStageGadgetTypeInfo,                           /* 0x065 FAN STAGE */
    &g_Stick0100GadgetTypeInfo,                          /* 0x066 */
    &g_Stick0200GadgetTypeInfo,                          /* 0x067 */
    &g_Stick0201GadgetTypeInfo,                          /* 0x068 */
    &g_Stick0202GadgetTypeInfo,                          /* 0x069 */
    &g_Torch0300GadgetTypeInfo,                          /* 0x06A */
    &g_Stick0301GadgetTypeInfo,                          /* 0x06B */
    &g_Stick0302GadgetTypeInfo,                          /* 0x06C */
    &g_Stick0400GadgetTypeInfo,                          /* 0x06D */
    &g_Stick0401GadgetTypeInfo,                          /* 0x06E */
    &g_Stick0402GadgetTypeInfo,                          /* 0x06F */
    &g_Stick0403GadgetTypeInfo,                          /* 0x070 */
    &g_Stick0404GadgetTypeInfo,                          /* 0x071 */
    &g_Stick0501GadgetTypeInfo,                          /* 0x072 */
    &g_Stick0502GadgetTypeInfo,                          /* 0x073 */
    &g_Stick0503GadgetTypeInfo,                          /* 0x074 */
    &g_Stick0504GadgetTypeInfo,                          /* 0x075 */
    &g_Stick0600GadgetTypeInfo,                          /* 0x076 */
    &g_Stick0601GadgetTypeInfo,                          /* 0x077 */
    &g_Stick0602GadgetTypeInfo,                          /* 0x078 */
    &g_Stick0603GadgetTypeInfo,                          /* 0x079 */
    &g_Stick0604GadgetTypeInfo,                          /* 0x07A */
    &g_Stick0700GadgetTypeInfo,                          /* 0x07B */
    &g_vineGadgetTypeInfo,                               /* 0x07C FIRE_VINE */
    &g_breakWallGadgetTypeInfo,                          /* 0x07D BREAKWALL */
    &g_stretchGrassGadgetTypeInfo,                       /* 0x07E NOBI_KUSA */
    &g_catapultGadgetTypeInfo,                           /* 0x07F CATAPULT */
    &g_eggBalloonGadgetTypeInfo,                         /* 0x080 EGG_BALLOON */
    &g_eggBalloonColiGadgetTypeInfo,                     /* 0x081 E_B_COLI */
    &g_secretDiskGadgetTypeInfo,                         /* 0x082 SECRET DISK */
    &g_tornadoGadgetTypeInfo,                            /* 0x083 TORNADO */
    &g_tornadoCollisionGadgetTypeInfo,                   /* 0x084 TORNADO_COLLI */
    &g_rollCircleGadgetTypeInfo,                         /* 0x085 ROLL_CIRCLE */
    &g_poleHolderGadgetTypeInfo,                         /* 0x086 STONE_POLE */
    &g_stoneStatueGadgetTypeInfo,                        /* 0x087 STONE_STATUE */
    &g_powerDeviceCageGadgetTypeInfo,                    /* 0x088 POWER_DEVICE_CAGE */
    &g_fleetHolderGadgetTypeInfo,                        /* 0x089 EggFleet */
    &g_powerDeviceNakedGadgetTypeInfo,                   /* 0x08A POWER_DEVICE_NAKED */
    &g_rainEffectGadgetTypeInfo,                         /* 0x08B RainEffect */
    &g_testNakazawaGadgetTypeInfo,                       /* 0x08C TESTNAKAZAWA */
    &g_circusBallGadgetTypeInfo,                         /* 0x08D CIRCUS_BALL */
    &g_fireRingGadgetTypeInfo,                           /* 0x08E FIRE_RING */
    &g_creamGadgetTypeInfo,                              /* 0x08F Cream */
    &g_chaoHolderGadgetTypeInfo,                         /* 0x090 Chao */
    &g_monsterGadgetTypeInfo,                            /* 0x091 Monster */
    &g_monsterControlGadgetTypeInfo,                     /* 0x092 MonsterControl */
    &g_giantLanternGadgetTypeInfo,                       /* 0x093 GiantLantern */
    &g_coasterGadgetTypeInfo,                            /* 0x094 Coaster */
    &g_threatObjHolderGadgetTypeInfo,                    /* 0x095 ThreatObj */
    &g_shootingGameBalloonGadgetTypeInfo,                /* 0x096 PARK_BALLOON */
    &g_shootingGameScoreGadgetTypeInfo,                  /* 0x097 SHOOTING_PANEL */
    &g_gongGadgetTypeInfo,                               /* 0x098 GONG */
    &g_candleStickGadgetTypeInfo,                        /* 0x099 CandleStick */
    &g_circusPoleGadgetTypeInfo,                         /* 0x09A CIRCUS_POLE */
    &g_morphDoorGadgetTypeInfo,                          /* 0x09B MORPHDOOR */
    &g_cityChaosEmeraldGadgetTypeInfo,                   /* 0x09C CityChaosEmerald */
    &g_fallBuildingHolderGadgetTypeInfo,                 /* 0x09D FallBuilding */
    &g_cityLaserHolderGadgetTypeInfo,                    /* 0x09E CityLaser */
    &g_cityGadgetGadgetTypeInfo,                         /* 0x09F CITYGADGET */
    &g_helicopterGadgetTypeInfo,                         /* 0x0A0 Helicopter */
    &g_cityBombBigGadgetTypeInfo,                        /* 0x0A1 CITY_BOMB_BIG */
    &g_cityBombSmallGadgetTypeInfo,                      /* 0x0A2 CITY_BOMB_SMALL */
    &g_bkTankGadgetTypeInfo,                             /* 0x0A3 BK_TANK */
    &g_bkTankColiGadgetTypeInfo,                         /* 0x0A4 BK_TANK_COLI */
    &g_gunBuildingGadgetTypeInfo,                        /* 0x0A5 GUN_BUILDING */
    &g_breakRoadGadgetTypeInfo,                          /* 0x0A6 FALL_HIWAY */
    &g_fallRoadGadgetTypeInfo,                           /* 0x0A7 FALL_LARGE */
    &g_elecCircuitGadgetTypeInfo,                        /* 0x0A8 ELEC_CIRCUIT */
    &g_elecCircuitEntranceGadgetTypeInfo,                /* 0x0A9 ELEC_ENTRANCE */
    &g_elecCircuitExitGadgetTypeInfo,                    /* 0x0AA ELEC_EXIT */
    &g_elecSearchLightGadgetTypeInfo,                    /* 0x0AB ELEC_LIGHT */
    &g_elecPanelGadgetTypeInfo,                          /* 0x0AC ELEC_PANEL */
    &g_elecBarGadgetTypeInfo,                            /* 0x0AD ELEC_BAR */
    &g_elecSecurityCodeGeneratorGadgetTypeInfo,          /* 0x0AE ELEC_SECURITY */
    &g_elecBlockGadgetTypeInfo,                          /* 0x0AF ELEC_BIGBLOCK */
    &g_elecCristalWallGadgetTypeInfo,                    /* 0x0B0 ELEC_WALL */
    &g_elecCristalWallSwitchGadgetTypeInfo,              /* 0x0B1 ELEC_WALLSWITCH */
    &g_elecBarrierGadgetTypeInfo,                        /* 0x0B2 ELEC_BARRIER */
    &g_elecCoreProgramGadgetTypeInfo,                    /* 0x0B3 ELEC_CORE */
    &g_elecBombGadgetTypeInfo,                           /* 0x0B4 ELEC_BOMB */
    &g_elecAccessPanelGadgetTypeInfo,                    /* 0x0B5 ELEC_ACCESS */
    &g_elecFanGadgetTypeInfo,                            /* 0x0B6 ELEC_FAN */
    &g_springPanelGadgetTypeInfo,                        /* 0x0B7 ELEC_SPRING */
    &g_elecFireWallGadgetTypeInfo,                       /* 0x0B8 ELEC_FIREWALL */
    &g_elecCubeGadgetTypeInfo,                           /* 0x0B9 ELEC_CUBE */
    &g_elecSmallCubeGadgetTypeInfo,                      /* 0x0BA ELEC_SMALLCUBE */
    &g_elecPillarGadgetTypeInfo,                         /* 0x0BB ELEC_PILLAR */
    &g_elecSmallPillarGadgetTypeInfo,                    /* 0x0BC ELEC_SMALLPILLAR */
    &g_elecWakkaGadgetTypeInfo,                          /* 0x0BD ELEC_WAKKA */
    &g_elecKyuuGadgetTypeInfo,                           /* 0x0BE ELEC_KYUU */
    &g_elecRollHexaGadgetTypeInfo,                       /* 0x0BF ELEC_ROLLHEXA */
    &g_elecCoreWallGadgetTypeInfo,                       /* 0x0C0 ELEC_COREWALL */
    &g_elecFootingRotateGadgetTypeInfo,                  /* 0x0C1 ELEC_FOOTINGROTATE */
    &g_elecCircuitColliGadgetTypeInfo,                   /* 0x0C2 ELEC_CIRCUITCOLLI */
    &g_bombingWallGadgetTypeInfo,                        /* 0x0C3 BombingWall */
    &g_researcherGadgetTypeInfo,                         /* 0x0C4 Researcher */
    &g_bombServerGadgetTypeInfo,                         /* 0x0C5 BombServer */
    &g_gunLiftGadgetTypeInfo,                            /* 0x0C6 GunLift */
    &g_defenseSystemGadgetTypeInfo,                      /* 0x0C7 DEFENSE_SYSTEM */
    &g_defenseShieldGadgetTypeInfo,                      /* 0x0C8 DEFENSE_SHIELD */
    &g_meteorGadgetTypeInfo,                             /* 0x0C9 METEOR_L */
    &g_meteorsHolderGadgetTypeInfo,                      /* 0x0CA METEOR_S */
    &g_grindGadgetGadgetTypeInfo,                        /* 0x0CB GRINDGADGET */
    &g_arkCannonGadgetTypeInfo,                          /* 0x0CC ARKCANNON */
    &g_spaceGadgetGadgetTypeInfo,                        /* 0x0CD SPACEGADGET */
    &g_gravityChangeSwitchGadgetTypeInfo,                /* 0x0CE GravityChangeSwitch */
    &g_gravityChangeZoneGadgetTypeInfo,                  /* 0x0CF GravityChangeZone */
    &g_gravityChangeCollisionGadgetTypeInfo,             /* 0x0D0 GravityChangeCollision */
    &g_gravitySignBoardGadgetTypeInfo,                   /* 0x0D1 GravitySignBoard */
    &g_arkLaserGadgetTypeInfo,                           /* 0x0D2 ArkLaser */
    &g_backDropGadgetTypeInfo,                           /* 0x0D3 BACKDROP */
    &g_footingBreakGadgetTypeInfo,                       /* 0x0D4 FootingBreak */
    &g_footingRollGadgetTypeInfo,                        /* 0x0D5 FootingRoll */
    &g_securityLaserGadgetTypeInfo,                      /* 0x0D6 SECURITY LASER */
    &g_superComputerGadgetTypeInfo,                      /* 0x0D7 SUPER COMPUTER */
    &g_magmaGuardGadgetTypeInfo,                         /* 0x0D8 MAGMA GUARD */
    &g_closeWallGadgetTypeInfo,                          /* 0x0D9 CLOSE WALL */
    &g_defenseWallGadgetTypeInfo,                        /* 0x0DA DEFENSE WALL */
    &g_popFootingGadgetTypeInfo,                         /* 0x0DB POP FOOTING */
    &g_railSwitchGadgetTypeInfo,                         /* 0x0DC RAIL SWITCH */
    &g_baseDoorGadgetTypeInfo,                           /* 0x0DD BASE DOOR */
    &g_escapePlaneGadgetTypeInfo,                        /* 0x0DE ESCAPE_PLANE */
    &g_escapePlaneColiGadgetTypeInfo,                    /* 0x0DF E_P_COLI */
    &g_escapePlaneRailGadgetTypeInfo,                    /* 0x0E0 PLANE RAIL */
    &g_watchCameraGadgetTypeInfo,                        /* 0x0E1 WATCH CAMERA */
    &g_magmaGadgetTypeInfo,                              /* 0x0E2 MAGMA */
    &g_baShieldGadgetTypeInfo,                           /* 0x0E3 BA Shield */
    &g_bdHologramGadgetTypeInfo,                         /* 0x0E4 BD Hologram */
    &g_baSwitchGadgetTypeInfo,                           /* 0x0E5 BA Switch */
    &g_baMineGadgetTypeInfo,                             /* 0x0E6 BA Mine */
    &g_suctionPillarGadgetTypeInfo,                      /* 0x0E7 SUCTION PILLAR */
    &g_baGunShipGadgetTypeInfo,                          /* 0x0E8 BA GUNSHIP */
    &g_bdTrueGadgetTypeInfo,                             /* 0x0E9 BD True */
    &g_gadgetStageDataEndGadgetTypeInfo,                 /* 0x0EA GadgetStageDataEnd */
    &g_enemyEntryStartGadgetTypeInfo,                    /* 0x0EB EnemyEntryStart */
    &GunSoldier::g_gunSoldierGadgetTypeInfo,             /* 0x0EC GUN_SOLDIER */
    &g_gunBeetleGadgetTypeInfo,                          /* 0x0ED GUN_BEETLE */
    &GunBigfoot::g_gunBigfootGadgetTypeInfo,             /* 0x0EE GUN_BIGFOOT */
    &g_gunRobotGadgetTypeInfo,                           /* 0x0EF GUN_ROBOT */
    &BkGiant::g_bkGiantGadgetTypeInfo,                   /* 0x0F0 BK_GIANT */
    &g_bkSoldierGadgetTypeInfo,                          /* 0x0F1 BK_SOLDIER */
    &g_bkWingLargeGadgetTypeInfo,                        /* 0x0F2 BK_WINGLARGE */
    &g_bkWingSmallGadgetTypeInfo,                        /* 0x0F3 BK_WINGSMALL */
    &g_bkWormGadgetTypeInfo,                             /* 0x0F4 BK_WORM */
    &g_bkLarvaGadgetTypeInfo,                            /* 0x0F5 BK_LARVA */
    &BkChaos::g_bkChaosGadgetTypeInfo,                   /* 0x0F6 BK_CHAOS */
    &BkNinja::g_bkNinjaGadgetTypeInfo,                   /* 0x0F7 BK_NINJA */
    &g_eggPawnGadgetTypeInfo,                            /* 0x0F8 EGG_PAWN */
    &EggPierrot::g_eggPierrotGadgetTypeInfo,             /* 0x0F9 EGG_PIERROT */
    &EggShadowAndroid::g_eggShadowAndroidGadgetTypeInfo, /* 0x0FA EGG_SHADOWANDROID */
    &g_blackBull0210GadgetTypeInfo,                      /* 0x0FB BLACK_BULL_0210 */
    &g_blackBull0412GadgetTypeInfo,                      /* 0x0FC BLACK_BULL_0412 */
    &g_heavyDog0410GadgetTypeInfo,                       /* 0x0FD HEAVY_DOG_0410 */
    &g_heavyDog0510GadgetTypeInfo,                       /* 0x0FE HEAVY_DOG_0510 */
    &g_blackDoomGadgetTypeInfo,                          /* 0x0FF BLACK_DOOM */
    &g_eggMeca310GadgetTypeInfo,                         /* 0x100 EGG_MECA_0310 */
    &g_eggMeca411GadgetTypeInfo,                         /* 0x101 EGG_MECA_0411 */
    &g_eggMeca511GadgetTypeInfo,                         /* 0x102 EGG_MECA_0511 */
    &g_diablonGadgetTypeInfo,                            /* 0x103 Diablon */
    &g_eggLastMechGadgetTypeInfo,                        /* 0x104 EGG_LASTMECH */
    &g_devilDoomGadgetTypeInfo,                          /* 0x105 DEVIL_DOOM */
    &g_enemyEntryEndGadgetTypeInfo,                      /* 0x106 EnemyEntryEnd */
    &g_vehicleDataStartGadgetTypeInfo,                   /* 0x107 VehicleDataStart */
    &g_vehicleCarKindInfo[0].m_gadget,                   /* 0x108 Noraml Car */
    &g_vehicleCarKindInfo[1].m_gadget,                   /* 0x109 Open Car */
    &g_vehicleCarKindInfo[2].m_gadget,                   /* 0x10A Armed Car */
    &g_vehicleCarKindInfo[3].m_gadget,                   /* 0x10B Bike */
    &g_walkerGadgetTypeInfo,                             /* 0x10C */
    &g_walkerCannonGadgetTypeInfo,                       /* 0x10D */
    &g_airSaucerGadgetTypeInfo,                          /* 0x10E */
    &g_airWingGadgetTypeInfo,                            /* 0x10F */
    &g_airBoltGadgetTypeInfo,                            /* 0x110 */
    &g_vehicleDataEndGadgetTypeInfo,                     /* 0x111 VehicleDataEnd */
    &g_sonicGadgetTypeInfo,                              /* 0x112 Sonic */
    &g_tailsGadgetTypeInfo,                              /* 0x113 Tails */
    &g_knucklesGadgetTypeInfo,                           /* 0x114 Knuckles */
    &g_amyGadgetTypeInfo,                                /* 0x115 Amy */
    &g_rougeGadgetTypeInfo,                              /* 0x116 Rouge */
    &g_omegaGadgetTypeInfo,                              /* 0x117 Omega */
    &g_vectorGadgetTypeInfo,                             /* 0x118 Vector */
    &g_espioGadgetTypeInfo,                              /* 0x119 Espio */
    &g_mariaGadgetTypeInfo,                              /* 0x11A Maria */
    &g_charmyGadgetTypeInfo,                             /* 0x11B Charmy */
    &g_eggmanGadgetTypeInfo,                             /* 0x11C Eggman */
    &g_doomsEyeGadgetTypeInfo,                           /* 0x11D DoomsEye */
    0,
};

bool SendGetItemCommand(boost::shared_ptr<CharInfo> target, ItemKind item, int count,
                        bool showIcon) {
    target->ReceiveCommand(new Player::GetItemCommand(item, count, showIcon, 4));
    return true;
}

void DrawDebugCross(const Vector3 &center, float halfLength) {
    Vector3 start;
    Vector3 end;

    start = end = center;
    start.x -= halfLength;
    end.x += halfLength;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    start = end = center;
    start.y -= halfLength;
    end.y += halfLength;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);

    start = end = center;
    start.z -= halfLength;
    end.z += halfLength;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);
}
