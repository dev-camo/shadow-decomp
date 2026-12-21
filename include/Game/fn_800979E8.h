#ifndef GAME_FN_800979E8_H
#define GAME_FN_800979E8_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include <list>
#include "layout_check.h"

namespace Player {
class PlayerBase;
} // namespace Player

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
class CharaColliBaseCharInfo;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* Ignore-list passed to fn_800979E8 and fn_8009728C (typedef name kept from placeholder).
 * Player::CharaColliMove's default callback (USA (GUPE8P) 0x80094FA8), Vehicle::AirSaucer and
 * Vehicle::Walker construct a std::list<boost::shared_ptr<CharaColliBase>> on the stack, push
 * probes to ignore with push_back (0x8009514C), and pass its address on. */
typedef std::list<boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> >
    UnkContainer_80097D98;
CHECK_SIZEOF(UnkContainer_80097D98, 0xC);

extern "C" {
/* Thin wrapper around fn_800979E8 with all five output pointers set to null (USA (GUPE8P)
 * 0x800979A0; behaviour from its body). */
float fn_800979A0(const boost::shared_ptr<Player::PlayerBase> &player,
                  const Sonicteam::System::Geometry::Line *segment,
                  const UnkContainer_80097D98 *arg2, u32 mask, u32 arg4, int arg5);
/* Tests the segment against the world's collision objects with fn_80021E24 and reports the hit it
 * returns (behaviour inferred from its body, USA (GUPE8P) 0x800979E8; the original name and
 * parameter names are unknown, the types are inferred from the uses). mask and arg9 fill the
 * first two words of the context record that the call passes to its predicate, player is copied
 * into the record's shared pointer at 0x14 and arg10 is fn_80021E24's fourth argument.
 *
 * Without a hit it returns -1.0f and leaves the outputs alone. With a hit whose float at 0x18
 * (fn_80097D0C) is not positive it also returns -1.0f and leaves them alone. Otherwise it returns
 * that float and stores the hit's vectors at 0xC and 0x20 in point and normal, resets colli and,
 * when the node's collision object still exists, stores it there cast to CharaColliBaseCharInfo,
 * and stores the low 28 and the high 4 bits of fn_80026588's word for the node in attribute and
 * kind. Each output pointer may be null. The node
 * is deleted before the function returns. */
float fn_800979E8(const boost::shared_ptr<Player::PlayerBase> &player, Fn8040Vector3 *point,
                  Fn8040Vector3 *normal,
                  boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo> *colli,
                  u32 *attribute, u32 *kind, const Sonicteam::System::Geometry::Line *segment,
                  const UnkContainer_80097D98 *arg7, u32 mask, u32 arg9, int arg10);
}

#endif
