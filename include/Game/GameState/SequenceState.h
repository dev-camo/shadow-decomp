#ifndef GAME_GAMESTATE_SEQUENCESTATE_H
#define GAME_GAMESTATE_SEQUENCESTATE_H

#include "Game/Common/CharacterId.h"
#include "Game/Stage/StageSequenceMode.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* What lasts from stage to stage of a stage sequence, at 0xCC of g_gameState (name inferred). */
struct SequenceState {
    /* Clears metCharacters, keepBgm, isHardMode and isFlashback and sets canSkipEvent to 1 and
     * lastStoryLives to 5. The advertise mode calls it when it starts (name inferred). */
    void Reset();
    /* Does the same and gives the two players their first characters (name inferred). */
    void Init();

    /* The names of the members are inferred. */

    /* The mode of the stage sequence (StageSequence::Mode), which the manager stores here. */
    /* 0x00 */ StageSequence::Mode mode;
    /* While it is set, the movies and events that belong between two stages are neither queued
     * (EventMovieManager::QueueStageMovies) nor handed out (EventMovieManager::GetNext). Nothing
     * sets it. */
    /* 0x04 */ bool stageMoviesDisabled;
    /* A running event may be ended early (TPjsEventActionManager's Update). GoalAction,
     * Result2PAction and ShowAction clear it for the scenes that they show. */
    /* 0x05 */ bool canSkipEvent;
    /* Non-zero for each character that has accompanied the player (Npc sets it at the first
     * meeting). GoalAction copies the words to the bits of StoryProgress::metCharacters, which has
     * only 16: the last four are lost. */
    /* 0x08 */ s32 metCharacters[20];
    /* The music of the event that was just shown goes on into the stage: some events set it at
     * their end (TPjsEventActionManager::Update), and SetStageSE and EndStageSE of the sound
     * manager get it. StageAction::PlayAction::PlayAction clears it, and so do event 8203 at its
     * start (TPjsEventActionManager's constructor), Reset and Init. */
    /* 0x58 */ bool keepBgm;
    /* The stages of StageSequence::PlayHard are being played. A stage has only its normal mission
     * then, with an ID of its own (MissionManagerTask), and the lives have their own count. */
    /* 0x59 */ bool isHardMode;
    /* StageSequence::PlayFlashback runs, which shows the movies and events of a route again.
     * PlacePlayers then puts player 0 far away, at (-100000, -100000, -100000). */
    /* 0x5A */ bool isFlashback;
    /* In the story, the lives of player 0 at the goal of a stage of the last story
     * (StageInfo::FLAG_LAST_STORY: "DoomsCore" and "BossLast"). "BossLast" starts with them
     * (LifeCount::Reset). */
    /* 0x5C */ s32 lastStoryLives;
    /* The rounds of a battle: 1 (StageSequence::Play2POnce) or 3 (Play2PThree). Who wins more than
     * half of them wins the battle. */
    /* 0x60 */ s32 roundCount;
    /* The rounds so far that were no draw. */
    /* 0x64 */ s32 playedRoundCount;
    /* The rounds that each player has won. */
    /* 0x68 */ s32 firstPlayerWins;
    /* 0x6C */ s32 secondPlayerWins;
    /* The characters of the two players in a stage for two: TStageInitalizeTask passes them to
     * Player::Shadow::Spawn in such a stage (StageInfo::FLAG_TWO_PLAYER) and takes CHARACTER_SHADOW
     * for a value outside CHARACTER_SHADOW to CHARACTER_2P_CANNON_GREEN;
     * StageAction::Result2PAction indexes them by GameState::roundWinner. */
    /* 0x70 */ CharacterId characters[2];
};
CHECK_SIZEOF_GC(SequenceState, 0x78);

#endif
