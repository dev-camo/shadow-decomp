/* CharaColliBaseCharInfo (class described in Game/CharaColliBaseCharInfo.h). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliManager.h"

using namespace SonicteamUSA::System::CharaColli;

boost::shared_ptr<CharInfo> g_noOwner;
boost::shared_ptr<CharaColliAttack> g_noAttack;

CharaColliBaseCharInfo::CharaColliBaseCharInfo(u16 arg0, u16 arg1, boost::weak_ptr<CharInfo> owner)
    : CharaColliBase(arg0, arg1), m_owner(owner) {}

CharaColliBaseCharInfo::~CharaColliBaseCharInfo() {
    CharaColliManagerSingleton::Instance()->fn_800C46DC(this);
}
