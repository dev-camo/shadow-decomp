#ifndef GAME_COMMON_SAVEDATA_H
#define GAME_COMMON_SAVEDATA_H

#include <dolphin/types.h>
#include "Game/System/Singleton.h"
#include "Game/System/BitSet.h"
#include "Game/Common/PlayTime.h"
#include "Game/GameState/GameState.h"
#include "Game/Mission/MissionType.h"
#include "Game/Stage/StageEndMode.h"
#include "Game/Stage/StageId.h"
#include "layout_check.h"

/* The save data. None of these classes has RTTI. SaveData, SAVEDATA, SYSTEM_DATA and GAME_DATA have
 * the names of their counterparts in an unstripped PS2 binary of Sonic Heroes: there, too, a
 * SAVEDATA begins with the digest of the rest and has at 0x18 its SYSTEM_DATA, with the languages,
 * the sound mode and the play time, and then its GAME_DATA. The contents differ otherwise. The
 * names of the other records and of all members are inferred. Addresses in this header are USA
 * (GUPE8P) ones. */

/* The player's results in one mission of a stage. The generated constructor (0x801E56CC) only
 * constructs the time, and the generated copy assignment (0x801E5540) copies the members one by
 * one. */
struct MissionRecord {
    /* 0x00 */ bool isCleared;
    /* The best rank; SaveData::Init starts with RANK_E. */
    /* 0x04 */ StageRank rank;
    /* The shortest time; SaveData::Init starts with 99 minutes, 59 seconds and 99 centiseconds. */
    /* 0x08 */ PlayTime bestTime;
    /* 0x14 */ s32 highScore;
};
CHECK_SIZEOF_GC(MissionRecord, 0x18);

/* What the save data keeps of one stage. GoalAction::SaveResult updates it at the goal, except in
 * hard mode. The generated constructor (0x801E5684) constructs the three missions, and the
 * generated copy assignment is at 0x801E54B8. */
struct StageRecord {
    /* The number of secret keys that have been found in the stage (0x801E5700). */
    int GetSecretKeyCount() const;

    /* How often the goal has been reached. */
    /* 0x00 */ s32 clearCount;
    /* By Mission::Type; for a boss's stage only the one of Mission::Type::Normal is used. */
    /* 0x04 */ MissionRecord missions[Mission::Type::Count];
    /* The IDs of the secret keys that have been found, -1 in the free entries. SecretKey::SaveKeys
     * and LoadKeys copy the gadget's own list to and from the current stage's record. */
    /* 0x4C */ s32 secretKeys[5];
};
CHECK_SIZEOF_GC(StageRecord, 0x60);

/* How far the player has got in the story and in hard mode. GoalAction::SaveResult updates it at
 * the goal of a stage: the two hardMode members in hard mode (StageSequence::PlayHard), the other
 * ones in the story (StageSequence::PlayStory) before the last story.
 *
 * That it is a record of its own is inferred from two facts. SaveData::FindRoute,
 * GoalAction::SaveResult, StoryCheck::Analyze and the constructor of PlayStory's phase keep its
 * address in a register and use only these members through it; SaveResult reaches the members
 * behind it from the save data. And SAVEDATA's constructor calls GAME_DATA's, so that one contains
 * a call that GC/2.7 could expand as well, here another record's generated constructor.
 *
 * The generated copy assignment, which is expanded in GAME_DATA's (0x801E53C4), copies
 * clearedStageCount alone, route as one block and the other members one by one. */
struct StoryProgress {
    /* The number of stages that the player has behind them in the story, and so the index in route
     * of the stage to be played next. PlayStory sets it to 0 when a new story starts (the
     * constructor of Phase::Impl, 0x802D2144) and once the story has ended (StartSave, 0x802D1174);
     * SaveResult adds 1 to it (0x80204D94) with no upper bound check. It must be at most 0x17:
     * folderStoryRoute indexes route with 0 to it unchecked (0x800BB5E0 and 0x800BB8B4). */
    /* 0x00 */ s32 clearedStageCount;
    /* The stages on the way through the story: those that have been played and, at index
     * clearedStageCount, the one to be played next, Stage::End behind the last one. SaveResult
     * stores the stage that was played and the one that follows after its mission. SaveData::Init
     * starts with Stage::City1. An enumeration in the original too: the PS2 release (SLUS-21261)
     * copies each entry as a byte (0x2D1B74). */
    /* 0x04 */ Stage::Id route[0x18];
    /* The lives of player 0 in the story (LifeCount::Reset), stored together with the route
     * (0x80204E40). A new story and the last story start with 5. */
    /* 0x64 */ s32 lives;
    /* How the last stage without a boss ended, so EndMode::Dark, Normal or Hero (0x80204DE0). The
     * stage of a boss takes its mission from it (GoalAction::InitGoal). A single byte in the PS2
     * release (0x2D1BA4). */
    /* 0x68 */ StageBase::EndMode::Id lastEndMode;
    /* The number of stages that the player has behind them in hard mode, and so the index of the
     * next one in PlayHard's list. SaveResult adds 1 to it (0x80204E60), and
     * StageAction::TryAgainAction sets it to 0. The title menu lets the player resume hard mode
     * while it is not 0. */
    /* 0x6C */ s32 hardModeClearedStageCount;
    /* The lives of player 0 in hard mode (LifeCount::Reset), which starts with 3. SaveResult
     * (0x80204E74) and TPauseManager's ConfirmQuit and ExecuteEntry, which leave the game from the
     * pause menu, store them. */
    /* 0x70 */ s32 hardModeLives;
    /* One bit for each of the first 16 characters of SequenceState::metCharacters: SaveResult
     * stores them, and a story that is continued starts with them. */
    /* 0x74 */ BitSet<u16> metCharacters;
};
CHECK_SIZEOF_GC(StoryProgress, 0x78);

/* What the player has reached in the game. The generated constructor is at 0x801E5614, and the
 * generated copy assignment is at 0x801E53C4. */
struct GAME_DATA {
    /* 0x0000 */ StoryProgress progress;
    /* By Stage::Id. */
    /* 0x0078 */ StageRecord stageRecords[Stage::Count];
    /* The story menu offers the last story. PlayStory sets it once ten endings have been
     * reached. */
    /* 0x1698 */ bool isLastStoryUnlocked;
    /* The title menu offers hard mode. SaveResult sets it once the player has rank A in every
     * mission of the stages from Stage::City1 to Stage::BossSonic_0618 but Stage::DoomsCore. */
    /* 0x1699 */ bool isHardModeUnlocked;
    /* In how many of these missions the player has rank A; the select mode shows it "/71".
     * SaveResult counts them as long as hard mode is locked. */
    /* 0x169C */ s32 rankACount;
    /* One bit for each route (SaveData::ROUTE_COUNT) on which the story has been finished. */
    /* 0x16A0 */ BitArray<512> clearedRoutes;
    /* One bit for each of the ten endings, which are the branches of a route's last step, and one
     * for the last story (SaveData::ENDING_LAST_STORY). Each of them also unlocks a special weapon
     * or its second level (SpawnSecretWeapons). */
    /* 0x16E0 */ BitSet<u16> reachedEndings;
    /* One bit for each entry of the sound list (SaveData::AUDIO_COUNT) that has been played. */
    /* 0x16E4 */ BitArray<512> audioFlags;
    /* One bit for each event and movie (EventMovieManager::GetMovieBit) that has been shown; the
     * player can skip it from then on. */
    /* 0x1724 */ BitArray<256> watchedEvents;
};
CHECK_SIZEOF_GC(GAME_DATA, 0x1744);

/* The options and the play time. SaveData::Init and the options menu take the options from
 * g_gameState; loading a file puts them back, except for the voice language. SAVEDATA's copy
 * assignment copies the record as one block. */
struct SYSTEM_DATA {
    /* 0x00 */ Language language;
    /* 0x04 */ Language voiceLanguage;
    /* 0x08 */ SoundMode soundMode;
    /* bool inferred: SaveCycle::Check::phaseImpl::ApplyLoadedOptions passes it to
     * OptionFlags::SetRumbleEnabled's bool parameter without normalising it (0x80359C04). */
    /* 0x0C */ bool isRumbleEnabled;
    /* g_gameState.clock.playFrameCount at the last goal. */
    /* 0x10 */ u32 playFrameCount;
    /* 0x14 */ u32 field_0x14;
};
CHECK_SIZEOF_GC(SYSTEM_DATA, 0x18);

/* The contents of a save file. The generated constructor is at 0x801E55E0, and the generated copy
 * assignment is at 0x801E52F0. */
struct SAVEDATA {
    /* The MD5 digest of everything behind it (nMemoryCardUtil::MakeMD5 and CheckMD5). An array of
     * char like the two unknown ones at the end: the PS2 release (SLUS-21261) copies all three in
     * signed bytes (0x2D1A18, 0x2D1A80 and 0x2D1AAC). */
    /* 0x0000 */ char digest[0x10];
    /* 0x0010 */ u32 field_0x10[2];
    /* 0x0018 */ SYSTEM_DATA system;
    /* 0x0030 */ GAME_DATA game;
    /* The ID of the save: the time (psTimer, in milliseconds) at which TMemoryCardCtrl last created
     * or wrote the file. It refuses a file with another ID than the save in memory has
     * (RESULT_ID_MISMATCH). */
    /* 0x1774 */ u32 id;
    /* 0x1778 */ char field_0x1778[0x1F54 - 0x1778];
    /* 0x1F54 */ char field_0x1F54[0x1F5C - 0x1F54];
};
CHECK_SIZEOF_GC(SAVEDATA, 0x1F5C);

/* The object with the save data. The functions behind Init are its members rather than SAVEDATA's
 * because the source has them behind this constructor and Init, while the Sonic Heroes binary has
 * those of SAVEDATA in front of SaveData's (inferred). */
class SaveData : public Sonicteam::System::Singleton<SaveData> {
  public:
    enum {
        ROUTE_COUNT = 326,     /* the different ways through the story */
        ROUTE_STEP_COUNT = 7,  /* six stages and the boss at the end */
        ROUTE_STEP_ENDING = 6, /* the last step, whose branches are the endings */
        ENDING_COUNT = 10,
        ENDING_LAST_STORY = 10, /* the bit of the last story in GAME_DATA::reachedEndings */
        AUDIO_COUNT = 55        /* the entries of the sound list */
    };

    /* Calls Init with a null source (0x801E559C). */
    SaveData();

    /* Copies source to m_current. When source is null, it clears m_current instead, begins the
     * route with Stage::City1 and takes the options from g_gameState. In both cases it then resets
     * the ranks, the times and the secret keys of every stage and copies m_current to m_announced.
     * The parameter type is inferred from the size of the copy; the only known caller is the
     * constructor. */
    void Init(const SAVEDATA *source);

    /* Copies the ROUTE_STEP_COUNT branches of a route, as GetRouteStage takes them, to branches and
     * returns whether the story has been finished on it. Returns false without storing anything
     * when routeId is not in 0 to ROUTE_COUNT - 1. */
    bool GetRoute(s8 *branches, int routeId) const;
    /* The stage on a branch of a step of the routes, Stage::None behind the last branch of the
     * step. Neither number is checked: step must be 0 to 6 and branch 0 to 9. */
    static Stage::Id GetRouteStage(int step, int branch);
    /* The number of the first route whose stages are all in progress.route, -1 when there is none.
     * Stage::BossEggmanRobbo_0614 is the boss of two endings: it only counts for branch 4 when
     * lastEndMode is EndMode::Dark and for branch 5 when it is EndMode::Hero. Requires a
     * clearedStageCount of at most 0x17, as that member says. Not const: in a const member GC/2.7
     * loads clearedStageCount and lastEndMode before the loops, but the original loads them inside
     * (0x801E5070 and 0x801E50B8). */
    int FindRoute();

    /* The sound list is the music that the options menu can play. */

    /* The number of its entries (AUDIO_COUNT). Does not read the object; it is a member because
     * each caller passes the save data, as for the next two functions. */
    int GetAudioCount() const;
    /* The BGM file name of an entry, null while its flag is not set or when index is AUDIO_COUNT or
     * more. */
    const char *GetAudioName(u32 index) const;
    /* Sets the flag of the entry that a BGM file (.adx) or a movie file (.sfd) belongs to; does
     * nothing for other names. AudioManager::PlayBGM passes the name that it also gives
     * IsndADX::BGM_Play. The function has the name of its counterpart in the Sonic Heroes binary,
     * SAVEDATA::SetAudioFlag. */
    void SetAudioFlag(const char *name);

    /* The data of the running game, which TMemoryCardCtrl writes to the file and reads from it. */
    /* 0x0000 */ SAVEDATA m_current;
    /* The data that the player has been told about. Init and loading copy m_current to it. Before
     * SaveCycle::Save writes the file, it shows a notice for what the endings, the last story and
     * hard mode have unlocked since, and then sets their flags here too (PollUnlockNotices). */
    /* 0x1F5C */ SAVEDATA m_announced;
};
CHECK_SIZEOF_GC(SaveData, 0x3EB8);

#endif
