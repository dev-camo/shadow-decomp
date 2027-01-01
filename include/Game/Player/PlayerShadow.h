#ifndef GAME_PLAYER_PLAYERSHADOW_H
#define GAME_PLAYER_PLAYERSHADOW_H

#include "Game/Player/Player.h"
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
    PlayerShadow(CharacterId character);
    virtual ~PlayerShadow();

    /* Creates the tasks and the other parts of the player. */
    virtual void Initialize();

    /* Creates a player and initializes it (name inferred). */
    static boost::shared_ptr<Player> Create(CharacterId character);
};
CHECK_SIZEOF_GC(PlayerShadow, 0x29C);
CHECK_SIZEOF_PS2(PlayerShadow, 0x330);

namespace Shadow {

/* The names of these functions are inferred. */

/* Creates a player for user (0 or 1), registers it with PlayerManager and stores its id in
 * g_player1Id or g_player2Id. Nothing reads the last argument; the callers pass user again. */
void Spawn(CharacterId character, int user, int unused);

/* Every character needs the archive of Shadow, for the motions, and its own. AddRefResources takes
 * a reference on both, and ReleaseResources gives them back. */
void AddRefResources(CharacterId character);
void ReleaseResources(CharacterId character);

} // namespace Shadow
} // namespace Player

/* Allocates and wraps an EmbeddedGun::AutoRifle (function name inferred; cdecl in the North
 * American Xbox release at 0x262450). */
boost::shared_ptr<Weapon::WeaponGunBase>
CreateEmbeddedAutoRifle(const boost::weak_ptr<CharInfo> &owner,
                        const boost::weak_ptr<Player::PlayerBase> &player);
/* Allocates and wraps an EmbeddedBazooka::Bazooka (function name inferred; cdecl in the North
 * American Xbox release at 0x2624F0). */
boost::shared_ptr<Weapon::WeaponCannonBase>
CreateEmbeddedBazooka(const boost::weak_ptr<CharInfo> &owner,
                      const boost::weak_ptr<Player::PlayerBase> &player);

#endif
