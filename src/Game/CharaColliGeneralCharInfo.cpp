/* CharaColliGeneralCharInfo (class described in Game/CharaColliGeneralCharInfo.h). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CharaColliGeneralCharInfo.h"
#include "Game/CharInfo.h"

using namespace SonicteamUSA::System::CharaColli;

/* Requires a live owner: the lock() results are used without a null check (see the header). */
CharaColliGeneralCharInfo::CharaColliGeneralCharInfo(boost::weak_ptr<CharInfo> owner,
                                                     const UnkRangeDesc_80037668 *descs, u16 arg0,
                                                     s16 arg1)
    : CharaColliGeneral(descs, owner.lock()->m_position, owner.lock()->m_rotation,
                        owner.lock()->field_0x30, arg0, arg1, owner) {}

/* The same update as CharaColliBodyCharInfo's UnkSlot32, whose comments cover the owner's
 * lifetime and the source forms. */
void CharaColliGeneralCharInfo::UnkSlot32() {
    CharInfo *charInfo;
    if (fn_800586EC(this).expired() || (charInfo = fn_800586EC(this).lock().get()) == 0) {
        return;
    }

    bool positionChanged = charInfo->m_position.x != m_position.x ||
                           charInfo->m_position.y != m_position.y ||
                           charInfo->m_position.z != m_position.z;
    if (positionChanged) {
        m_position = charInfo->m_position;
        field_0x28 = 1;
    }

    if (charInfo->m_rotation.x != m_rotation.x || charInfo->m_rotation.y != m_rotation.y ||
        charInfo->m_rotation.z != m_rotation.z) {
        m_rotation = charInfo->m_rotation;
        field_0x28 = 1;
    }

    if (charInfo->field_0x30 != field_0x58) {
        field_0x58 = charInfo->field_0x30;
        field_0x28 = 1;
    }
}
