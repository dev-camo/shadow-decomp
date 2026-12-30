#ifndef GAME_STAGEINFOTABLE_H
#define GAME_STAGEINFOTABLE_H

#include "Game/ChaosEmerald.h"
#include "Game/MissionType.h"
#include "Game/Singleton.h"
#include "Game/StageId.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* One of a stage's three missions in the table of the stages (name inferred, and the names of the
 * members). The original has the enumeration of the stages for the first member and integers for
 * the other two: the PS2 release (SLUS-21261) stores the {Stage::End, -1, -1} at 0x7ED04C with FE
 * 00 00 00 for the first and FF FF FF FF for each -1, so the first is a single byte there. */
struct StageMission {
    /* The stage that follows in the story after this mission, Stage::End for none. */
    /* 0x0 */ Stage::Id nextStage;
    /* The number of the mission in MissionFactory's table, -1 when the stage has no such
     * mission. */
    /* 0x4 */ s32 missionId;
    /* The message whose voice StageAction::GoalAction plays when the mission has been completed, -1
     * for none. */
    /* 0x8 */ s32 goalMessage;
};
CHECK_SIZEOF(StageMission, 0xC);

/* The record of a stage in the table of the stages (name inferred, and the names of the
 * members). */
struct StageInfo {
    /* What kind of stage it is (names inferred). CurrentStage::SetStage copies FLAG_BOSS,
     * FLAG_TWO_PLAYER, FLAG_LAST_BOSS and FLAG_EVENT into members of its own. */
    enum {
        FLAG_BOSS = 0x1,
        /* StageAction::PlayAction gives each player a half of the screen. */
        FLAG_SPLIT_SCREEN = 0x2,
        FLAG_TWO_PLAYER = 0x4,
        /* The player is Super Shadow from the start (TStageInitalizeTask) and has 50 rings
         * (RingCount::Reset). */
        FLAG_LAST_BOSS = 0x8,
        /* Stages 700 and 710. */
        FLAG_LAST_STORY = 0x10,
        /* The stage only shows events. */
        FLAG_EVENT = 0x20
    };

    /* The number of the stage, as in the names of its files: 100 for "stg0100". */
    /* 0x00 */ s32 stageNumber;
    /* The name of the stage's section in the parameter file (TGameDefaultParam::ParseLine). */
    /* 0x04 */ const char *name;
    /* 0x08 */ u32 flags;
    /* The stage's own functions, or null. StageManager::stageInitialize calls initialize and
     * stageFinalize calls finish, StageAction::ContinueAction calls resume and
     * StageAction::RestartAction calls startOver. The functions of four stages in the North
     * American Xbox release say which step they are, in Japanese ("the initialisation for stg0000
     * was done", 0x2366E0-0x236A40). All functions return true and nothing reads the result, so the
     * type bool is inferred. */
    /* 0x0C */ bool (*initialize)();
    /* 0x10 */ bool (*resume)();
    /* 0x14 */ bool (*startOver)();
    /* 0x18 */ bool (*finish)();
    /* The three missions, by Mission::Type. The stage of a boss has none: the mission that ended
     * the stage before it says which of the entries counts (StageSequence::PlayStory::Phase,
     * StageAction::GoalAction). */
    /* 0x1C */ StageMission missions[3];
    /* The only mission of the stage in Expert Mode (g_gameState.sequence.isHardMode), -1 for
     * none. */
    /* 0x40 */ s32 hardMissionId;
    /* The message that the pause menu shows for the selected mission, whose Mission::Type is the
     * branch of the message; -1 for none. */
    /* 0x44 */ s32 objectiveMessage;
    /* The message that is played when another mission is selected in the pause menu
     * (TPauseManager::ShowMissionMessage), with the same branches; -1 for none. */
    /* 0x48 */ s32 missionMessage;
    /* The Chaos Emerald that the goal events of the stage show. */
    /* 0x4C */ ChaosEmerald::Id chaosEmerald;
};
CHECK_SIZEOF(StageInfo, 0x50);

/* The stages' own functions to which the table points, besides those that BASwitch.h declares.
 * Their names are inferred from the names of the stages in the table and from the steps (see
 * StageInfo::initialize). */

/* Stage 0, defined in Game/Stg0000.cpp. */
bool OnPracticeStageFinish();
bool OnPracticeStageStartOver();
bool OnPracticeStageResume();
bool OnPracticeStageInitialize();

/* Stage 200, defined in Game/Stg0200.cpp. */
bool OnCircuitStageFinish();
bool OnCircuitStageStartOver();
bool OnCircuitStageResume();
bool OnCircuitStageInitialize();

/* Stage 202, defined in Game/Stg0202.cpp. */
bool OnHighwayStageFinish();
bool OnHighwayStageStartOver();
bool OnHighwayStageResume();
bool OnHighwayStageInitialize();

/* Stage 301, defined in Game/Stg0301.cpp. */
bool OnPrisonIslandStageFinish();
bool OnPrisonIslandStageStartOver();
bool OnPrisonIslandStageResume();
bool OnPrisonIslandStageInitialize();

/* Stage 402, defined in Game/Stg0402.cpp. */
bool OnCanyon2StageFinish();
bool OnCanyon2StageStartOver();
bool OnCanyon2StageResume();
bool OnCanyon2StageInitialize();

/* Stage 403, defined in Game/Stg0403.cpp. */
bool OnEWorldStageFinish();
bool OnEWorldStageStartOver();
bool OnEWorldStageResume();
bool OnEWorldStageInitialize();

/* Stage 501, defined in Game/Stg0501.cpp. */
bool OnSkyStageFinish();
bool OnSkyStageStartOver();
bool OnSkyStageResume();
bool OnSkyStageInitialize();

/* Stage 502, defined in Game/Stg0502.cpp. */
bool OnJungleStageFinish();
bool OnJungleStageStartOver();
bool OnJungleStageResume();
bool OnJungleStageInitialize();

/* Stage 503, defined in Game/Stg0503.cpp. */
bool OnSpaceStageFinish();
bool OnSpaceStageStartOver();
bool OnSpaceStageResume();
bool OnSpaceStageInitialize();

/* Stage 504, defined in Game/Stg0504.cpp. */
bool OnARKPast2StageFinish();
bool OnARKPast2StageStartOver();
bool OnARKPast2StageResume();
bool OnARKPast2StageInitialize();

/* Stage 601, defined in Game/Stg0601.cpp. */
bool OnDoomsBase1StageFinish();
bool OnDoomsBase1StageStartOver();
bool OnDoomsBase1StageResume();
bool OnDoomsBase1StageInitialize();

/* Stage 602, defined in Game/Stg0602.cpp. */
bool OnEggmansBaseStageFinish();
bool OnEggmansBaseStageStartOver();
bool OnEggmansBaseStageResume();
bool OnEggmansBaseStageInitialize();

/* Stage 710, defined in Game/Stg0710.cpp. */
bool OnBossLastStageFinish();
bool OnBossLastStageStartOver();
bool OnBossLastStageResume();
bool OnBossLastStageInitialize();

/* The table of the stages (name inferred; the class has no RTTI). It is empty by inference: the
 * accessor constructs nothing and no function reads the object. The names of the methods are
 * inferred from their bodies. */
class StageInfoTable : public Sonicteam::System::Singleton<StageInfoTable> {
  public:
    /* The record of stage, which is not checked. Inferred inline function: its callers read the
     * stage, call Instance and take the record's address without using the object, and several of
     * them then compare that address with null. That it takes the enumeration can be seen in the
     * PS2 release (SLUS-21261), where StageAction::GoalAction's SaveResult counts with an int and
     * narrows it to a byte for this function alone (0x4CF418 and 0x4CF420). */
    const StageInfo *GetRecord(Stage::Id stage) {
        return &s_records[stage];
    }
    /* The record of the stage with the number stageNumber, or null when there is none; -1 stands
     * for the current stage, g_gameState.currentStage.stageNumber (0x80176C3C). */
    const StageInfo *FindRecord(int stageNumber);
    /* The stage with the number stageNumber, or Stage::None when there is none (0x80176C04). */
    Stage::Id FindStage(int stageNumber);
    /* The missionId of stage's record for missionType; neither is checked (0x80176BE4). */
    s32 GetMissionId(Stage::Id stage, Mission::Type::Id missionType);

    /* The table, at 0x804C4A18 in the USA release (name inferred). */
    static const StageInfo s_records[Stage::Count];
};
CHECK_SIZEOF(StageInfoTable, 0x1);

#endif
