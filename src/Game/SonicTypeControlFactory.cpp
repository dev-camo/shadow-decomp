/* Player::Npc::SonicType::SonicTypeControlFactory (class name from RTTI, with
 * Player::Control::Factory as its only base): the control factory of the Sonic-type NPCs. The file
 * name is inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/NpcSonicType.h"
#include "Game/Npc.h"
#include "Game/NpcControlSonicType.h"
#include "Game/NpcControlNoControl.h"
#include "Game/NpcControlRestartFollow.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerControlBukuu.h"
#include "Game/PlayerControlUserInput.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::Bukuu;
using Player::Control::ControlBase;
using Player::Control::Factory;
using Player::Control::UserInput;

namespace Player {
namespace Npc {
namespace SonicType {

/* Makes a Sonic-type NPC's controls: id 0 the user-input control, 2 the Sonic-type NPC control
 * (CreateControl), 3 the no-control control (CreateNoControl), 4 the restart control
 * (CreateRestartFollow) and 5 Player::Control::Bukuu. Other ids, and failed allocations, give a
 * null control. Member names are inferred. */
class SonicTypeControlFactory : public Factory {
  public:
    SonicTypeControlFactory(const boost::shared_ptr<Npc> &npc);
    virtual ~SonicTypeControlFactory();
    virtual boost::shared_ptr<ControlBase> Create(Control::Type::Id id);

    /* 0x4 */ boost::shared_ptr<Npc> m_npc;
};
CHECK_SIZEOF(SonicTypeControlFactory, 0xC);

SonicTypeControlFactory::SonicTypeControlFactory(const boost::shared_ptr<Npc> &npc) : m_npc(npc) {}

SonicTypeControlFactory::~SonicTypeControlFactory() {}

boost::shared_ptr<ControlBase> SonicTypeControlFactory::Create(Control::Type::Id id) {
    boost::shared_ptr<ControlBase> control;
    switch (id) {
    case Control::Type::UserInput:
        control = boost::shared_ptr<ControlBase>(UserInput::Create(m_npc));
        break;
    case Control::Type::Npc:
        control = boost::shared_ptr<ControlBase>(CreateControl(m_npc));
        break;
    case Control::Type::NoControl:
        control = boost::shared_ptr<ControlBase>(CreateNoControl(m_npc));
        break;
    case Control::Type::Restart:
        control = boost::shared_ptr<ControlBase>(CreateRestartFollow(m_npc));
        break;
    case Control::Type::Bukuu:
        control = boost::shared_ptr<ControlBase>(Bukuu::Create(m_npc));
        break;
    }
    return control;
}

boost::shared_ptr<Factory> CreateControlFactory(const boost::shared_ptr<Npc> &npc) {
    return boost::shared_ptr<Factory>(new SonicTypeControlFactory(npc));
}

} // namespace SonicType
} // namespace Npc
} // namespace Player
