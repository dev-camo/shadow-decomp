/* CharaColliBaseCharInfo (class described in CharaColliBase.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliManager.h"

using namespace SonicteamUSA::System::CharaColli;

const boost::shared_ptr<CharInfo> g_noOwner;
const boost::shared_ptr<CharaColliAttack> g_noAttack;

CharaColliBaseCharInfo::CharaColliBaseCharInfo(u16 group, u16 id, boost::weak_ptr<CharInfo> owner)
    : CharaColliBase(group, id), m_owner(owner) {}

CharaColliBaseCharInfo::~CharaColliBaseCharInfo() {
    CharaColliManagerSingleton::Instance()->Remove(this);
}
