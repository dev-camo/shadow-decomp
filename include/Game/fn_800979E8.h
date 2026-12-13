#ifndef GAME_FN_800979E8_H
#define GAME_FN_800979E8_H

#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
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

/* The container that fn_800979E8's arg7 points to (placeholder name; the type is not identified).
 * fn_800979E8 reads two words of it through fn_80097D64 and fn_80097DA0, which both call
 * fn_80097D98 on it, when the pointer is not null. Vehicle::AirSaucer builds one on the stack
 * (USA (GUPE8P) 0x801B0DE4, 0x801B1B94), adds probes to it with fn_8009514C and passes it to
 * the movement of its object at 0x9C and to fn_800935B4 (behaviour of that use inferred: the
 * probes it adds are its own). The members are out-of-line functions whose bodies look like the
 * instances of a list template (fn_8009514C inserts at the position that 0x80095198 returns).
 * The constructor (0x80095314, through 0x80095878) stores a zero word at 0x0 (0x80095934) and
 * the address this + 4 in the words at 0x4 and 0x8 (0x800958B0-0x800958B4), as a list whose
 * head node is kept at 0x4 and starts linked to itself would. The members are not mapped
 * further; the storage is three words, which keeps the word alignment these stores need. */
struct UnkContainer_80097D98 {
    UnkContainer_80097D98();
    ~UnkContainer_80097D98();
    /* Adds probe to the end of the container (USA (GUPE8P) 0x8009514C; behaviour inferred from
     * the calls in its body). */
    void
    fn_8009514C(const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &probe);

    /* 0x0 */ u32 field_0x0[3];

  private:
    /* Copying is not recovered: declared only, so that no copy can share the list. */
    UnkContainer_80097D98(const UnkContainer_80097D98 &);
    UnkContainer_80097D98 &operator=(const UnkContainer_80097D98 &);
};
/* The size comes from AirSaucer's stack frames, where the next object starts 12 bytes higher. */
CHECK_SIZEOF(UnkContainer_80097D98, 0xC);

extern "C" {
/* Thin wrapper around fn_800979E8 with all five output pointers set to null (USA (GUPE8P)
 * 0x800979A0; behaviour from its body). */
float fn_800979A0(const boost::shared_ptr<Player::PlayerBase> &player,
                  const UnkSegment_80020A20 *segment, UnkContainer_80097D98 *arg2, u32 mask,
                  u32 arg4, int arg5);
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
                  u32 *attribute, u32 *kind, const UnkSegment_80020A20 *segment,
                  UnkContainer_80097D98 *arg7, u32 mask, u32 arg9, int arg10);
}

#endif
