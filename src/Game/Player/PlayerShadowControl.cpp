/* Player::Shadow::ShadowControl (class name from RTTI): the factory of Shadow's controls. The file
 * name is inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Player/PlayerShadowControl.h"
#include "Game/Player/PlayerControlApproach.h"
#include "Game/Player/PlayerControlBukuu.h"
#include "Game/Player/PlayerControlUserInput.h"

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
