/* Player::Npc::SonicType::SonicTypeControlFactory (class name from RTTI, with
 * Player::Control::Factory as its only base): the control factory of the Sonic-type NPCs. The file
 * name is inferred from the class, with the prefix Npc (see NpcBehaviorFirstMeet.cpp). Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/Npc/NpcSonicType.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcControlSonicType.h"
#include "Game/Player/Npc/NpcControlNoControl.h"
#include "Game/Player/Npc/NpcControlRestartFollow.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerControlBukuu.h"
#include "Game/Player/PlayerControlUserInput.h"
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

/* Makes a Sonic-type NPC's controls: UserInput, the controls of CreateControl, CreateNoControl and
 * CreateRestartFollow for Npc, NoControl and Restart, and Bukuu. Returns an empty pointer for any
 * other id. The member's name is inferred. */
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
