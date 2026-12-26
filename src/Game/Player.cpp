/* Player::Player implementation (class name from RTTI; filename inferred from Player::Player and
 * adjacent Player* units). */
#include "Game/Player.h"

#include "Game/PickupCharInfo.h"
#include "Game/PlayerCommands.h"

namespace Player {

Player::Player(UnkCharacterId charId, const char *name)
    : PlayerBase(1, charId, name), field_0x290(), field_0x298(-1) {}

Player::~Player() {}

} // namespace Player

extern "C" void fn_80077294(Player::Player *player, s32 id) {
    player->field_0x298 = id;
}

namespace Player {

void Player::fn_80073AA8() {
    m_status.Reset(PlayerStatus::Hidden);
}

void Player::fn_80073A80() {
    m_status.Set(PlayerStatus::Hidden);
}

bool Player::fn_80073A20() {
    return m_status.Test(PlayerStatus::Hidden);
}

void Player::fn_800735F8(const boost::weak_ptr<PickupCharInfo> &target) {
    field_0x290 = target;
    if (!field_0x290.expired()) {
        m_status.Set(PlayerStatus::HoldObject);
    } else {
        m_status.Reset(PlayerStatus::HoldObject);
    }
}

void Player::fn_800735FC() {
    field_0x290.reset();
    m_status.Reset(PlayerStatus::HoldObject);
    m_status.Reset(PlayerStatus::PickupFinished);
}

void Player::fn_80073600() {
    if (!field_0x290.expired()) {
        boost::shared_ptr<PickupCharInfo> target = field_0x290.lock();
        if (target) {
            target->ReceiveCommand(new CastCommand(field_0x260, field_0xE8));
            fn_800735FC();
        }
    }
}

boost::weak_ptr<PickupCharInfo> Player::fn_80073604() {
    return field_0x290;
}

bool Player::fn_80078B4C() {
    return true;
}

bool Player::fn_80078B44() {
    return true;
}

bool Player::fn_80078B3C() {
    return true;
}

bool Player::fn_80078B34() {
    return true;
}

bool Player::fn_80078B2C() {
    return true;
}

} // namespace Player
