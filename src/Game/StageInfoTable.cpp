/* The table of the stages and the functions that look something up in it (file name inferred from
 * the class). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/BASwitch.h"
#include "Game/FrameEffectPool.h"
#include "Game/GameState.h"
#include "Game/StageInfoTable.h"
#include "Game/fn_80254E90.h"
#include "Game/fn_8031E960.h"

/* The records, laid out by hand to keep each stage together: stageNumber, name, flags; the stage's
 * own functions (initialize, resume, startOver, finish); {nextStage, missionId, goalMessage} of the
 * dark, the normal and the hero mission; hardMissionId, objectiveMessage, missionMessage and
 * goalEventColumn. */
// clang-format off
const StageInfo StageInfoTable::s_records[0x3B] = {
    {0, "Practice", 0,
     OnPracticeStageInitialize, OnPracticeStageResume,
     OnPracticeStageStartOver, OnPracticeStageFinish,
     {{-2, 2, -1}, {-2, 0, -1}, {-2, 1, -1}}, 0, 2041, -1, 0},
    {1, "Practice01", 0, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, 2041, -1, 0},
    {2, "Practice02", 0, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, 2041, -1, 0},
    {3, "Practice03", 0, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, 2041, -1, 0},
    {5, "EVENT", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, 2041, -1, 0},
    {100, "City1", 0, 0, 0, 0, 0,
     {{6, 1, 553}, {7, 0, 551}, {8, 2, 552}}, 0, 2041, 550, 2},
    {200, "Circuit", 0,
     OnCircuitStageInitialize, OnCircuitStageResume, OnCircuitStageStartOver, OnCircuitStageFinish,
     {{9, 3, 585}, {9, -1, -1}, {10, 0, 584}}, 0, 2046, 583, 3},
    {201, "Canyon1", 0, 0, 0, 0, 0,
     {{9, 4, 572}, {10, 0, 570}, {11, 5, 571}}, 0, 2044, 569, 3},
    {202, "Highway", 0,
     BKTank::OnStageInitialize, BKTank::OnStageResume,
     BKTank::OnStageStartOver, BKTank::OnStageFinish,
     {{28, 0, 559}, {28, -1, -1}, {28, 6, 558}}, 0, 2042, 557, 0},
    {300, "HorrorCastle", 0, 0, 0, 0, 0,
     {{29, 7, 599}, {29, 0, 597}, {29, 8, 598}}, 0, 2048, 596, 0},
    {301, "PrisonIsland", 0,
     OnPrisonIslandStageInitialize, OnPrisonIslandStageResume,
     OnPrisonIslandStageStartOver, OnPrisonIslandStageFinish,
     {{13, 9, 613}, {14, 0, 611}, {15, 10, 612}}, 0, 2050, 610, 4},
    {302, "Circus", 0, 0, 0, 0, 0,
     {{14, 11, 606}, {15, 0, 604}, {16, 12, 605}}, 0, 2049, 603, 4},
    {400, "City2", 0, 0, 0, 0, 0,
     {{17, 13, 565}, {18, -1, -1}, {18, 14, 564}}, 37, 2043, 563, 0},
    {401, "ARKPast1", 0, 0, 0, 0, 0,
     {{30, 15, 633}, {30, 0, 631}, {30, 16, 632}}, 38, 2053, 630, 0},
    {402, "canyon2", 0,
     OnCanyon2StageInitialize, OnCanyon2StageResume, OnCanyon2StageStartOver, OnCanyon2StageFinish,
     {{18, 17, 579}, {19, 0, 577}, {20, 18, 578}}, 0, 2045, 576, 0},
    {403, "eWorld", 0,
     OnEWorldStageInitialize, OnEWorldStageResume, OnEWorldStageStartOver, OnEWorldStageFinish,
     {{31, 19, 592}, {31, 0, 590}, {31, 20, 591}}, 39, 2047, 589, 0},
    {404, "Ruins", 0, 0, 0, 0, 0,
     {{32, 0, 619}, {32, -1, -1}, {32, 21, 618}}, 0, 2051, 617, 0},
    {500, "ARKRuins1", 0, 0, 0, 0, 0,
     {{33, 22, 639}, {33, 0, 638}, {33, -1, -1}}, 0, 2054, 637, 0},
    {501, "Sky", 0,
     EscapePlane::OnStageInitialize, EscapePlane::OnStageResume,
     EscapePlane::OnStageStartOver, EscapePlane::OnStageFinish,
     {{22, 23, 665}, {23, 0, 663}, {24, 24, 664}}, 0, 2058, 662, 5},
    {502, "Jungle", 0,
     EggBalloon::OnStageInitialize, EggBalloon::OnStageResume,
     EggBalloon::OnStageStartOver, EggBalloon::OnStageFinish,
     {{34, 25, 626}, {34, 0, 624}, {34, 26, 625}}, 0, 2052, 623, 0},
    {503, "Space", 0,
     OnSpaceStageInitialize, OnSpaceStageResume, OnSpaceStageStartOver, OnSpaceStageFinish,
     {{24, 27, 646}, {25, 0, 644}, {26, 28, 645}}, 0, 2055, 643, 5},
    {504, "ARKPast2", 0,
     OnARKPast2StageInitialize, OnARKPast2StageResume,
     OnARKPast2StageStartOver, OnARKPast2StageFinish,
     {{25, -1, -1}, {25, 0, 651}, {26, 29, 652}}, 0, 2056, 650, 0},
    {600, "GunsBase", 0, 0, 0, 0, 0,
     {{36, 30, 671}, {36, -1, -1}, {35, 0, 670}}, 0, 2059, 669, 6},
    {601, "DoomsBase1", 0,
     OnDoomsBase1StageInitialize, OnDoomsBase1StageResume,
     OnDoomsBase1StageStartOver, OnDoomsBase1StageFinish,
     {{38, 31, 683}, {37, -1, -1}, {37, 0, 682}}, 0, 2061, 681, 6},
    {602, "EggmansBase", 0,
     OnEggmansBaseStageInitialize, OnEggmansBaseStageResume,
     OnEggmansBaseStageStartOver, OnEggmansBaseStageFinish,
     {{39, 32, 677}, {39, -1, -1}, {39, 0, 676}}, 0, 2060, 675, 6},
    {603, "ARKRuins2", 0, 0, 0, 0, 0,
     {{40, 33, 658}, {40, -1, -1}, {41, 34, 657}}, 0, 2057, 656, 6},
    {604, "DoomsBase2", 0,
     BASwitch::OnStageInitialize, BASwitch::OnStageResume,
     BASwitch::OnStageStartOver, BASwitch::OnStageFinish,
     {{43, 35, 689}, {43, -1, -1}, {42, 0, 688}}, 0, 2062, 687, 6},
    {700, "DoomsCore", StageInfo::FLAG_LAST_STORY, 0, 0, 0, 0,
     {{44, -1, -1}, {44, -1, -1}, {44, 36, 692}}, 0, 2061, -1, 0},
    {210, "BossBK1", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{10, -1, 693}, {11, -1, 693}, {11, -1, 693}}, -1, -1, -1, 3},
    {310, "BossEggMeka1", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{12, -1, 695}, {13, -1, 695}, {14, -1, 695}}, -1, -1, -1, 4},
    {410, "BossGUN1", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{17, -1, 698}, {18, -1, 698}, {19, -1, 698}}, -1, -1, -1, 0},
    {411, "BossEggMeka2", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{19, -1, 696}, {20, -1, 696}, {21, -1, 696}}, -1, -1, -1, 0},
    {412, "BossBK2", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{20, -1, 694}, {21, -1, 694}, {21, -1, 694}}, -1, -1, -1, 0},
    {510, "BossGUN2", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{22, -1, 699}, {23, -1, 699}, {23, -1, 699}}, -1, -1, -1, 5},
    {511, "BossEggMeka3", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{23, -1, 697}, {24, -1, 697}, {25, -1, 697}}, -1, -1, -1, 5},
    {610, "BossBlack_0610", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 700}, {-2, -1, 700}, {-2, -1, 700}}, -1, -1, -1, 7},
    {611, "BossSonic_0611", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 701}, {-2, -1, 701}, {-2, -1, 701}}, -1, -1, -1, 7},
    {612, "BossEggmanRobbo_0612", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 702}, {-2, -1, 702}, {-2, -1, 702}}, -1, -1, -1, 7},
    {613, "BossSonic_0613", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 703}, {-2, -1, 703}, {-2, -1, 703}}, -1, -1, -1, 7},
    {614, "BossEggmanRobbo_0614", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 704}, {-2, -1, 704}, {-2, -1, 704}}, -1, -1, -1, 7},
    {615, "BossEggmanRobbo_0615", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 705}, {-2, -1, 705}, {-2, -1, 705}}, -1, -1, -1, 7},
    {616, "BossBlack_0616", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 706}, {-2, -1, 706}, {-2, -1, 706}}, -1, -1, -1, 7},
    {617, "BossBlack_0617", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 707}, {-2, -1, 707}, {-2, -1, 707}}, -1, -1, -1, 7},
    {618, "BossSonic_0618", StageInfo::FLAG_BOSS, 0, 0, 0, 0,
     {{-2, -1, 708}, {-2, -1, 708}, {-2, -1, 708}}, -1, -1, -1, 7},
    {710, "BossLast", StageInfo::FLAG_BOSS | StageInfo::FLAG_LAST_BOSS | StageInfo::FLAG_LAST_STORY,
     OnBossLastStageInitialize, OnBossLastStageResume,
     OnBossLastStageStartOver, OnBossLastStageFinish,
     {{-2, -1, 709}, {-2, -1, 709}, {-2, -1, 709}}, -1, -1, -1, 0},
    {800, "GUN2P_0800", StageInfo::FLAG_SPLIT_SCREEN | StageInfo::FLAG_TWO_PLAYER, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, 40, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {801, "GUN2P_0801", StageInfo::FLAG_SPLIT_SCREEN | StageInfo::FLAG_TWO_PLAYER, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, 40, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {802, "GUN2P_0802", StageInfo::FLAG_SPLIT_SCREEN | StageInfo::FLAG_TWO_PLAYER, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, 40, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {901, "EVENT0901", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {902, "EVENT0902", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {903, "EVENT0903", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {904, "EVENT0904", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {905, "EVENT0905", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {906, "EVENT0906", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {907, "EVENT0907", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {908, "EVENT0908", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {909, "EVENT0909", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {910, "EVENT0910", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
    {911, "EVENT0911", StageInfo::FLAG_EVENT, 0, 0, 0, 0,
     {{-2, -1, -1}, {-2, -1, -1}, {-2, -1, -1}}, -1, -1, -1, 0},
};
// clang-format on

const StageInfo *StageInfoTable::FindRecord(int stageNumber) {
    if (stageNumber == -1) {
        stageNumber = g_gameState.currentStage.stageNumber;
    }
    for (int i = 0; i < 0x3B; i++) {
        if (stageNumber == s_records[i].stageNumber) {
            return &s_records[i];
        }
    }
    return 0;
}

int StageInfoTable::FindIndex(int stageNumber) {
    for (int i = 0; i < 0x3B; i++) {
        if (stageNumber == s_records[i].stageNumber) {
            return i;
        }
    }
    return -1;
}

s32 StageInfoTable::GetMissionId(int index, int missionType) {
    const StageInfo *record = &s_records[index];
    return record->missions[missionType].missionId;
}
