#ifndef GAME_UNKOBJECT_801695B8_H
#define GAME_UNKOBJECT_801695B8_H

#include "Game/CharInfo.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* GadgetUtility::Watcher (class name from RTTI: "boost::checked_deleter<GadgetUtility::Watcher>"):
 * the object that fn_801695B8 creates and returns in a shared pointer (UnkObject_801695B8 is kept
 * as a typedef alias for existing callers). The CircusBall, DashPanel, DashRing, Gong, JumpBoard,
 * LongSpring and Spring gadgets keep one, advance it each frame, ask it whether a character info
 * is currently on cooldown (or start a cooldown if a slot is free) and release it in their
 * destructors (behaviour inferred from the calls and implementation). */
namespace GadgetUtility {

class WatcherImpl;

class Watcher {
  public:
    Watcher();
    ~Watcher();

    /* Counts the cooldown timers down by dt seconds. This and Check are members in the North
     * American Xbox release (0x181E80, 0x1823F0); the names are inferred. */
    void Update(float dt);
    /* Returns true when the character info is on cooldown or every slot is in use. Otherwise starts
     * its cooldown and returns false. */
    bool Check(const boost::weak_ptr<CharInfo> &target);

    /* 0x0 */ boost::scoped_ptr<WatcherImpl> m_impl;
};
CHECK_SIZEOF(Watcher, 0x4);

} // namespace GadgetUtility
typedef GadgetUtility::Watcher UnkObject_801695B8;

extern "C" {
/* Creates a Watcher and its implementation, neither with a null check, and resets a pointer to one
 * (placeholder names; behaviour inferred). */
boost::shared_ptr<UnkObject_801695B8> fn_801695B8(void);
void fn_8016952C(boost::shared_ptr<UnkObject_801695B8> &object);
}

#endif
