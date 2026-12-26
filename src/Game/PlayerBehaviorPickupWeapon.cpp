/* Player::Behavior::PickupWeapon (class name from RTTI): player weapon-pickup/drop behaviour. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorPickupWeapon.h"
#include "Game/CharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerWeaponBase.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

PickupWeapon::PickupWeapon(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, "PickupWeapon", Type::PickupWeapon) {}

PickupWeapon::~PickupWeapon() {}

bool PickupWeapon::CanInitialize(Type::Id previousId, const InitializeArgs &args) {
    const InitializeArgsPickupWeapon *pickupArgs =
        dynamic_cast<const InitializeArgsPickupWeapon *>(&args);
    if (previousId == Type::PickupWeapon) {
        return false;
    }
    if (pickupArgs->m_target.expired() && m_player->m_weapon->UnkSlot5() == 0) {
        return false;
    }
    return true;
}

void PickupWeapon::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsPickupWeapon *pickupArgs =
        dynamic_cast<const InitializeArgsPickupWeapon *>(&args);
    if (pickupArgs->m_target.expired()) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_CAST_WEAPON, 0.0f);
        m_player->m_motion->SetAiming(false);
        m_state = 1;
        m_target.reset();
    } else {
        if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_PICKUP_WEAPON, 0.0f);
            m_player->m_motion->SetAiming(false);
            m_player->m_weapon->UnkSlot11();
            m_state = 0;
        } else {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_PICKUP_WEAPON, 0.0f);
            m_state = 0;
        }
        m_target = pickupArgs->m_target;
    }
    m_player->m_motionEventHandler = boost::bind(&PickupWeapon::fn_8008CCF4, this, _1);
    m_eventFired = false;
    m_player->field_0x18.Clear();
}

void PickupWeapon::Finalize(Type::Id) {
    m_player->m_motionEventHandler.Clear();
}

void PickupWeapon::Update(float) {
    if (m_eventFired) {
        switch (m_state) {
        case 0: {
            boost::shared_ptr<CharInfo> target = m_target.lock();
            if (target) {
                target->ReceiveCommand(new UseCommand(m_player->m_self));
            }
        }
            m_state = 4;
            break;
        case 1:
            m_player->m_weapon->UnkSlot11();
            m_state = 4;
            break;
        case 2:
            m_player->m_weapon->UnkSlot11();
            m_state = 3;
            break;
        }
        m_eventFired = false;
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsMotionEnd(m_player)) {
        switch (m_state) {
        case 3:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_PICKUP_WEAPON, 0.0f);
            m_state = 0;
            break;
        case 4:
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
            break;
        }
    }
}

void PickupWeapon::fn_8008CCF4(MotionEventArgs &event) {
    switch (event.eventId) {
    case 0x5000:
        m_eventFired = true;
        break;
    }
}

void PickupWeapon::PrintDebug() {}

Behavior *PickupWeapon::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new PickupWeapon(player);
}

const BehaviorDesc g_pickupWeaponBehaviorDesc = {PickupWeapon::Create, 0, 0};

} // namespace Behavior
} // namespace Player
