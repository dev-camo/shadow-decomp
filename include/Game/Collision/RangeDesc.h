#ifndef GAME_COLLISION_RANGEDESC_H
#define GAME_COLLISION_RANGEDESC_H

#include "Game/Collision/RangeType.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

/* The shape in the description of a range. The names in this header are inferred. */
struct RangeShape {
    /* 0x0 */ s32 type; /* RangeType */
    /* The shape itself: a RangeSphereShape, a RangeCapsuleShape, a RangeCylinderShape, or a
     * RangeBoxShape for a box or a plane. Nothing checks that it fits the type. */
    /* 0x4 */ const void *data;
};
CHECK_SIZEOF(RangeShape, 0x8);

/* The description of a range, from which CharaColliBase::CreateRange makes one.
 *
 * Descriptions come in lists that end with an entry whose shape.data is null. Such lists stand in
 * the collision data of the archives (GetEnemyCollisionData) and in the tables of the bosses
 * (BossCollisionDesc::ranges). CharaColliManager::Create looks at the second entry (USA (GUPE8P)
 * 0x800C86B4): when that ends the list, it makes a CharaColliBody of the first, otherwise a
 * CharaColliGeneral, whose constructor walks the list (0x800C37B0). */
struct RangeDesc {
    /* 0x00 */ RangeShape shape;
    /* The range takes both over (RangeBase::m_flags and m_id). */
    /* 0x08 */ s32 flags;
    /* 0x0C */ s32 id;
};
CHECK_SIZEOF(RangeDesc, 0x10);

} // namespace Range
} // namespace System
} // namespace SonicteamUSA

#endif
