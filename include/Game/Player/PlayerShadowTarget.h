#ifndef GAME_PLAYER_PLAYERSHADOWTARGET_H
#define GAME_PLAYER_PLAYERSHADOWTARGET_H

#include "Game/Player/PlayerTargetBase.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Player {
class PlayerBase;

namespace Shadow {

/* Player::Shadow::PlayerTarget (class name from RTTI): what Shadow looks at with his head and aims
 * at with his weapon, 0x1C bytes. Each update searches the targets in front of him. The names of
 * the functions are inferred. */
class PlayerTarget : public PlayerTargetBase {
  public:
    class Impl;

    explicit PlayerTarget(const boost::shared_ptr<PlayerBase> &owner);
    virtual ~PlayerTarget();

    virtual void Update();

    /* The head looks at the first of these:
     * - the position at which the weapon aims, while the weapon is raised (PlayerMotion::IsAimed)
     *   and for one second after that
     * - the position that SetLookAtPosition has set, for duration seconds
     * - the nearest target to look at
     *
     * Without any of them HasLookAtPosition returns false, and GetLookAtPosition returns the
     * position 100 m ahead. */
    virtual bool HasLookAtPosition();
    /* Returns true when there is a target for the weapon (GetWeaponTarget). */
    virtual bool HasWeaponTarget();
    virtual void SetLookAtPosition(const Vector3 &position, float duration);
    virtual Vector3 GetLookAtPosition();
    /* Returns the position at which the weapon aims. The aim turns to the target for the weapon, or
     * straight ahead without one, by at most 360 degrees per second. */
    virtual Vector3 GetAimPosition();
    /* Returns the nearest target for the weapon that is in its range, or an empty pointer. The
     * search takes place while the player has the status bit SearchWeaponTarget. */
    virtual boost::weak_ptr<Target> GetWeaponTarget();
    /* Returns the nearest target of any kind in front of the player. */
    virtual boost::weak_ptr<Target> GetNearestTarget();
    /* Turns vector from the axes of the aim into the world's. */
    virtual Vector3 TransformToWorld(const Vector3 &vector);

  private:
    /* Not defined: the class is not copied. */
    PlayerTarget(const PlayerTarget &);
    PlayerTarget &operator=(const PlayerTarget &);

    /* 0x18 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(PlayerTarget, 0x1C);

/* Creates the target object of a player (name inferred). */
PlayerTargetBase *CreateTarget(const boost::shared_ptr<PlayerBase> &owner);

} // namespace Shadow
} // namespace Player

#endif
