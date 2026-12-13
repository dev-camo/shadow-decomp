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
    /* Stores player for subsequent fn_800AECC8 calls. Controls that use m_player (such as
     * Control::Bukuu, which dereferences its player pointer during initialization) require player
     * to be non-null and live. */
    explicit ShadowControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ShadowControl();
    /* Creates a control for id 0 (Control::UserInput), 1 (Control::Approach), or 5
     * (Control::Bukuu), and returns an empty shared_ptr for any other id. Controls that use
     * m_player require it to be non-null and live. */
    virtual boost::shared_ptr<Control::ControlBase> fn_800AECC8(int id);

    static boost::shared_ptr<Control::Factory> Create(const boost::shared_ptr<PlayerBase> &player);

    /* 0x04 */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(ShadowControl, 0xC);

} // namespace Shadow
} // namespace Player

#endif
