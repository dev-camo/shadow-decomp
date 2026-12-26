#ifndef GAME_PLAYERSHADOWCONTROL_H
#define GAME_PLAYERSHADOWCONTROL_H

#include "Game/PlayerBase.h"
#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Shadow {

/* Player::Shadow::ShadowControl (class name from RTTI, with Player::Control::Factory as its only
 * base). Constructor/destructor and Create names are inferred. */
class ShadowControl : public Control::Factory {
  public:
    /* Stores player for subsequent Create calls. Controls that use m_player (such as
     * Control::Bukuu, which dereferences its player pointer during initialization) require player
     * to be non-null and live. */
    explicit ShadowControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowControl();
    /* Creates a control for id 0 (Control::UserInput), 1 (Control::Approach), or 5
     * (Control::Bukuu), and returns an empty shared_ptr for any other id. Controls that use
     * m_player require it to be non-null and live. */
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
