/* Player::Behavior::PickupWeapon (class name from RTTI): player weapon-pickup/drop behaviour. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorPickupWeapon.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

PickupWeapon::PickupWeapon(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, "PickupWeapon", 0x16) {}

PickupWeapon::~PickupWeapon() {}

bool PickupWeapon::fn_802EB530(int previousId, const InitializeArgs &args) {
    const InitializeArgsPickupWeapon *pickupArgs =
        dynamic_cast<const InitializeArgsPickupWeapon *>(&args);
    if (previousId == 0x16) {
        return false;
    }
    if (pickupArgs->m_target.expired() && m_player->field_0x238->UnkSlot5() == 0) {
        return false;
    }
    return true;
}

void PickupWeapon::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsPickupWeapon *pickupArgs =
        dynamic_cast<const InitializeArgsPickupWeapon *>(&args);
    if (pickupArgs->m_target.expired()) {
        m_player->field_0x230->fn_8006CB7C(0x1B, 0.0f);
        m_player->field_0x230->fn_800AA6C0(false);
        m_state = 1;
        m_target.reset();
    } else {
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1F)) {
            m_player->field_0x230->fn_8006CB7C(0x1A, 0.0f);
            m_player->field_0x230->fn_800AA6C0(false);
            m_player->field_0x238->UnkSlot11();
            m_state = 0;
        } else {
            m_player->field_0x230->fn_8006CB7C(0x1A, 0.0f);
            m_state = 0;
        }
        m_target = pickupArgs->m_target;
    }
    fn_8007B470(&m_player->field_0x74,
                MotionEventCallback(boost::bind(&PickupWeapon::fn_8008CCF4, this, _1)));
    m_eventFired = false;
    fn_8040CE60(&m_player->field_0x18);
}

void PickupWeapon::fn_802EB454(int) {
    fn_8007AFE8(&m_player->field_0x74);
}

void PickupWeapon::Update(float) {
    if (m_eventFired) {
        switch (m_state) {
        case 0: {
            boost::shared_ptr<CharInfo> target = m_target.lock();
            if (target) {
                target->fn_801DC980(new UseCommand(m_player->field_0x260));
            }
        }
            m_state = 4;
            break;
        case 1:
            m_player->field_0x238->UnkSlot11();
            m_state = 4;
            break;
        case 2:
            m_player->field_0x238->UnkSlot11();
            m_state = 3;
            break;
        }
        m_eventFired = false;
    }
    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);
    if (fn_800A9E1C(m_player)) {
        switch (m_state) {
        case 3:
            m_player->field_0x230->fn_8006CB7C(0x1A, 0.0f);
            m_state = 0;
            break;
        case 4:
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
            break;
        }
    }
}

void PickupWeapon::fn_8008CCF4(MotionEventArgs &event) {
    switch (event.field_0x0) {
    case 0x5000:
        m_eventFired = true;
        break;
    }
}

void PickupWeapon::fn_80076CA4() {}

Behavior *PickupWeapon::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new PickupWeapon(player);
}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0C90 = {
    Player::Behavior::PickupWeapon::Create, 0, 0};
