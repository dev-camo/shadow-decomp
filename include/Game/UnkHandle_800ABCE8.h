#ifndef GAME_UNKHANDLE_800ABCE8_H
#define GAME_UNKHANDLE_800ABCE8_H

#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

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
/* Functions of the handle, which the Player::Controller file calls (behaviour from their bodies;
 * names unknown, result types inferred). fn_800ABB48 returns the word at 0x2C of the target, or 0
 * when the handle is empty. fn_800ABBD8 passes the handle and player to fn_800AB8BC and returns
 * what fn_800ACADC returns for the target. fn_8007684C passes the handle on to fn_8007686C. */
int fn_800ABB48(UnkHandle_800ABCE8 *handle);
int fn_800ABBD8(UnkHandle_800ABCE8 *handle, const boost::shared_ptr<Player::PlayerBase> &player);
void fn_8007684C(UnkHandle_800ABCE8 *handle);
}

#endif
