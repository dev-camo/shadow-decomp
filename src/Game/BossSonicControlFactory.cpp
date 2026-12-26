/* Player::Npc::BossSonic::SonicTypeControl (class name from RTTI, with Player::Control::Factory
 * as its only base): the factory that makes Boss Sonic's controls. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/BossSonic.h"
#include "Game/BossSonicControlAI.h"
#include "Game/BossSonicControlRestart.h"
#include "Game/Npc.h"
#include "Game/NpcControlNoControl.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerControlBukuu.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Player::Control::Bukuu;
using Player::Control::ControlBase;
using Player::Control::Factory;

namespace Player {
namespace Npc {
namespace BossSonic {

/* Makes Boss Sonic's controls for the character npc and the shared work: ids 0 and 2 make the AI
 * control (CreateControlAI), 3 the no-control control (CreateNoControl), 4 the restart control
 * (CreateControlRestart) and 5 Player::Control::Bukuu. Other ids, and failed allocations, give a
 * null control. Member names are inferred. */
class SonicTypeControl : public Factory {
  public:
    SonicTypeControl(const boost::shared_ptr<Npc> &npc,
                     const boost::shared_ptr<BossSonicWork> &work);
    virtual ~SonicTypeControl();
    virtual boost::shared_ptr<ControlBase> Create(Control::Type::Id id);

    /* 0x04 */ boost::shared_ptr<Npc> m_npc;
    /* 0x0C */ boost::shared_ptr<BossSonicWork> m_work;
};
CHECK_SIZEOF(SonicTypeControl, 0x14);

SonicTypeControl::SonicTypeControl(const boost::shared_ptr<Npc> &npc,
                                   const boost::shared_ptr<BossSonicWork> &work)
    : m_npc(npc), m_work(work) {}

SonicTypeControl::~SonicTypeControl() {}

boost::shared_ptr<ControlBase> SonicTypeControl::Create(Control::Type::Id id) {
    boost::shared_ptr<ControlBase> control;
    switch (id) {
    case Control::Type::UserInput:
        control = boost::shared_ptr<ControlBase>(CreateControlAI(m_npc, m_work));
        break;
    case Control::Type::Npc:
        control = boost::shared_ptr<ControlBase>(CreateControlAI(m_npc, m_work));
        break;
    case Control::Type::NoControl:
        control = boost::shared_ptr<ControlBase>(CreateNoControl(m_npc));
        break;
    case Control::Type::Restart:
        control = boost::shared_ptr<ControlBase>(CreateControlRestart(m_work));
        break;
    case Control::Type::Bukuu:
        control = boost::shared_ptr<ControlBase>(Bukuu::Create(m_npc));
        break;
    }
    return control;
}

boost::shared_ptr<Factory> CreateControlFactory(const boost::shared_ptr<Npc> &npc,
                                                const boost::shared_ptr<BossSonicWork> &work) {
    return boost::shared_ptr<Factory>(new SonicTypeControl(npc, work));
}

} // namespace BossSonic
} // namespace Npc
} // namespace Player
