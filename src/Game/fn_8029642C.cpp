/* Player::Npc::FlyType::FlyTypeControlFactory (class name from RTTI, with
 * Player::Control::Factory as its only base): the control factory of the flying NPCs. The file
 * name is a placeholder after its first function. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/NpcFlyType.h"
#include "Game/Npc.h"
#include "Game/NpcControlFlyType.h"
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
namespace FlyType {

/* Makes a flying NPC's controls: id 0 the user-input control, 2 the flying NPC control
 * (fn_801F326C), 3 the no-control control (fn_8006D150), 4 the restart control (fn_8006D268) and
 * 5 Player::Control::Bukuu. Other ids, and failed allocations, give a null control. Member names
 * are inferred. */
class FlyTypeControlFactory : public Factory {
  public:
    FlyTypeControlFactory(const boost::shared_ptr<Npc> &npc);
    virtual ~FlyTypeControlFactory();
    virtual boost::shared_ptr<ControlBase> fn_800AECC8(int id);

    /* 0x4 */ boost::shared_ptr<Npc> m_npc;
};
CHECK_SIZEOF(FlyTypeControlFactory, 0xC);

FlyTypeControlFactory::FlyTypeControlFactory(const boost::shared_ptr<Npc> &npc) : m_npc(npc) {}

FlyTypeControlFactory::~FlyTypeControlFactory() {}

boost::shared_ptr<ControlBase> FlyTypeControlFactory::fn_800AECC8(int id) {
    boost::shared_ptr<ControlBase> control;
    switch (id) {
    case 0:
        control = boost::shared_ptr<ControlBase>(UserInput::Create(m_npc));
        break;
    case 2:
        control = boost::shared_ptr<ControlBase>(fn_801F326C(m_npc));
        break;
    case 3:
        control = boost::shared_ptr<ControlBase>(fn_8006D150(m_npc));
        break;
    case 4:
        control = boost::shared_ptr<ControlBase>(fn_8006D268(m_npc));
        break;
    case 5:
        control = boost::shared_ptr<ControlBase>(Bukuu::Create(m_npc));
        break;
    }
    return control;
}

} // namespace FlyType
} // namespace Npc
} // namespace Player

boost::shared_ptr<Factory> fn_8029642C(const boost::shared_ptr<Player::Npc::Npc> &npc) {
    return boost::shared_ptr<Factory>(new Player::Npc::FlyType::FlyTypeControlFactory(npc));
}
