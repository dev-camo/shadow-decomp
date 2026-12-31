/* Player::Npc::BossSonic::Desire::BossSonicDesireBase (class name from RTTI). The file name is
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/BossSonic/BossSonicDesireBase.h"

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

BossSonicDesireBase::BossSonicDesireBase(const boost::shared_ptr<BossSonicWork> &work,
                                         const char *name, s32 id)
    : Boss::Desire::DesireBase(name, id), m_work(work) {}

BossSonicDesireBase::~BossSonicDesireBase() {}

void BossSonicDesireBase::OnSelect() {}

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player
