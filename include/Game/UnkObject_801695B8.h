#ifndef GAME_UNKOBJECT_801695B8_H
#define GAME_UNKOBJECT_801695B8_H

#include "Game/CharInfo.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* GadgetUtility::Watcher (class name from RTTI: "boost::checked_deleter<GadgetUtility::Watcher>"):
 * the object that fn_801695B8 creates and returns in a shared pointer (UnkObject_801695B8 is kept
 * as a typedef alias for existing callers). The CircusBall, DashPanel, DashRing, Gong, JumpBoard,
 * LongSpring and Spring gadgets keep one, advance it each frame, ask it whether a character info
 * is currently on cooldown (or start a cooldown if a slot is free) and release it in their
 * destructors (behaviour inferred from the calls and implementation). */
namespace GadgetUtility {
class Watcher;
}
typedef GadgetUtility::Watcher UnkObject_801695B8;

extern "C" {
/* Creates and operates on a GadgetUtility::Watcher (placeholder names; behaviour inferred):
 * fn_801695B8 allocates Watcher and its owned implementation without null checks; fn_801697F0
 * advances its cooldown timers by dt seconds and fn_801697CC checks/records target (both require
 * object and its owned implementation to be non-null); fn_8016952C resets the shared pointer. */
boost::shared_ptr<UnkObject_801695B8> fn_801695B8(void);
void fn_801697F0(UnkObject_801695B8 *object, float dt);
bool fn_801697CC(UnkObject_801695B8 *object, const boost::weak_ptr<CharInfo> &target);
void fn_8016952C(boost::shared_ptr<UnkObject_801695B8> &object);
}

#endif
