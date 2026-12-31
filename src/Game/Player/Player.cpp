/* Player::Player implementation (class name from RTTI; filename inferred from Player::Player and
 * adjacent Player* units). */
#include "Game/Player/Player.h"

#include "Game/Common/PickupCharInfo.h"
#include "Game/Common/CharCommonCommand.h"

namespace Player {

Player::Player(CharacterId charId, const char *name)
    : PlayerBase(CATEGORY_PLAYER, charId, name), m_heldObject(), m_playerId(-1) {}

Player::~Player() {}

} // namespace Player

void Player::Player::SetPlayerId(s32 id) {
    m_playerId = id;
}

namespace Player {

void Player::Show() {
    m_status.Reset(PlayerStatus::Hidden);
}

void Player::Hide() {
    m_status.Set(PlayerStatus::Hidden);
}

bool Player::IsHidden() {
    return m_status.Test(PlayerStatus::Hidden);
}

void Player::SetHeldObject(const boost::weak_ptr<PickupCharInfo> &object) {
    m_heldObject = object;
    if (!m_heldObject.expired()) {
        m_status.Set(PlayerStatus::HoldObject);
    } else {
        m_status.Reset(PlayerStatus::HoldObject);
    }
}

void Player::ClearHeldObject() {
    m_heldObject.reset();
    m_status.Reset(PlayerStatus::HoldObject);
    m_status.Reset(PlayerStatus::PickupFinished);
}

void Player::DropHeldObject() {
    if (!m_heldObject.expired()) {
        boost::shared_ptr<PickupCharInfo> object = m_heldObject.lock();
        if (object) {
            object->ReceiveCommand(new CastCommand(m_self, m_worldUp));
            ClearHeldObject();
        }
    }
}

boost::weak_ptr<PickupCharInfo> Player::GetHeldObject() {
    return m_heldObject;
}

bool Player::IsPlayer() {
    return true;
}

bool Player::IsPlayerCharacter() {
    return true;
}

bool Player::IsPlayerOrNpcCharacter() {
    return true;
}

bool Player::CanGetItem() {
    return true;
}

bool Player::IsPlayerOrNpc() {
    return true;
}

} // namespace Player
