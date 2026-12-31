#ifndef GAME_COLLISION_COLLISIONFILTER_H
#define GAME_COLLISION_COLLISIONFILTER_H

#include "rw/rwcore.h"
#include <cstdint>
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
namespace Range {
class RangeBase;
} // namespace Range

namespace Collision {

/* What a collision query is about to test, a triangle of the land or a range of a collision object
 * (name inferred; the members' names follow what the queries store). */
struct CollisionFilterRecord {
    /* The triangle's corners; 0 for a range. */
    /* 0x00 */ RwV3d **vertices;
    /* 0 for a triangle. */
    /* 0x04 */ Range::RangeBase *range;
    /* The object that the range belongs to; 0 for a triangle. */
    /* 0x08 */ CharaColli::CharaColliBase *target;
    /* The flags of the triangle or of the range. */
    /* 0x0C */ u32 flags;
    /* The value that the caller of the query passed with the filter. */
    /* 0x10 */ std::intptr_t context;
};
CHECK_SIZEOF(CollisionFilterRecord, 0x14);

/* Decides whether a query tests what record describes (name inferred). */
typedef bool (*CollisionFilter)(const CollisionFilterRecord *record);

} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

#endif
