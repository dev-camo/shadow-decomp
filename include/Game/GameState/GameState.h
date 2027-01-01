#ifndef GAME_GAMESTATE_GAMESTATE_H
#define GAME_GAMESTATE_GAMESTATE_H

#include "Game/GameState/BuildSettings.h"
#include "Game/GameState/CurrentStage.h"
#include "Game/GameState/FrameTime.h"
#include "Game/GameState/GameClock.h"
#include "Game/GameState/LanguageSettings.h"
#include "Game/GameState/OptionFlags.h"
#include "Game/GameState/SequenceState.h"
#include "Game/GameState/SoundModeOption.h"
#include "Game/GameState/SplitScreen.h"
#include <dolphin/types.h>
#include "layout_check.h"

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
 * - [2]: the time limit of the mission, which TGiScoreDisplay draws. MissionManager sets it while
 *   the selected mission, or every mission, has a time limit, and clears it otherwise. */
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
    /* TMessageDisp::DrawMessage skips lookup and drawing when this flag is clear. */
    /* 0x0A */ bool showsMessages;
    /* 0x0C */ FrameTime frameTime;
    /* 0x38 */ BuildSettings buildSettings;
    /* The size and the depth of the video mode (UpdateVideoMode in GameSystem.cpp). */
    /* 0x44 */ s32 screenWidth;
    /* 0x48 */ s32 screenHeight;
    /* 0x4C */ s32 screenDepth;
    /* The refresh rate of the video mode. When the mode gives 0, it is 50 or 60, as IsPal50Hz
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
    /* The console may be reset: UpdateGame passes the opposite to HandleResetButton in every frame
     * and sets the flag again. The save cycles clear it while they use the memory card. */
    /* 0x82 */ bool canReset;
    /* Nothing uses this byte. */
    /* 0x83 */ u8 field_0x83;
    /* The pause menu is open, or TPauseManager::StartSuspension has suspended the game. */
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
CHECK_SIZEOF_GC(GameState, 0x14C);

extern GameState g_gameState;

#endif
