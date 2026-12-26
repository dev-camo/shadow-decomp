/* CharaColliBodyCharInfo (class described in Game/CharaColliBodyCharInfo.h). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/CharaColliBodyCharInfo.h"
#include "Game/CharInfo.h"

using namespace SonicteamUSA::System::CharaColli;

/* Requires a live owner: the lock() results are used without a null check (see the header). */
CharaColliBodyCharInfo::CharaColliBodyCharInfo(boost::weak_ptr<CharInfo> owner,
                                               const UnkRangeDesc_80037668 *desc, u16 arg0,
                                               u16 arg1)
    : CharaColliBody(desc, owner.lock()->m_position, owner.lock()->m_rotation,
                     owner.lock()->m_rotateOrder, arg0, arg1, owner) {}

/* Borrows the owner's raw pointer: the temporary shared pointer from lock() is destroyed
 * (0x800C16F0) before the null test and the first read of the owner's fields (0x800C170C), so
 * the update relies on another strong owner keeping the owner alive. */
void CharaColliBodyCharInfo::UnkSlot32() {
    /* One condition: with the owner fetched in a statement of its own, the null test compiles to
     * a different branch layout. */
    CharInfo *charInfo;
    if (this->GetOwner().expired() || (charInfo = this->GetOwner().lock().get()) == 0) {
        return;
    }

    /* A named result: the original keeps this test's value in a register before branching on it,
     * which the same test written in the if condition (as for the rotation below) does not. */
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

    if (charInfo->m_rotateOrder != m_rotateOrder) {
        m_rotateOrder = charInfo->m_rotateOrder;
        field_0x28 = 1;
    }
}

void CharaColliBodyCharInfo::SetRotation(const UnkRotation3 &rotation) {}

void CharaColliBodyCharInfo::SetPosition(const Vector3 &position) {}

CharaColliBodyCharInfo::~CharaColliBodyCharInfo() {}
