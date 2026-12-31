#ifndef GAME_STAGE_STAGEID_H
#define GAME_STAGE_STAGEID_H

/* The stages, in the order of their records in the table (StageInfoTable::s_records). An
 * enumeration in the original too: the current stage (CurrentStage::stage), for example, is a word
 * in the GameCube releases (USA (GUPE8P) 0x802038D8) and a single byte in the PS2 release
 * (SLUS-21261, 0x4C0934), as the enumerations of the two compilers are. The type's name is
 * inferred. The enumerators are the names in the table (StageInfo::name) with a capital first
 * letter; End, None and Count are inferred. Behind each one stands the stage's number
 * (StageInfo::stageNumber) and, for the stages that have one, the title: the text 5900 + stage of
 * the menu's English texts (fonts/Advertise/Advertise_EN.fnt), which the stage select draws
 * (AdvReal::SelectMode::Phase::phaseImpl::DrawInfoPanel). */
namespace Stage {
enum Id {
    End = -2,             /* no stage follows */
    None = -1,            /* no stage */
    Practice,             /* 0 */
    Practice01,           /* 1 */
    Practice02,           /* 2 */
    Practice03,           /* 3 */
    EVENT,                /* 5 */
    City1,                /* 100 WESTOPOLIS */
    Circuit,              /* 200 DIGITAL CIRCUIT */
    Canyon1,              /* 201 GLYPHIC CANYON */
    Highway,              /* 202 LETHAL HIGHWAY */
    HorrorCastle,         /* 300 CRYPTIC CASTLE */
    PrisonIsland,         /* 301 PRISON ISLAND */
    Circus,               /* 302 CIRCUS PARK */
    City2,                /* 400 CENTRAL CITY */
    ARKPast1,             /* 401 THE DOOM */
    Canyon2,              /* 402 SKY TROOPS */
    EWorld,               /* 403 MAD MATRIX */
    Ruins,                /* 404 DEATH RUINS */
    ARKRuins1,            /* 500 THE ARK */
    Sky,                  /* 501 AIR FLEET */
    Jungle,               /* 502 IRON JUNGLE */
    Space,                /* 503 SPACE GADGET */
    ARKPast2,             /* 504 LOST IMPACT */
    GunsBase,             /* 600 GUN FORTRESS */
    DoomsBase1,           /* 601 BLACK COMET */
    EggmansBase,          /* 602 LAVA SHELTER */
    ARKRuins2,            /* 603 COSMIC FALL */
    DoomsBase2,           /* 604 FINAL HAUNT */
    DoomsCore,            /* 700 THE LAST WAY */
    BossBK1,              /* 210 BLACK BULL */
    BossEggMeka1,         /* 310 EGG BREAKER */
    BossGUN1,             /* 410 HEAVY DOG */
    BossEggMeka2,         /* 411 EGG BREAKER */
    BossBK2,              /* 412 BLACK BULL */
    BossGUN2,             /* 510 BLUE FALCON */
    BossEggMeka3,         /* 511 EGG BREAKER */
    BossBlack_0610,       /* 610 BLACK DOOM */
    BossSonic_0611,       /* 611 SONIC and DIABLON */
    BossEggmanRobbo_0612, /* 612 EGG DEALER */
    BossSonic_0613,       /* 613 SONIC and DIABLON */
    BossEggmanRobbo_0614, /* 614 EGG DEALER */
    BossEggmanRobbo_0615, /* 615 EGG DEALER */
    BossBlack_0616,       /* 616 BLACK DOOM */
    BossBlack_0617,       /* 617 BLACK DOOM */
    BossSonic_0618,       /* 618 SONIC and DIABLON */
    BossLast,             /* 710 DEVIL DOOM */
    GUN2P_0800,           /* 800 MISSION HALL */
    GUN2P_0801,           /* 801 HIDDEN LANE */
    GUN2P_0802,           /* 802 MAGMA BASE */
    EVENT0901,            /* 901 */
    EVENT0902,            /* 902 */
    EVENT0903,            /* 903 */
    EVENT0904,            /* 904 */
    EVENT0905,            /* 905 */
    EVENT0906,            /* 906 */
    EVENT0907,            /* 907 */
    EVENT0908,            /* 908 */
    EVENT0909,            /* 909 */
    EVENT0910,            /* 910 */
    EVENT0911,            /* 911 */
    Count
};
} // namespace Stage

#endif
