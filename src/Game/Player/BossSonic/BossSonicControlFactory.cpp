/* Player::Npc::BossSonic::SonicTypeControl (class name from RTTI, with Player::Control::Factory
 * as its only base): the factory that makes Boss Sonic's controls. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Player/BossSonic/BossSonic.h"
#include "Game/Player/BossSonic/BossSonicControlAI.h"
#include "Game/Player/BossSonic/BossSonicControlRestart.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/Npc/NpcControlNoControl.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerControlBukuu.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

using Player::Control::Bukuu;
using Player::Control::ControlBase;
using Player::Control::Factory;

namespace Player {
namespace Npc {
namespace BossSonic {

/* Makes Boss Sonic's controls for npc and the work that they share: the AI (CreateControlAI) for
 * UserInput and Npc, the controls of CreateNoControl and CreateControlRestart for NoControl and
 * Restart, and Bukuu. Returns an empty pointer for any other id. The names of the members are
 * inferred. */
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
