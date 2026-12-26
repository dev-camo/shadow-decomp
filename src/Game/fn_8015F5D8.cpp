/* The table of all gadget types, a debug cross helper and an item-command sender, between
 * GadgetCrash3D and GadgetModelInfo (placeholder file name). That the table belongs to this file is
 * inferred: in USA (GUPE8P) and in the PS2 release (SLUS-21261, 0x789230) it lies between the data
 * of those two, and no other file's code stands between theirs. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetCommonData.h"
#include "Game/GadgetStageData.h"
#include "Game/GadgetTypeInfo.h"
/* Nothing here uses LightColli.h. The file's .sbss is the instance pointer of its manager class
 * (USA (GUPE8P) 0x805EF208), so the original file includes the class (see Game/Singleton.h). */
#include "Game/LightColli.h"
#include "Game/PlayerCommands.h"
#include "Game/TVehicleCar.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/VehicleResource.h"

using Sonicteam::System::Geometry::Line;

/* The gadget types, by the index that SetAdapter::GetParamBlock gets from the owner. Behind each
 * entry stand its index and the name in its descriptor, if it has one. */
GadgetTypeInfo *lbl_8052B080[] = {
    &lbl_8052AFC8,                                       /* 0x000 GadgetCommonDataStart */
    &lbl_805591D0,                                       /* 0x001 Sample */
    &lbl_80525470,                                       /* 0x002 CONTAINER */
    &lbl_80525658,                                       /* 0x003 HRD_CONTAINER */
    &lbl_805257A4,                                       /* 0x004 UNBRK_CONTAINER */
    &lbl_805258A4,                                       /* 0x005 WEAPON_CONTAINER */
    &lbl_8054D744,                                       /* 0x006 SECRET CONTAINER */
    &lbl_80524708,                                       /* 0x007 BALLOON */
    &lbl_80527898,                                       /* 0x008 SPRING */
    &lbl_80525A14,                                       /* 0x009 DASHPANEL */
    &lbl_80526784,                                       /* 0x00A JUMP_BOARD */
    &lbl_80526BE4,                                       /* 0x00B RING */
    &lbl_8052686C,                                       /* 0x00C LONGSPRING */
    &lbl_80526EA0,                                       /* 0x00D SAVEPOINT */
    &lbl_80528344,                                       /* 0x00E WEIGHT */
    &lbl_805261AC,                                       /* 0x00F GOALRING */
    &lbl_80527B40,                                       /* 0x010 SWITCH */
    &lbl_80525AFC,                                       /* 0x011 DASHRING */
    &lbl_80527D0C,                                       /* 0x012 TARGETSWITCH */
    &lbl_80524C78,                                       /* 0x013 BOMB */
    &lbl_80525E24,                                       /* 0x014 FAN */
    &lbl_805271CC,                                       /* 0x015 SECRETKEY */
    &lbl_80527158,                                       /* 0x016 SECRETDOOR */
    &lbl_805249F4,                                       /* 0x017 BREAK_BLAST */
    &lbl_80524E90,                                       /* 0x018 BRK_OBJ */
    &lbl_80524FCC,                                       /* 0x019 CAGE */
    &lbl_80525118,                                       /* 0x01A CAPTURE_CAGE */
    &lbl_80526490,                                       /* 0x01B HINTRING */
    &lbl_80527FC0,                                       /* 0x01C UD_REEL */
    &lbl_805265B0,                                       /* 0x01D ITEM_BOX */
    &lbl_80524840,                                       /* 0x01E */
    &lbl_80524920,                                       /* 0x01F */
    &lbl_80525FA4,                                       /* 0x020 FIRE */
    &lbl_80525BBC,                                       /* 0x021 ENERGY_CORE */
    &lbl_805269C4,                                       /* 0x022 POISON_GAS */
    &lbl_805280DC,                                       /* 0x023 WARP_HOLE */
    &lbl_80526D4C,                                       /* 0x024 ROCKET */
    &lbl_80527670,                                       /* 0x025 SET_VEHICLE */
    &lbl_80527734,                                       /* 0x026 SET_WEAPON */
    &g_setCharacterGadgetTypeInfo,                       /* 0x027 SET_CHARACTOR */
    &lbl_80524BD4,                                       /* 0x028 BlockChange */
    &lbl_80525278,                                       /* 0x029 CATCHSTICK */
    &lbl_805275B8,                                       /* 0x02A PARTICLE */
    &lbl_80526234,                                       /* 0x02B HEALING_UNIT */
    &lbl_80527440,                                       /* 0x02C SETCOLLISION */
    &lbl_805260A4,                                       /* 0x02D Fruit */
    &lbl_8053E060,                                       /* 0x02E LIGHT_COLI */
    &lbl_805440AC,                                       /* 0x02F HINT COLLISION */
    &lbl_80557C54,                                       /* 0x030 DebugDebugMissionClearCollision */
    &lbl_80549ED8,                                       /* 0x031 DARKSPINENTRANCE */
    &g_setGeneratorGadgetTypeInfo,                       /* 0x032 SET GENERATOR */
    &lbl_805470EC,                                       /* 0x033 MissionClearCollision */
    &lbl_80559FC0,                                       /* 0x034 HINT CONTROLLER */
    &lbl_80527E30,                                       /* 0x035 TANK */
    &lbl_8055D858,                                       /* 0x036 SET_SE_LOOP */
    &lbl_8055DA88,                                       /* 0x037 SET_SE_ONESHOT */
    &lbl_8052AFEC,                                       /* 0x038 GadgetCommonDataEnd */
    &lbl_8051E968,                                       /* 0x039 WeaponDataStart */
    &g_handGunGadgetTypeInfo,                            /* 0x03A */
    &g_subMachineGunGadgetTypeInfo,                      /* 0x03B */
    &g_autoRifleGadgetTypeInfo,                          /* 0x03C */
    &g_antiAircraftRifleGadgetTypeInfo,                  /* 0x03D */
    &g_vulcanGadgetTypeInfo,                             /* 0x03E */
    &lbl_80541E58,                                       /* 0x03F */
    &g_lightShotGadgetTypeInfo,                          /* 0x040 */
    &g_flashShotGadgetTypeInfo,                          /* 0x041 */
    &g_ringShotGadgetTypeInfo,                           /* 0x042 */
    &lbl_80559E60,                                       /* 0x043 */
    &g_grenadeGadgetTypeInfo,                            /* 0x044 */
    &g_bazookaGadgetTypeInfo,                            /* 0x045 */
    &g_tankCannonGadgetTypeInfo,                         /* 0x046 */
    &g_blackBarrelGadgetTypeInfo,                        /* 0x047 */
    &g_bigBarrelGadgetTypeInfo,                          /* 0x048 */
    &lbl_80541DA8,                                       /* 0x049 */
    &g_antiTankMissileGadgetTypeInfo,                    /* 0x04A */
    &g_rocketLauncher4GadgetTypeInfo,                    /* 0x04B */
    &g_rocketLauncher8GadgetTypeInfo,                    /* 0x04C */
    &lbl_8054D094,                                       /* 0x04D */
    &lbl_8054D0E8,                                       /* 0x04E */
    &lbl_8054D13C,                                       /* 0x04F */
    &g_vacuumPodGadgetTypeInfo,                          /* 0x050 */
    &g_laserRifleGadgetTypeInfo,                         /* 0x051 */
    &g_splitterGadgetTypeInfo,                           /* 0x052 */
    &g_reflectorGadgetTypeInfo,                          /* 0x053 */
    &g_SurvivalKnifeGadgetTypeInfo,                      /* 0x054 */
    &g_blackSwordGadgetTypeInfo,                         /* 0x055 */
    &lbl_80559DB0,                                       /* 0x056 */
    &g_EggSpearGadgetTypeInfo,                           /* 0x057 */
    &lbl_8051E98C,                                       /* 0x058 WeaponDataEnd */
    &lbl_8052B678,                                       /* 0x059 GadgetStageDataStart */
    &lbl_80527A10,                                       /* 0x05A STICK */
    &lbl_80527E0C,                                       /* 0x05B TURNOVER */
    &lbl_80524490,                                       /* 0x05C ART WORK */
    &lbl_805244B4,                                       /* 0x05D ART WORK ZONE */
    &lbl_80524340,                                       /* 0x05E ART GADGET */
    &lbl_80524364,                                       /* 0x05F ART GADGET ZONE */
    &lbl_80529D68,                                       /* 0x060 FOOTING */
    &lbl_8052A0B0,                                       /* 0x061 MOVE_FOOTING */
    &lbl_80529CB0,                                       /* 0x062 ELEVATOR */
    &lbl_805299D4,                                       /* 0x063 DOOR */
    &lbl_805297F8,                                       /* 0x064 DAMAGE BLOCK */
    &lbl_80525E48,                                       /* 0x065 FAN STAGE */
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
    &lbl_8052A494,                                       /* 0x07C FIRE_VINE */
    &lbl_80529534,                                       /* 0x07D BREAKWALL */
    &lbl_8052A2F0,                                       /* 0x07E NOBI_KUSA */
    &lbl_80529744,                                       /* 0x07F CATAPULT */
    &lbl_80529AF4,                                       /* 0x080 EGG_BALLOON */
    &lbl_8054CE54,                                       /* 0x081 E_B_COLI */
    &lbl_8055A5BC,                                       /* 0x082 SECRET DISK */
    &lbl_80523E08,                                       /* 0x083 TORNADO */
    &lbl_80523F50,                                       /* 0x084 TORNADO_COLLI */
    &lbl_805234EC,                                       /* 0x085 ROLL_CIRCLE */
    &lbl_8052383C,                                       /* 0x086 STONE_POLE */
    &lbl_80523BE0,                                       /* 0x087 STONE_STATUE */
    &lbl_80523090,                                       /* 0x088 POWER_DEVICE_CAGE */
    &lbl_80522E90,                                       /* 0x089 EggFleet */
    &lbl_805231C8,                                       /* 0x08A POWER_DEVICE_NAKED */
    &lbl_805232D8,                                       /* 0x08B RainEffect */
    &lbl_80559210,                                       /* 0x08C TESTNAKAZAWA */
    &lbl_80528744,                                       /* 0x08D CIRCUS_BALL */
    &lbl_80528B74,                                       /* 0x08E FIRE_RING */
    &lbl_80528AB0,                                       /* 0x08F Cream */
    &lbl_805285D8,                                       /* 0x090 Chao */
    &lbl_80528DEC,                                       /* 0x091 Monster */
    &lbl_80528F9C,                                       /* 0x092 MonsterControl */
    &lbl_80547948,                                       /* 0x093 GiantLantern */
    &lbl_805289AC,                                       /* 0x094 Coaster */
    &lbl_80529404,                                       /* 0x095 ThreatObj */
    &lbl_805291B8,                                       /* 0x096 PARK_BALLOON */
    &lbl_805292FC,                                       /* 0x097 SHOOTING_PANEL */
    &lbl_80528C94,                                       /* 0x098 GONG */
    &lbl_805284B0,                                       /* 0x099 CandleStick */
    &lbl_80528804,                                       /* 0x09A CIRCUS_POLE */
    &lbl_80529A04,                                       /* 0x09B MORPHDOOR */
    &lbl_80523F9C,                                       /* 0x09C CityChaosEmerald */
    &lbl_805241D8,                                       /* 0x09D FallBuilding */
    &lbl_805240A0,                                       /* 0x09E CityLaser */
    &lbl_8055A314,                                       /* 0x09F CITYGADGET */
    &lbl_8055A508,                                       /* 0x0A0 Helicopter */
    &lbl_8055A070,                                       /* 0x0A1 CITY_BOMB_BIG */
    &lbl_8055A180,                                       /* 0x0A2 CITY_BOMB_SMALL */
    &lbl_8055C4F8,                                       /* 0x0A3 BK_TANK */
    &lbl_8055C7A0,                                       /* 0x0A4 BK_TANK_COLI */
    &lbl_8055D0CC,                                       /* 0x0A5 GUN_BUILDING */
    &lbl_8055D058,                                       /* 0x0A6 FALL_HIWAY */
    &lbl_8055CF88,                                       /* 0x0A7 FALL_LARGE */
    &lbl_805422C0,                                       /* 0x0A8 ELEC_CIRCUIT */
    &lbl_80542370,                                       /* 0x0A9 ELEC_ENTRANCE */
    &g_elecCircuitExitGadgetTypeInfo,                    /* 0x0AA ELEC_EXIT */
    &lbl_8052A8BC,                                       /* 0x0AB ELEC_LIGHT */
    &g_elecPanelGadgetTypeInfo,                          /* 0x0AC ELEC_PANEL */
    &lbl_8052A6E8,                                       /* 0x0AD ELEC_BAR */
    &lbl_8052AAF0,                                       /* 0x0AE ELEC_SECURITY */
    &lbl_8052ACC0,                                       /* 0x0AF ELEC_BIGBLOCK */
    &lbl_805424C4,                                       /* 0x0B0 ELEC_WALL */
    &lbl_80542578,                                       /* 0x0B1 ELEC_WALLSWITCH */
    &g_elecBarrierGadgetTypeInfo,                        /* 0x0B2 ELEC_BARRIER */
    &lbl_80541F94,                                       /* 0x0B3 ELEC_CORE */
    &g_elecBombGadgetTypeInfo,                           /* 0x0B4 ELEC_BOMB */
    &lbl_80548B70,                                       /* 0x0B5 ELEC_ACCESS */
    &lbl_8054C1C0,                                       /* 0x0B6 ELEC_FAN */
    &lbl_8052ADE8,                                       /* 0x0B7 ELEC_SPRING */
    &lbl_80542218,                                       /* 0x0B8 ELEC_FIREWALL */
    &g_elecCubeGadgetTypeInfo,                           /* 0x0B9 ELEC_CUBE */
    &g_elecSmallCubeGadgetTypeInfo,                      /* 0x0BA ELEC_SMALLCUBE */
    &g_elecPillarGadgetTypeInfo,                         /* 0x0BB ELEC_PILLAR */
    &g_elecSmallPillarGadgetTypeInfo,                    /* 0x0BC ELEC_SMALLPILLAR */
    &g_elecWakkaGadgetTypeInfo,                          /* 0x0BD ELEC_WAKKA */
    &g_elecKyuuGadgetTypeInfo,                           /* 0x0BE ELEC_KYUU */
    &lbl_8054C2AC,                                       /* 0x0BF ELEC_ROLLHEXA */
    &g_elecCoreWallGadgetTypeInfo,                       /* 0x0C0 ELEC_COREWALL */
    &g_elecFootingRotateGadgetTypeInfo,                  /* 0x0C1 ELEC_FOOTINGROTATE */
    &g_elecCircuitColliGadgetTypeInfo,                   /* 0x0C2 ELEC_CIRCUITCOLLI */
    &lbl_8055BEF4,                                       /* 0x0C3 BombingWall */
    &lbl_8055C1F4,                                       /* 0x0C4 Researcher */
    &lbl_8055BFB4,                                       /* 0x0C5 BombServer */
    &lbl_8055C06C,                                       /* 0x0C6 GunLift */
    &lbl_80546334,                                       /* 0x0C7 DEFENSE_SYSTEM */
    &lbl_8054629C,                                       /* 0x0C8 DEFENSE_SHIELD */
    &lbl_80545BCC,                                       /* 0x0C9 METEOR_L */
    &lbl_80545E40,                                       /* 0x0CA METEOR_S */
    &lbl_80546700,                                       /* 0x0CB GRINDGADGET */
    &lbl_8054669C,                                       /* 0x0CC ARKCANNON */
    &lbl_8054C72C,                                       /* 0x0CD SPACEGADGET */
    &lbl_80548904,                                       /* 0x0CE GravityChangeSwitch */
    &lbl_80548AF4,                                       /* 0x0CF GravityChangeZone */
    &lbl_80548A30,                                       /* 0x0D0 GravityChangeCollision */
    &lbl_80549F40,                                       /* 0x0D1 GravitySignBoard */
    &lbl_8054CBA8,                                       /* 0x0D2 ArkLaser */
    &lbl_8054C790,                                       /* 0x0D3 BACKDROP */
    &lbl_8054BE38,                                       /* 0x0D4 FootingBreak */
    &lbl_8054BC24,                                       /* 0x0D5 FootingRoll */
    &lbl_80546DEC,                                       /* 0x0D6 SECURITY LASER */
    &lbl_80546EA4,                                       /* 0x0D7 SUPER COMPUTER */
    &lbl_80546A9C,                                       /* 0x0D8 MAGMA GUARD */
    &lbl_805468C8,                                       /* 0x0D9 CLOSE WALL */
    &lbl_80546A28,                                       /* 0x0DA DEFENSE WALL */
    &lbl_80546BA0,                                       /* 0x0DB POP FOOTING */
    &lbl_80549E24,                                       /* 0x0DC RAIL SWITCH */
    &lbl_80549D44,                                       /* 0x0DD BASE DOOR */
    &lbl_80549B28,                                       /* 0x0DE ESCAPE_PLANE */
    &lbl_8054B810,                                       /* 0x0DF E_P_COLI */
    &g_escapePlaneRailGadgetTypeInfo,                    /* 0x0E0 PLANE RAIL */
    &lbl_8054C5A8,                                       /* 0x0E1 WATCH CAMERA */
    &lbl_8054DC60,                                       /* 0x0E2 MAGMA */
    &g_baShieldGadgetTypeInfo,                           /* 0x0E3 BA Shield */
    &lbl_8055AE58,                                       /* 0x0E4 BD Hologram */
    &g_baSwitchGadgetTypeInfo,                           /* 0x0E5 BA Switch */
    &lbl_8055ABFC,                                       /* 0x0E6 BA Mine */
    &lbl_8055AF34,                                       /* 0x0E7 SUCTION PILLAR */
    &lbl_8055AA18,                                       /* 0x0E8 BA GUNSHIP */
    &lbl_8055AEC0,                                       /* 0x0E9 BD True */
    &lbl_8052B69C,                                       /* 0x0EA GadgetStageDataEnd */
    &g_enemyEntryStartGadgetTypeInfo,                    /* 0x0EB EnemyEntryStart */
    &GunSoldier::lbl_80538760,                           /* 0x0EC GUN_SOLDIER */
    &lbl_80536050,                                       /* 0x0ED GUN_BEETLE */
    &GunBigfoot::g_gunBigfootGadgetTypeInfo,             /* 0x0EE GUN_BIGFOOT */
    &lbl_805373A4,                                       /* 0x0EF GUN_ROBOT */
    &BkGiant::g_bkGiantGadgetTypeInfo,                   /* 0x0F0 BK_GIANT */
    &lbl_80530D68,                                       /* 0x0F1 BK_SOLDIER */
    &lbl_805326C0,                                       /* 0x0F2 BK_WINGLARGE */
    &lbl_80533A98,                                       /* 0x0F3 BK_WINGSMALL */
    &lbl_80534AE4,                                       /* 0x0F4 BK_WORM */
    &lbl_8053081C,                                       /* 0x0F5 BK_LARVA */
    &BkChaos::g_bkChaosGadgetTypeInfo,                   /* 0x0F6 BK_CHAOS */
    &BkNinja::g_bkNinjaGadgetTypeInfo,                   /* 0x0F7 BK_NINJA */
    &lbl_8052C3BC,                                       /* 0x0F8 EGG_PAWN */
    &EggPierrot::g_eggPierrotGadgetTypeInfo,             /* 0x0F9 EGG_PIERROT */
    &EggShadowAndroid::g_eggShadowAndroidGadgetTypeInfo, /* 0x0FA EGG_SHADOWANDROID */
    &lbl_80547374,                                       /* 0x0FB BLACK_BULL_0210 */
    &lbl_80548404,                                       /* 0x0FC BLACK_BULL_0412 */
    &lbl_80549164,                                       /* 0x0FD HEAVY_DOG_0410 */
    &lbl_80549A34,                                       /* 0x0FE HEAVY_DOG_0510 */
    &lbl_8054E2F8,                                       /* 0x0FF BLACK_DOOM */
    &lbl_80559A74,                                       /* 0x100 EGG_MECA_0310 */
    &lbl_8055994C,                                       /* 0x101 EGG_MECA_0411 */
    &lbl_8055980C,                                       /* 0x102 EGG_MECA_0511 */
    &lbl_80558BE0,                                       /* 0x103 */
    &lbl_8055A7F8,                                       /* 0x104 EGG_LASTMECH */
    &lbl_8055B7A4,                                       /* 0x105 DEVIL_DOOM */
    &g_enemyEntryEndGadgetTypeInfo,                      /* 0x106 EnemyEntryEnd */
    &lbl_8053BF10,                                       /* 0x107 VehicleDataStart */
    &lbl_8053B948[0].m_gadget,                           /* 0x108 Noraml Car */
    &lbl_8053B948[1].m_gadget,                           /* 0x109 Open Car */
    &lbl_8053B948[2].m_gadget,                           /* 0x10A Armed Car */
    &lbl_8053B948[3].m_gadget,                           /* 0x10B Bike */
    &lbl_8053B2D8,                                       /* 0x10C */
    &lbl_8053B2FC,                                       /* 0x10D */
    &lbl_8053B4B0,                                       /* 0x10E */
    &lbl_8053B644,                                       /* 0x10F */
    &g_airBoltGadgetTypeInfo,                            /* 0x110 */
    &lbl_8053BF34,                                       /* 0x111 VehicleDataEnd */
    &lbl_8054D978,                                       /* 0x112 Sonic */
    &lbl_8054D99C,                                       /* 0x113 Tails */
    &lbl_8054D9C0,                                       /* 0x114 Knuckles */
    &lbl_8054D9E4,                                       /* 0x115 Amy */
    &lbl_8054DA08,                                       /* 0x116 Rouge */
    &lbl_8054DA2C,                                       /* 0x117 Omega */
    &lbl_8054DA50,                                       /* 0x118 Vector */
    &lbl_8054DA74,                                       /* 0x119 Espio */
    &lbl_8054DA98,                                       /* 0x11A Maria */
    &lbl_8054DABC,                                       /* 0x11B Charmy */
    &lbl_8054DAE0,                                       /* 0x11C Eggman */
    &lbl_8054DB04,                                       /* 0x11D DoomsEye */
    0,
};

int fn_8015F6EC(boost::shared_ptr<CharInfo> target, int arg0, int arg1, int arg2) {
    target->ReceiveCommand(new Player::GetItemCommand(arg0, arg1, arg2, 4));
    return 1;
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
