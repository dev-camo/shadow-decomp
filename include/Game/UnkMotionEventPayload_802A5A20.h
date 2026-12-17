#ifndef GAME_UNKMOTIONEVENTPAYLOAD_802A5A20_H
#define GAME_UNKMOTIONEVENTPAYLOAD_802A5A20_H

#include <dolphin/types.h>

/* The payload of motion event 0x5000 (placeholder type; only its first two words are known). The
 * boss units store it in their variables and the mode units read it. EggMecaModeCtrlUnit_ATK_JUMP
 * adds a shock wave when the first word is 1. */
struct UnkMotionEventPayload_802A5A20 {
    /* 0x0 */ s32 field_0x0;
    /* The BLACK_DOOM meteor mode lights the point with this index when field_0x0 is 1. */
    /* 0x4 */ s32 field_0x4;
};

#endif
