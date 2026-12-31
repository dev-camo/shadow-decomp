#ifndef GAME_PLAYER_PLAYERTARGETBASE_H
#define GAME_PLAYER_PLAYERTARGETBASE_H

#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

class Target;

namespace Player {
class PlayerBase;

/* Player::PlayerTargetBase (class name from RTTI): what a player looks at and aims at, and the
 * Target by which others find the player, 0x18 bytes. The base class only has the player's own
 * Target and the searches that every player needs. The virtual functions from HasLookAtPosition to
 * GetNearestTarget do nothing here or return false, the zero vector or an empty pointer.
 * Shadow::PlayerTarget overrides all of them, the targets of the NPCs only GetNearestTarget.
 *
 * The names of the functions and members are inferred. The position that the head looks at is
 * called LookAtPosition after the class of the command that sets it, SetLookAtPositionCommand. */
class PlayerTargetBase {
  public:
    explicit PlayerTargetBase(const boost::shared_ptr<PlayerBase> &owner);
    virtual ~PlayerTargetBase();

    /* Moves the player's own Target with the player, or with the vehicle that the player drives,
     * unless the status bit KeepTargetPosition is set. Switches it off while the player has the
     * status bit Hidden or NoTarget. Also turns m_sideAngle, by up to 200 degrees per second. */
    virtual void Update();

    virtual bool HasLookAtPosition();
    virtual bool HasWeaponTarget();
    virtual void SetLookAtPosition(const Vector3 &position, float duration);
    virtual Vector3 GetLookAtPosition();
    virtual Vector3 GetAimPosition();
    virtual boost::weak_ptr<Target> GetWeaponTarget();
    virtual boost::weak_ptr<Target> GetNearestTarget();
    /* Turns vector from the player's axes into the world's. */
    virtual Vector3 TransformToWorld(const Vector3 &vector);

    /* Returns the angle by which the stick turns the aim to the side: up to 40 degrees, positive to
     * the left. The stick does that while the player has the status bit AimToSide. */
    float GetSideAngle();

    /* Finds the nearest target of the homing attack within 15 m. When direction is longer than 0.3,
     * it looks on the side to which direction points, first within 45 degrees of it; otherwise it
     * looks in front of the player. Targets above the player only count with the status bit
     * SuperFlight. */
    boost::weak_ptr<Target> FindHomingTarget(const Vector3 &direction);
    /* Finds the target nearest to position that has one of the flags in mask and lies in the cone
     * around direction. coneLimit is the cosine of the cone's half angle. */
    boost::weak_ptr<Target> FindTargetInCone(const Vector3 &position, const Vector3 &direction,
                                             float coneLimit, u32 mask);
    /* Returns the player's own Target. */
    boost::weak_ptr<Target> GetTarget();

  protected:
    /* 0x04 */ boost::shared_ptr<PlayerBase> m_owner;
    /* 0x0C */ boost::shared_ptr<Target> m_target; /* the player's own */
    /* 0x14 */ float m_sideAngle;

  private:
    /* Not defined: the class is not copied. */
    PlayerTargetBase(const PlayerTargetBase &);
    PlayerTargetBase &operator=(const PlayerTargetBase &);
};
CHECK_SIZEOF(PlayerTargetBase, 0x18);

} // namespace Player

#endif
