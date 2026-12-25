#ifndef GAME_SPLITSCREEN_H
#define GAME_SPLITSCREEN_H

#include <dolphin/types.h>
#include "layout_check.h"

/* How the screen is divided between the players and which part is being drawn, at 0x60 of
 * g_gameState (name inferred). The next member that GameState::Init sets up starts at 0x78, which
 * bounds the size. */
struct SplitScreen {
    /* Takes the whole screen and camera unit 0 for both users, and g_defaultMipmapK as mipmapK
     * (name inferred). */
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

/* The value of MIPMAPK for a stage that does not set it, -7 (name inferred): TGameDefaultParam's
 * fn_801E0258 gives it to every stage. Defined in Game/LandManager.cpp. That function and
 * SplitScreen::Init, which are in different files, both read this one object, so it is a variable
 * with external linkage and not a literal. The const is measured: declared without it,
 * SplitScreen::Init loads the float after its three word stores, where the original loads it before
 * them (4 words differ). */
extern const float g_defaultMipmapK;

#endif
