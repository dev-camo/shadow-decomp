#ifndef GAME_PLAYERSHADOW_H
#define GAME_PLAYERSHADOW_H

#include "Game/Player.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

class CharInfo;
class Task;

namespace Weapon {
class WeaponCannonBase;
class WeaponGunBase;
} // namespace Weapon

namespace Player {

/* Player::PlayerShadow (class name from RTTI): a player who is Shadow or one of the characters of
 * the two-player game, 0x29C bytes. It has no data members of its own. */
class PlayerShadow : public Player {
  public:
    /* The constructor takes the resources of the character (Shadow::AddRefResources) and creates
     * the project of the arrow over the vehicles (VehicleArrow). The destructor undoes both. */
    PlayerShadow(UnkCharacterId character);
    virtual ~PlayerShadow();

    /* Creates the tasks and the other parts of the player. */
    virtual void Initialize();

    /* Creates a player and initializes it (name inferred). */
    static boost::shared_ptr<Player> Create(UnkCharacterId character);
};
CHECK_SIZEOF(PlayerShadow, 0x29C);

namespace Shadow {

/* The names of these functions are inferred. */

/* Creates a player for user (0 or 1), registers it with PlayerManager and stores its id in
 * g_player1Id or g_player2Id. Nothing reads the last argument; the callers pass user again. */
void Spawn(UnkCharacterId character, int user, int unused);

/* Every character needs the archive of Shadow, for the motions, and its own. AddRefResources takes
 * a reference on both, and ReleaseResources gives them back. */
void AddRefResources(UnkCharacterId character);
void ReleaseResources(UnkCharacterId character);

} // namespace Shadow
} // namespace Player

extern "C" {
/* Allocates and wraps a 0x44-byte WeaponGunBase subclass (USA (GUPE8P) 0x8034FED4). */
boost::shared_ptr<Weapon::WeaponGunBase>
fn_8034FED4(const boost::weak_ptr<CharInfo> &arg0, const boost::weak_ptr<Player::PlayerBase> &arg1);
/* Allocates and wraps a 0x44-byte WeaponCannonBase subclass (USA (GUPE8P) 0x8034FD14). */
boost::shared_ptr<Weapon::WeaponCannonBase>
fn_8034FD14(const boost::weak_ptr<CharInfo> &arg0, const boost::weak_ptr<Player::PlayerBase> &arg1);
}

#endif
