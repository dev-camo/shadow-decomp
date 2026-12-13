#ifndef GAME_UNKHANDLE_800ABCE8_H
#define GAME_UNKHANDLE_800ABCE8_H

#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
struct Fn8040Vector3;

namespace SonicteamUSA {
namespace System {
class PathCtrl;
} // namespace System
} // namespace SonicteamUSA

namespace Player {
class PlayerBase;
} // namespace Player

/* What a handle wraps (placeholder name). */
class UnkHandleTarget_800768D8;

/* The handle that a command holds (placeholder name): a shared pointer in a class of its own. The
 * compiler-generated copy constructor is the function at 0x800811AC in USA (GUPE8P), after its
 * first caller, fn_80081080 (call at 0x800810B4). */
struct UnkHandle_800ABCE8 {
    /* Default-constructs the shared pointer (0x800ABD9C, out of line); the Player::Controller
     * file's state constructs its handle with it. */
    UnkHandle_800ABCE8();
    /* Builds the handle for path and the character info target; result is the value
     * fn_8001CDA0 stored (behaviour inferred). */
    UnkHandle_800ABCE8(const boost::weak_ptr<CharInfo> &target,
                       SonicteamUSA::System::PathCtrl *path, int result);
    /* Out of line (0x800ABC9C): it sits among the handle's own functions, before the two
     * constructors, while its first caller, fn_80076AD0 (call at 0x80076B00), is earlier in the
     * link. */
    ~UnkHandle_800ABCE8();

    /* 0x0 */ boost::shared_ptr<UnkHandleTarget_800768D8> m_ptr;
};
CHECK_SIZEOF(UnkHandle_800ABCE8, 0x8);

extern "C" {
/* Functions of the handle, which the Player::Controller and Player::Behavior::DarkSpin files call
 * (behaviour from their bodies; names unknown, result and parameter types inferred).
 * - fn_8007646C returns true when handle->m_ptr is non-null (handle must be non-null).
 * - fn_80076A58 copies src's shared pointer into dst->m_ptr through fn_80076A88 and returns *dst
 *   (dst must be non-null).
 * - fn_800ABAA4 sets the byte at +0x30 of handle->m_ptr when non-null (handle must be non-null).
 * - fn_800ABAE8 forwards handle->m_ptr, position, forward, and up to fn_800AC854 when non-null
 *   (handle must be non-null; output pointers may be null when unused).
 * - fn_800ABB14 forwards handle->m_ptr and distance to fn_800AC8D4 when non-null, otherwise
 *   returns false (handle must be non-null).
 * - fn_800ABB48 returns the word at 0x2C of the target, or 0 when the handle is empty.
 * - fn_800ABB80 forwards handle->m_ptr to fn_800AC980 (handle must be non-null).
 * - fn_800ABBA4 updates handle's path position for player and returns whether the handle stays
 *   active (signature inferred from Player::Behavior::Ground::fn_800831D8).
 * - fn_800ABBD8 passes the handle and player to fn_800AB8BC and returns what fn_800ACADC returns
 *   for the target.
 * - fn_800ABC0C passes handle and player to fn_800AB8BC and returns what fn_800ACB2C returns for
 *   handle->m_ptr, pos, dir, arg5, and radius (handle must be non-null).
 * - fn_8007684C passes the handle on to fn_8007686C. */
bool fn_8007646C(const UnkHandle_800ABCE8 *handle);
UnkHandle_800ABCE8 &fn_80076A58(UnkHandle_800ABCE8 *dst, const UnkHandle_800ABCE8 &src);
void fn_800ABAA4(UnkHandle_800ABCE8 *handle, bool flag);
void fn_800ABAE8(UnkHandle_800ABCE8 *handle, Fn8040Vector3 *position, Fn8040Vector3 *forward,
                 Fn8040Vector3 *up);
bool fn_800ABB14(UnkHandle_800ABCE8 *handle, float distance);
int fn_800ABB48(UnkHandle_800ABCE8 *handle);
void fn_800ABB80(UnkHandle_800ABCE8 *handle);
bool fn_800ABBA4(UnkHandle_800ABCE8 *handle, const boost::shared_ptr<Player::PlayerBase> &player);
int fn_800ABBD8(UnkHandle_800ABCE8 *handle, const boost::shared_ptr<Player::PlayerBase> &player);
int fn_800ABC0C(UnkHandle_800ABCE8 *handle, const boost::shared_ptr<Player::PlayerBase> &player,
                const Fn8040Vector3 &pos, const Fn8040Vector3 &dir, float radius, bool arg5);
bool fn_800ABC68(UnkHandle_800ABCE8 *handle, const boost::shared_ptr<Player::PlayerBase> &player);
void fn_8007684C(UnkHandle_800ABCE8 *handle);
}

#endif
