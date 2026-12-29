#ifndef GAME_COLLISIONFILTER_H
#define GAME_COLLISIONFILTER_H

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
} // namespace System
} // namespace SonicteamUSA

/* The record supplied to probe predicates (names inferred from its producers). */
struct UnkProbeFilterRecord {
    /* 0x00 */ RwV3d **vertices;
    /* The range about to be tested: CharaColliBody's tests store their range here before they
     * call the predicate, while fn_8001EE0C, which supplies the vertices, leaves it null (its
     * record template at 0x804AA848 is zero). */
    /* 0x04 */ SonicteamUSA::System::Range::RangeBase *field_0x4;
    /* 0x08 */ SonicteamUSA::System::CharaColli::CharaColliBase *target;
    /* 0x0C */ u32 flags;
    /* 0x10 */ std::intptr_t context;
};
CHECK_SIZEOF(UnkProbeFilterRecord, 0x14);
typedef bool (*UnkProbePredicate)(const UnkProbeFilterRecord *record);

#endif
