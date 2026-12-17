#ifndef GAME_PLAYERSHADOWELECTRIC_H
#define GAME_PLAYERSHADOWELECTRIC_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {

class PlayerBase;

namespace Shadow {

/* The 0x1C-byte object that holds Electric's effect (placeholder name; its class has no RTTI).
 * Defined in Game/PlayerShadowElectric.cpp. */
class UnkElectricObject_8028DDC0;

/* Player::Shadow::Electric (class name and base from RTTI): a 0x30-byte task that Player::Effect's
 * implementation creates (Game/PlayerEffect.cpp). Its constructor creates the object at 0x28,
 * which keeps the slot, and stores the task in the slot; the destructor clears the slot. */
class Electric : public Task {
  public:
    Electric(Task *parent, const boost::shared_ptr<PlayerBase> &player, Electric **slot);
    virtual ~Electric();

    /* Ends the effect: clears the slot, resets bit 0x26 of the player's bit set at 0xA8, sets
     * the object's state to 2 (fading out) and requests the effect to stop. The task finishes
     * once the fade ends (behaviour inferred). */
    void fn_8028D834();
    /* Runs the object; finishes the task when it returns false. */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkElectricObject_8028DDC0> field_0x28;

  private:
    Electric(const Electric &);
    Electric &operator=(const Electric &);
};
CHECK_SIZEOF(Electric, 0x30);

} // namespace Shadow
} // namespace Player

#endif
