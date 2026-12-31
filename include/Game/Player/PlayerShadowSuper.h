#ifndef GAME_PLAYER_PLAYERSHADOWSUPER_H
#define GAME_PLAYER_PLAYERSHADOWSUPER_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {

class PlayerBase;

namespace Shadow {

/* Player::Shadow::Super (class name and base from RTTI): a 0x30-byte task that Player::Effect's
 * implementation creates (PlayerEffect.cpp). Its constructor (USA (GUPE8P) 0x8027E2D0) creates
 * a 0x78-byte implementation object (Super::Impl, defined in PlayerShadowSuper.cpp), which
 * keeps the slot, at 0x28 and stores the task in the slot. Impl and End are inferred names. */
class Super : public Task {
  public:
    class Impl;

    Super(Task *parent, const boost::shared_ptr<PlayerBase> &player, Super **slot);
    virtual ~Super();
    /* Finishes the task once the implementation object's update returns false. */
    virtual void Update(float dt);

    /* Clears the slot, resets the status bits Super, SuperFlight and WeaponLocked, takes back the
     * player's unlimited ammunition (PlayerBase::SetUnlimitedBullet), drops its weapon
     * (Player::WeaponBase::CastWeapon) and sets the implementation object's state to STATE_FADE_OUT
     * (name inferred, matching Awake::End and Slow::End). */
    void End();

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;

  private:
    Super(const Super &);
    Super &operator=(const Super &);
};
CHECK_SIZEOF(Super, 0x30);

} // namespace Shadow
} // namespace Player

#endif
