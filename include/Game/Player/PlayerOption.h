#ifndef GAME_PLAYER_PLAYEROPTION_H
#define GAME_PLAYER_PLAYEROPTION_H

#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace Player {

class PlayerBase;

/* The two character infos that stand for a player beside the player's own, 0x18 bytes (the names of
 * the class, its members and its functions are inferred): a Player::InternalOption and a
 * Player::ExternalOption (class names from RTTI, both defined in PlayerOption.cpp). The
 * collisions of the player's attacks belong to one of them, the player's shots to the external one,
 * and a vehicle gets both for its driver. They pass the commands that they receive on to the
 * player. PlayerBase::Initialize creates the object and PlayerBase::Finalize deletes it. */
class PlayerOptions {
  public:
    enum Index { OPTION_INTERNAL = 0, OPTION_EXTERNAL = 1 };

    PlayerOptions(const boost::shared_ptr<PlayerBase> &player);
    ~PlayerOptions();

    /* Copies the player's position, rotation, velocity, acceleration, rotate order and frame time
     * pointer to both options. */
    void Update();
    /* The type of index is inferred from the PS2 release (SLUS-21261), which passes it as one byte
     * (0x3D6D50). */
    boost::weak_ptr<CharInfo> GetOption(Index index);
    /* Stores the player's user in both options (CharInfo::m_userID). */
    void SetUserID(int userID);
    /* Returns whether info is one of the two options. */
    bool Contains(const boost::shared_ptr<CharInfo> &info) const {
        if (m_options[OPTION_INTERNAL] == info) {
            return true;
        }
        if (m_options[OPTION_EXTERNAL] == info) {
            return true;
        }
        return false;
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ boost::shared_ptr<CharInfo> m_options[2];
};
CHECK_SIZEOF(PlayerOptions, 0x18);

} // namespace Player

#endif
