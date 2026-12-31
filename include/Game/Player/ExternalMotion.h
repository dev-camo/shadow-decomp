#ifndef GAME_PLAYER_EXTERNALMOTION_H
#define GAME_PLAYER_EXTERNALMOTION_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The motions that a vehicle gives its driver, one for the body and one for each hand. The names
 * are inferred; the struct is named after Player::SetExternalMotionCommand (class name from RTTI),
 * which brings it to the driver. The numbers are motion ids (ResourceManager::GetMotionId). They
 * depend on where the motions are loaded, so the vehicles' tables have numbers without that offset
 * and the vehicle adds it. */
struct ExternalMotion {
    /* 0x0 */ s32 body;
    /* 0x4 */ s32 leftHand;
    /* 0x8 */ s32 rightHand;
};
CHECK_SIZEOF(ExternalMotion, 0xC);

#endif
