/* CharaColliGeneralCharInfo (class described in CharaColliGeneralCharInfo.h). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Collision/CharaColliGeneralCharInfo.h"
#include "Game/Common/CharInfo.h"

using SonicteamUSA::System::Range::RangeDesc;

using namespace SonicteamUSA::System::CharaColli;

/* Requires a live owner: the lock() results are used without a null check (see the header). */
CharaColliGeneralCharInfo::CharaColliGeneralCharInfo(boost::weak_ptr<CharInfo> owner,
                                                     const RangeDesc *descs, u16 group, u16 id)
    : CharaColliGeneral(descs, owner.lock()->m_position, owner.lock()->m_rotation,
                        owner.lock()->m_rotateOrder, group, id, owner) {}

/* The same update as CharaColliBodyCharInfo's FollowOwner, whose comments cover the owner's
 * lifetime and the source forms. */
void CharaColliGeneralCharInfo::FollowOwner() {
    CharInfo *charInfo;
    if (this->GetOwner().expired() || !(charInfo = this->GetOwner().lock().get())) {
        return;
    }

    bool positionChanged = charInfo->m_position.x != m_position.x ||
                           charInfo->m_position.y != m_position.y ||
                           charInfo->m_position.z != m_position.z;
    if (positionChanged) {
        m_position = charInfo->m_position;
        m_transformChanged = true;
    }

    if (charInfo->m_rotation.x != m_rotation.x || charInfo->m_rotation.y != m_rotation.y ||
        charInfo->m_rotation.z != m_rotation.z) {
        m_rotation = charInfo->m_rotation;
        m_transformChanged = true;
    }

    if (charInfo->m_rotateOrder != m_rotateOrder) {
        m_rotateOrder = charInfo->m_rotateOrder;
        m_transformChanged = true;
    }
}
