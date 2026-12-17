/* Player::Shadow::ShadowControl (class name from RTTI, with Player::Control::Factory as its only
 * base). File name, constructor/destructor, and Create names are inferred. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PlayerShadowControl.h"
#include "Game/PlayerControlApproach.h"
#include "Game/PlayerControlBukuu.h"
#include "Game/PlayerControlUserInput.h"

namespace Player {
namespace Shadow {

ShadowControl::ShadowControl(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {}

ShadowControl::~ShadowControl() {}

boost::shared_ptr<Control::ControlBase> ShadowControl::fn_800AECC8(int id) {
    boost::shared_ptr<Control::ControlBase> result;
    switch (id) {
    case 0:
        result = boost::shared_ptr<Control::ControlBase>(Control::UserInput::Create(m_player));
        break;
    case 1:
        result = boost::shared_ptr<Control::ControlBase>(Control::Approach::Create(m_player));
        break;
    case 5:
        result = boost::shared_ptr<Control::ControlBase>(Control::Bukuu::Create(m_player));
        break;
    }
    return result;
}

boost::shared_ptr<Control::Factory>
ShadowControl::Create(const boost::shared_ptr<PlayerBase> &player) {
    return boost::shared_ptr<Control::Factory>(new ShadowControl(player));
}

} // namespace Shadow
} // namespace Player
