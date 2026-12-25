#ifndef GAME_PLAYERSHADOWELECTRIC_H
#define GAME_PLAYERSHADOWELECTRIC_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {

class PlayerBase;

namespace Shadow {

/* Player::Shadow::Electric (class name and base from RTTI): a 0x30-byte task that Player::Effect's
 * implementation creates (Game/PlayerEffect.cpp). Its constructor creates a 0x1C-byte
 * implementation object (Electric::Impl, defined in Game/PlayerShadowElectric.cpp) at 0x28, which
 * keeps the slot, and stores the task in the slot; the destructor clears the slot. Impl and End
 * are inferred names. */
class Electric : public Task {
  public:
    class Impl;

    Electric(Task *parent, const boost::shared_ptr<PlayerBase> &player, Electric **slot);
    virtual ~Electric();

    /* Ends the effect: clears the slot, resets bit 0x26 of the player's bit set at 0xA8, sets
     * the implementation object's state to STATE_FADE_OUT and requests the effect to stop. The
     * task finishes once the fade ends (name inferred, matching Super::End and Awake::End). */
    void End();
    /* Runs the implementation object; finishes the task when it returns false. */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;

  private:
    Electric(const Electric &);
    Electric &operator=(const Electric &);
};
CHECK_SIZEOF(Electric, 0x30);

} // namespace Shadow
} // namespace Player

#endif
