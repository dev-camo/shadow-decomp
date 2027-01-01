#ifndef GAME_PLAYER_GROUNDRECORD_H
#define GAME_PLAYER_GROUNDRECORD_H

#include "Game/Collision/CharaColliList.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The result of a search for the ground below a point, 0x28 bytes (the names of the class and its
 * members are inferred). The players, the NPCs, Vehicle::AirSaucer, Vehicle::Walker and
 * BossCtrlUnit_Shadow keep one for the shadow that they draw on the ground (AddShadow). */
struct GroundRecord {
    /* Sets a record without a hit: the normal is (0, 1, 0) and the distance 10000000.0f. */
    GroundRecord();

    /* Looks for the ground on the line from start to start + direction and stores what it finds.
     * The collisions in ignored do not count; it may be null. When there is no ground, only isFound
     * and distance change. A member in the North American Xbox release (0x80290; name inferred). */
    void Find(const Vector3 &start, const Vector3 &direction, const CharaColliList *ignored);

    /* 0x00 */ Vector3 position;
    /* 0x0C */ Vector3 normal;
    /* Flags of the ground. Player::Behavior::Fall tests bit 0 (USA (GUPE8P) 0x80080A54). */
    /* 0x18 */ u32 attribute;
    /* What the ground is made of: PlayerEffect.cpp picks the effect of a step by it. */
    /* 0x1C */ u32 kind;
    /* From the start of the search to position, or 10000000.0f when nothing was found. */
    /* 0x20 */ float distance;
    /* 0x24 */ bool isFound;
};
CHECK_SIZEOF_GC(GroundRecord, 0x28);
CHECK_SIZEOF_PS2(GroundRecord, 0x30);

#endif
