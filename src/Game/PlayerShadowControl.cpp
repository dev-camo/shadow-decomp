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

boost::shared_ptr<Control::ControlBase> ShadowControl::Create(Control::Type::Id id) {
    boost::shared_ptr<Control::ControlBase> result;
    switch (id) {
    case Control::Type::UserInput:
        result = boost::shared_ptr<Control::ControlBase>(Control::UserInput::Create(m_player));
        break;
    case Control::Type::Approach:
        result = boost::shared_ptr<Control::ControlBase>(Control::Approach::Create(m_player));
        break;
    case Control::Type::Bukuu:
        result = boost::shared_ptr<Control::ControlBase>(Control::Bukuu::Create(m_player));
        break;
    }
    return result;
}

boost::shared_ptr<Control::Factory>
CreateControlFactory(const boost::shared_ptr<PlayerBase> &player) {
    return boost::shared_ptr<Control::Factory>(new ShadowControl(player));
}

} // namespace Shadow
} // namespace Player
