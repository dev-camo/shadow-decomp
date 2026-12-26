#ifndef GAME_GROUNDRECORD_H
#define GAME_GROUNDRECORD_H

#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* What fn_800935B4 finds when it looks for the ground below a point, 0x28 bytes (the names of the
 * class and its members are inferred). The players, the NPCs, Vehicle::AirSaucer, Vehicle::Walker
 * and BossCtrlUnit_Shadow keep one for the shadow that they draw on the ground (fn_803563D0). */
struct GroundRecord {
    /* Sets a record without a hit: the normal is (0, 1, 0) and the distance 10000000.0f. */
    GroundRecord();

    /* 0x00 */ Vector3 position;
    /* 0x0C */ Vector3 normal;
    /* Flags of the ground. Player::Behavior::Fall tests bit 0 (USA (GUPE8P) 0x80080A54). */
    /* 0x18 */ u32 attribute;
    /* What the ground is made of: Game/PlayerEffect.cpp picks the effect of a step by it. */
    /* 0x1C */ u32 kind;
    /* From the start of the search to position, or 10000000.0f when nothing was found. */
    /* 0x20 */ float distance;
    /* 0x24 */ bool isFound;
};
CHECK_SIZEOF(GroundRecord, 0x28);

#endif
