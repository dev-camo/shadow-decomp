#ifndef GAME_PLAYER_PLAYERSHADOWCONTROL_H
#define GAME_PLAYER_PLAYERSHADOWCONTROL_H

#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerControl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Shadow {

/* Player::Shadow::ShadowControl (class name from RTTI): makes Shadow's controls. */
class ShadowControl : public Control::Factory {
  public:
    /* The controls that Create makes are for player, which must not be null (unchecked). */
    explicit ShadowControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowControl();
    /* Makes the controls UserInput, Approach and Bukuu. Returns an empty pointer for any other
     * id. */
    virtual boost::shared_ptr<Control::ControlBase> Create(Control::Type::Id id);

    /* 0x04 */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(ShadowControl, 0xC);

/* Returns a new ShadowControl for the player (name inferred). */
boost::shared_ptr<Control::Factory>
CreateControlFactory(const boost::shared_ptr<PlayerBase> &player);

} // namespace Shadow
} // namespace Player

#endif
