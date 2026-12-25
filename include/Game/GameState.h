#ifndef GAME_GAMESTATE_H
#define GAME_GAMESTATE_H

#include "Game/BuildSettings.h"
#include "Game/UnkCharacterId.h"
#include "Game/MissionType.h"
#include "Game/fn_80305AD8.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The text languages, in the order of the suffixes in g_languageSuffixes. The enumerators follow
 * the values of TGameDefaultParam's LANGUAGE key (type and enumerator names inferred). The original
 * has an enum here: Mission::Mission's fn_8016AF4C and ResultTask::Init keep the language in a
 * variable before they index the suffixes, and GC/2.7 leaves such a variable alone for an enum,
 * while it replaces an int by the value it was set from. */
enum Language {
    LANGUAGE_JAPANESE,
    LANGUAGE_ENGLISH,
    LANGUAGE_FRENCH,
    LANGUAGE_SPANISH,
    LANGUAGE_GERMAN,
    LANGUAGE_ITALIAN
};

/* The rank of a stage's result, best first: the index of the first of the four thresholds that the
 * total reaches, or RANK_E for none, and the pattern of the "rank_alphabet" node (type and
 * enumerator names inferred). The original has an enum here: GoalAction's fn_80204D00 compares the
 * saved rank with the new one in registers that GC/2.7 gives an enum and not an int. */
enum StageRank { RANK_A, RANK_B, RANK_C, RANK_D, RANK_E };

/* The languages at 0x58 of g_gameState (name inferred): every call of SetVoiceLanguage (USA
 * (GUPE8P) 0x801DF65C, 0x801DF68C, 0x801E023C and 0x802B8218) passes their address as this.
 *
 * Matching workaround: the record is inferred from those calls and its size from the member at
 * 0x60; SetVoiceLanguage stores only to 0x4 of it, and the original type may be larger. Revisit
 * when the original type is identified. */
struct LanguageSettings {
    /* Stores voice in voiceLanguage. When noReload is false, it first stops the sounds and deletes
     * the stream tasks (AudioManager::StopAll and DestroyADXTask) and afterwards creates the tasks
     * again (CreateADXTask). The names are inferred. */
    void SetVoiceLanguage(s32 voice, bool noReload);

    /* The text language: TGameDefaultParam's LANGUAGE key and fn_801E0194 set it, and the file
     * names of texts take their suffix by it (name inferred from those uses). */
    /* 0x0 */ Language language;
    /* The language of the voices, 0 for Japanese and 1 for English (name inferred): the SPEECH key
     * of TGameDefaultParam and the options menu set it. IsndADX::CreateTask loads the voice archive
     * only when this differs from the value it last recorded (this word after a successful load; 6
     * initially, after a failed load and after IsndADX::Initialize or IsndADX::Finalize). */
    /* 0x4 */ s32 voiceLanguage;
};
CHECK_SIZEOF(LanguageSettings, 0x8);

/* The stage that is being played and what stops or slows it, at 0xA8 of g_gameState (name
 * inferred). SequenceState follows at 0xCC, which bounds the size. */
struct CurrentStage {
    /* The number of the stage, as in the names of its files ("stg0402"). Matching workaround: an
     * inferred inline member (name inferred), of which no copy is known. The fog file loader's
     * FormatPath, which reads only this number, stays a call in its own file (USA (GUPE8P)
     * 0x8016A2D8), which the compiler does with a short function only when it contains a call that
     * could be expanded as well. Four functions load the number before they call Instance, as the
     * compiler does with a getter's result: ResetCheckpoints (0x8016F518) and the stage manager's
     * fn_801773E4 (0x80177410), stageFinalize (0x80177E20) and stageInitialize (0x80178278). Where
     * it is loaded after that call, as at 0x800B7464 and 0x8017707C, the functions read stageId
     * themselves. Revisit when a release with a copy turns up. */
    s32 GetStageId() const {
        return stageId;
    }

    /* The index of the stage's record, which SetStage stores. Matching workaround: an inferred
     * inline member (name inferred), of which no copy is known. The lookup of a stage's messages,
     * fn_802FAAB8, switches on it and stays a call (USA (GUPE8P) 0x802FAA68), which the compiler
     * does only to a function that contains a call that could be expanded as well. Its only caller
     * is in the same file: in the North American Xbox release (0x14D120) it takes its argument in
     * eax, which only a static function does. The stage manager's stageInitialize loads the index
     * before it calls Instance (0x801781EC), as it does with the number. Revisit when a release
     * with a copy turns up. */
    s32 GetStageIndex() const {
        return stageIndex;
    }

    /* Whether play is stopped. PlayAction clears the flag, and ten other stage actions, such as the
     * pause, the goal and an event, set it (SetStopped). While it is set, the players' input is
     * ignored, enemies, vehicles and attacks do nothing and the stage clock stands still.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * ThrowBombImpl's UpdateTimer, which tests the flag, stays a call in its own file (USA (GUPE8P)
     * 0x8020B37C), which the compiler does only to a short function that contains a call that could
     * be expanded as well. When it reads the flag itself, it is expanded in ThrowBombImpl's Update,
     * which then has 145 instructions, not 129. Revisit when a release with a copy turns up. */
    bool IsStopped() const {
        return isPlayStopped;
    }

    /* The names of the functions are inferred. */

    /* Return isSlowMotionActive, whether isChaosControlActive or isSlowMotionActive is set, and
     * isCameraDemoActive. */
    bool IsSlowMotionActive() const;
    bool IsTimeSlowed() const;
    bool IsCameraDemoActive() const;
    /* Sets isPlayStopped (set true) or clears it and returns whether that changed it. */
    bool SetStopped(bool set);
    /* Store value in isSlowMotionActive, isCameraDemoActive and isChaosControlActive. */
    void SetSlowMotionActive(bool value);
    void SetCameraDemoActive(bool value);
    void SetChaosControlActive(bool value);
    /* Sets the stage's number and index to -1 and clears isPlayStopped. */
    void Reset();
    /* Stores number in stageId and the index of the stage-table record whose number it is
     * (FindIndex, -1 when there is none) in stageIndex. When the table address of that index is
     * null, which it never is, it calls Reset and returns false. Otherwise it takes isBoss,
     * isTwoPlayer, isLastBoss and isEvent from bits 0x1, 0x4, 0x8 and 0x20 of the record's
     * field_0x8, copies isBoss to chaosControlSlowsTime, clears isDeathDisabled,
     * isStartEventPending, goalTouched, isChaosControlActive and isSlowMotionActive and returns
     * true. Unchecked: for a number that no record has, the index is -1 and the flags are read from
     * the bytes before the table. */
    bool SetStage(int number);

    /* The names of the members are inferred. The flags are bool: the PS2 release's SetStage
     * (SLUS-21261 0x4C0900) turns each bit into 0 or 1 before it stores it. */

    /* The number of the stage, 100 for "City1" (see GetStageId). */
    /* 0x00 */ s32 stageId;
    /* The index of the stage's record (see GetStageIndex). The PS2 release keeps it in one byte, so
     * the original has an enum of the stages here. */
    /* 0x04 */ s32 stageIndex;
    /* A copy of isBoss. While it is set, Chaos Control starts the slow motion instead of moving the
     * player along the path (ChaosControl::fn_802EB530). */
    /* 0x08 */ bool chaosControlSlowsTime;
    /* A stage with a boss. */
    /* 0x09 */ bool isBoss;
    /* A stage for two players. */
    /* 0x0A */ bool isTwoPlayer;
    /* The last boss's stage. Nothing reads it. */
    /* 0x0B */ bool isLastBoss;
    /* A stage that only shows events: TGameInfomation creates no displays in it. */
    /* 0x0C */ bool isEvent;
    /* Players cannot die while it is set (Dead::fn_802EB530): TPauseManager sets it while the pause
     * menu is open and GoalAction while it runs. */
    /* 0x0D */ bool isDeathDisabled;
    /* The total of the stage's result: ResultTask stores it and GoalAction compares it with the
     * high score. */
    /* 0x10 */ s32 score;
    /* The rank of the stage's result: ResultTask's ShowRank stores it and GoalAction compares it
     * with the saved one. */
    /* 0x14 */ StageRank rank;
    /* The event in front of the stage is still to end. The stage manager sets it and
     * StageTriggerEventTask clears it; until then the stage's song does not start
     * (ActStageController's Update). */
    /* 0x18 */ bool isStartEventPending;
    /* A player has touched the goal ring (unless its colour is 7) or the Chaos Emerald of "City1".
     * Nothing reads it. */
    /* 0x19 */ bool goalTouched;
    /* The type of the mission that GoalAction found completed. The .CEN reader's Update takes its
     * goal position from the current record of TGameDefaultParam while isBoss is clear. */
    /* 0x1C */ MissionType clearedMission;
    /* Play is stopped (see IsStopped). */
    /* 0x20 */ bool isPlayStopped;
    /* Chaos Control is in use (Player::Behavior::ChaosControl). */
    /* 0x21 */ bool isChaosControlActive;
    /* The CameraDemo task of Player::Effect runs. */
    /* 0x22 */ bool isCameraDemoActive;
    /* The Slow task of Player::Effect runs. */
    /* 0x23 */ bool isSlowMotionActive;
};
CHECK_SIZEOF(CurrentStage, 0x24);

/* The length of the frames, at 0xC of g_gameState (name inferred): UpdateFrameTime calls Update
 * once a frame. GameState::Init sets it up with Init; maxFrameCount is the last member that Init
 * writes, so the size is 0x2C. */
struct FrameTime {
    /* The names of the three inline members are inferred. GameState::Init calls this Init (USA
     * (GUPE8P) 0x800CBBD0), as GC/2.7 does when a function contains a call that could be expanded
     * as well. The PS2 release (SLUS-21261) has copies of the other two, ResetTimeScales at
     * 0x400490 and SetMaxFrameCount at 0x400480. */

    /* Sets the wait to one frame period with noFrameWait clear, the scales to 1.0f and the limit to
     * 3 frame periods. */
    void Init() {
        frameInterval = 1;
        noFrameWait = false;
        ResetTimeScales();
        SetMaxFrameCount(3);
    }
    void ResetTimeScales() {
        field_0x24 = 1.0f;
        playTimeScale = 1.0f;
        characterTimeScale = 1.0f;
    }
    void SetMaxFrameCount(s32 count) {
        maxFrameCount = count;
    }

    /* Stores count, raised to at least 1, in frameCount, and time, multiplied by the two scales, in
     * the lengths of the frame. UpdateFrameTime passes the number of frame periods and the frame
     * time in seconds. */
    void Update(int count, float time);

    /* The names of the members are inferred. */

    /* The number of frame periods that the last frame took, at least 1. Its readers limit it to
     * maxFrameCount. */
    /* 0x00 */ s32 frameCount;
    /* UpdateFrameTime waits until this many frame periods have passed since the previous frame: 1,
     * 2 during an event (TPjsEventActionManager) and 0 before a reset (fn_8032BB78). */
    /* 0x04 */ s32 frameInterval;
    /* UpdateFrameTime does not wait. NowLoading and TMovieManager set it. */
    /* 0x08 */ bool noFrameWait;
    /* The length of the frame for the play, scaled by playTimeScale. */
    /* 0x0C */ float playFrameTime;
    /* 0 while a stage action such as an event or a restart interrupts the play, otherwise 1. */
    /* 0x10 */ float playTimeScale;
    /* The length of the frame for the characters, scaled by characterTimeScale. CharInfo's
     * constructor points every character at it, and the bosses, some vehicles and the clock use it
     * too. */
    /* 0x14 */ float characterFrameTime;
    /* Below 1 during the slow motion (the Slow task of Player::Effect), otherwise 1. */
    /* 0x18 */ float characterTimeScale;
    /* The same value as playFrameTime. Coaster, ElecRollHexa, ElecSearchLight and a mode of
     * BlackBull0412 read it; why it is there twice is not known. */
    /* 0x1C */ float field_0x1C;
    /* The same value as characterFrameTime. Nothing reads it. */
    /* 0x20 */ float field_0x20;
    /* The same value as characterTimeScale. Nothing reads it. */
    /* 0x24 */ float field_0x24;
    /* The most frame periods that one frame may count for: 3, and 60 while a
     * TPjsEventActionManager exists. */
    /* 0x28 */ s32 maxFrameCount;
};
CHECK_SIZEOF(FrameTime, 0x2C);

/* Stores value in count elements (name inferred). Its copy for bytes (USA (GUPE8P) 0x800CBBFC)
 * stands in GameState.cpp here, but in another file in the PS2 release (SLUS-21261, 0x31FFC0), so
 * it is a template or an inline function. None of its 16 callers expands it. GC/2.7 treats a
 * function template that is not inline like that: it creates the function only after the code that
 * calls it. */
template <class T> void Fill(T *values, T value, u32 count) {
    while (count != 0) {
        *values = value;
        values++;
        count--;
    }
}

/* Which parts of the display are shown, at 0x148 of g_gameState (name inferred). GameState::Init
 * clears the three flags and the stage sequences set them through Fill, which writes count bytes
 * from a u8 pointer, so they are one byte array:
 * - [0]: the gauges, the score and the command window. The draw callbacks of their tasks draw only
 *   while it is set, for example those at USA (GUPE8P) 0x800BCFA4, 0x800BD950 and 0x800BE468.
 * - [1]: the result of the stage, which ResultTask::Update draws.
 * - [2]: the time limit of the mission, which TGiScoreDisplay draws. MissionManager sets it when
 *   the active mission slot (or every mission slot) is a timer mission, and clears it otherwise. */
struct DisplayFlags {
    /* Both clear all three (names inferred). GameState::Init calls this Init (USA (GUPE8P)
     * 0x800CBBA8), so Init contains a call that could be expanded as well. The PS2 release
     * (SLUS-21261) has a copy of that one, Clear, at 0x400470. */
    void Init() {
        Clear();
    }
    void Clear() {
        Fill<u8>(isShown, 0, sizeof(isShown));
    }

    /* 0x0 */ u8 isShown[3];
};
CHECK_SIZEOF(DisplayFlags, 0x3);

/* How the screen is divided between the players and which part is being drawn, at 0x60 of
 * g_gameState (name inferred). The next member that GameState::Init sets up starts at 0x78, which
 * bounds the size. */
struct SplitScreen {
    /* Takes the whole screen and camera unit 0 for both users, and lbl_805F1C08 as mipmapK (name
     * inferred). */
    void Init();

    /* The names of the members are inferred. The words are signed: RenderDiv::Update compares
     * screenMode with 0, 1 and 2 as a signed word. */

    /* 0 for the whole screen, 1 for a left and a right half, 2 for an upper and a lower half. */
    /* 0x00 */ s32 screenMode;
    /* The camera unit of each user. */
    /* 0x04 */ s32 cameraUnitIndices[2];
    /* The part of the screen that is being drawn (see GetScreenType): 0 for the whole screen, 1 and
     * 2 for the left and the right half, 3 and 4 for the upper and the lower half. */
    /* 0x0C */ s32 screenType;
    /* The user whose part of the screen is being drawn, 0 or 1. */
    /* 0x10 */ s32 userId;
    /* The stage's parameter MIPMAPK, which the stage manager stores here and in
     * UnkManager_8003A840. */
    /* 0x14 */ float mipmapK;
};
CHECK_SIZEOF(SplitScreen, 0x18);

/* The colour that the screen is cleared with, at the start of g_gameState (name inferred). TFogSet
 * stores the blue, green and red bytes of its RwRGBA fog colour here in this order (member names
 * inferred from that use), but RenderStart gives the record to RwCameraClear as an RwRGBA, which
 * has red first. */
struct BackgroundColor {
    /* 0x0 */ u8 blue;
    /* 0x1 */ u8 green;
    /* 0x2 */ u8 red;
    /* 0x3 */ u8 alpha;
};
CHECK_SIZEOF(BackgroundColor, 0x4);

/* What lasts from stage to stage of a stage sequence, at 0xCC of g_gameState (name inferred). */
struct SequenceState {
    /* Clears metCharacters, keepBgm, isHardMode and isFlashback and sets canSkipEvent to 1 and
     * lastStoryLives to 5. The advertise mode calls it when it starts (name inferred). */
    void Reset();
    /* Does the same and gives the two players their first characters (name inferred). */
    void Init();

    /* The names of the members are inferred. */

    /* The mode of the stage sequence (StageSequence::Manager::Mode), which the manager stores
     * here. */
    /* 0x00 */ s32 mode;
    /* While it is set, the movies and events that belong between two stages are neither queued
     * (fn_8025D504) nor handed out (fn_8025D41C). Nothing sets it. */
    /* 0x04 */ bool stageMoviesDisabled;
    /* A running event may be ended early (TPjsEventActionManager's Update). GoalAction,
     * Result2PAction and ShowAction clear it for the scenes that they show. */
    /* 0x05 */ bool canSkipEvent;
    /* Non-zero for each character that has accompanied the player (Npc sets it at the first
     * meeting). GoalAction copies the words to the bits of UnkProgress_801E5040::field_0x74, which
     * has only 16: the last four are lost. */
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
     * fn_80176E84 then puts player 0 far away, at (-100000, -100000, -100000). */
    /* 0x5A */ bool isFlashback;
    /* In the story, the lives of player 0 at the goal of a stage whose record has bit 0x10 of
     * field_0x8 ("DoomsCore" and "BossLast"). "BossLast" starts with them
     * (fn_8016EFE8). */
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
     * fn_800AD298 when bit 0x4 of the current stage record's field_0x8 is set and takes
     * CHARACTER_SHADOW for a value outside CHARACTER_SHADOW to CHARACTER_2P_CANNON_GREEN;
     * StageAction::Result2PAction indexes them by GameState::roundWinner. */
    /* 0x70 */ UnkCharacterId characters[2];
};
CHECK_SIZEOF(SequenceState, 0x78);

/* The frame and time counters at 0x88 of g_gameState (name inferred, like those of the functions).
 * The meanings of the members are inferred from the functions and from their users. */
struct GameClock {
    /* Sets the limit to the current time plus savedRemainingTime and the remaining time to
     * savedRemainingTime. */
    void RestoreRemainingTime();
    /* Saves the remaining time in savedRemainingTime. */
    void SaveRemainingTime();
    /* Stores duration as the limit, the remaining time and savedRemainingTime. */
    void SetTimeLimit(float duration);
    /* Clears the limit, the remaining time and savedRemainingTime. */
    void ClearTimeLimit();
    /* Clears stageFrameCount and stageTime. */
    void ResetStageTime();
    /* Advances the record by one frame of g_gameState's frame time; while paused (the caller passes
     * lbl_805EE1DC) playFrameCount and stageFrameCount hold. */
    void Update(u8 paused);
    /* Clears every member. */
    void Init();

    /* Counts every frame. */
    /* 0x00 */ u32 frameCount;
    /* Counts the frames in which the game is not paused. The save data keeps it as the time
     * played. */
    /* 0x04 */ u32 playFrameCount;
    /* Counts the same frames, but ResetStageTime clears it. The marks of when a score or a life was
     * added come from it. */
    /* 0x08 */ u32 stageFrameCount;
    /* The seconds of the stage in which play was not stopped (CurrentStage::IsStopped);
     * ResetStageTime clears it. The slow motion slows it down, as it does totalTime. */
    /* 0x0C */ float stageTime;
    /* The seconds of all frames. */
    /* 0x10 */ float totalTime;
    /* The value of stageTime at which remainingTime reaches zero; 0 or less means no limit. */
    /* 0x14 */ float timeLimit;
    /* timeLimit minus stageTime, not below 0, or -1 while there is no limit. */
    /* 0x18 */ float remainingTime;
    /* The duration that RestoreRemainingTime restarts the limit with; SaveRemainingTime saves
     * remainingTime here. */
    /* 0x1C */ float savedRemainingTime;
};
CHECK_SIZEOF(GameClock, 0x20);

/* The state that the whole game shares (name inferred): the settings, the clocks, the stage that is
 * being played and the stage sequence. More than 400 functions read g_gameState, the only object.
 *
 * The North American Xbox release has the functions of this class and of its members' classes in
 * one stretch, from 0x258280 to 0x2587AC, one class after the other, and passes the object of each
 * in ecx, so they are member functions of separate classes. */
struct GameState {
    /* Initialises nothing. Matching workaround: the constructor is inferred. The file of
     * g_gameState has a static initialiser that only returns (USA (GUPE8P) 0x800CBC18), which the
     * compiler writes for an object with a constructor. It may also be that of a member. Revisit
     * when a member's own constructor is found. */
    GameState() {}

    /* Sets the flags and the members that have a function for it to their first values (name
     * inferred). GameSystem.cpp calls it at the start of the game. */
    void Init();

    /* The names of the members are inferred. */

    /* 0x00 */ BackgroundColor backgroundColor;
    /* Nothing uses these four bytes. */
    /* 0x04 */ u8 field_0x4[0x8 - 0x4];
    /* Init sets both to 1; nothing else uses them. */
    /* 0x08 */ u8 field_0x8;
    /* 0x09 */ u8 field_0x9;
    /* fn_80049BC0 draws no message while it is clear. Init sets it and nothing clears it. */
    /* 0x0A */ bool showsMessages;
    /* 0x0C */ FrameTime frameTime;
    /* 0x38 */ BuildSettings buildSettings;
    /* The size and the depth of the video mode (UpdateVideoMode in GameSystem.cpp). */
    /* 0x44 */ s32 screenWidth;
    /* 0x48 */ s32 screenHeight;
    /* 0x4C */ s32 screenDepth;
    /* The refresh rate of the video mode. When the mode gives 0, it is 50 or 60, as fn_80305BE8
     * says. */
    /* 0x50 */ s32 refreshRate;
    /* Flags of the video mode, which nothing reads: rwVIDEOMODEEXCLUSIVE, one of the two
     * rwVIDEOMODE_PS2_FSAA... flags, and rwVIDEOMODEFFINTERLACE. Nothing sets the byte at 0x55. */
    /* 0x54 */ bool isExclusive;
    /* 0x55 */ u8 field_0x55;
    /* 0x56 */ bool isAntialiased;
    /* 0x57 */ bool isFullFrameInterlaced;
    /* 0x58 */ LanguageSettings languageSettings;
    /* 0x60 */ SplitScreen splitScreen;
    /* 0x78 */ SoundModeOption soundMode;
    /* 0x7C */ OptionFlags optionFlags;
    /* The logo has not been shown yet. Until then no button skips it (AdvReal::Logo::Phase). */
    /* 0x7F */ bool isFirstLogo;
    /* The title has not been shown yet. The first time it takes no button until its timer has run
     * out (AdvReal::Title::Phase). */
    /* 0x80 */ bool isFirstTitle;
    /* Init clears it; nothing else uses it. */
    /* 0x81 */ u8 field_0x81;
    /* The console may be reset: fn_801E1EB8 passes the opposite to fn_8032BB78 in every frame and
     * sets the flag again. The save cycles clear it while they use the memory card. */
    /* 0x82 */ bool canReset;
    /* Nothing uses this byte. */
    /* 0x83 */ u8 field_0x83;
    /* The pause menu is open, or TPauseManager's fn_801E2E88 has suspended the game. */
    /* 0x84 */ bool isPaused;
    /* 0x88 */ GameClock clock;
    /* 0xA8 */ CurrentStage currentStage;
    /* 0xCC */ SequenceState sequence;
    /* The player who won the last round of a battle, -1 after a draw and -2 before the first round
     * (StageAction::Result2PAction). */
    /* 0x144 */ s32 roundWinner;
    /* The last member: in the North American Xbox release the variable behind g_gameState starts
     * 0x14C bytes after g_gameState (0x54DE7C and 0x54DD30), so nothing follows this member. */
    /* 0x148 */ DisplayFlags displayFlags;
};
CHECK_SIZEOF(GameState, 0x14C);

extern GameState g_gameState;

/* The text language, which the LANGUAGE key of the default parameters also stores in
 * languageSettings (name inferred; defined in another file). */
extern s32 g_textLanguage;

/* The language suffixes "_JP", "_EN", "_FR", "_SP", "_GE" and "_IT" (USA (GUPE8P) .data
 * 0x8051D528; name inferred, defining file unknown), indexed by Language. */
extern const char *g_languageSuffixes[6];

extern "C" {
/* Waits for the frame and updates g_gameState.frameTime (name inferred; defined in
 * Game/GameSystem.cpp). */
void UpdateFrameTime(void);
}

/* A float -7 in .sdata2 (USA (GUPE8P) 0x805F1C08; name and meaning unknown), defined in
 * Game/LandManager.cpp. fn_801E0258 and SplitScreen::Init, which are in different files, both read
 * this one object, so it is a variable with external linkage and not a literal. The const is
 * measured: declared without it, SplitScreen::Init loads the float after its three word stores,
 * where the original loads it before them (4 words differ). */
extern const float lbl_805F1C08;

#endif
