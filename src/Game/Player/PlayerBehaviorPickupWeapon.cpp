/* Player::Behavior::PickupWeapon (class name from RTTI): the player picks up a weapon or drops the
 * one that it has. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorPickupWeapon.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerWeaponBase.h"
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
    if (pickupArgs->m_item.expired() && m_player->m_weapon->GetKind() == Weapon::Kind::None) {
        return false;
    }
    return true;
}

void PickupWeapon::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsPickupWeapon *pickupArgs =
        dynamic_cast<const InitializeArgsPickupWeapon *>(&args);
    if (pickupArgs->m_item.expired()) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_CAST_WEAPON, 0.0f);
        m_player->m_motion->SetAiming(false);
        m_mode = MODE_CAST;
        m_item.reset();
    } else {
        if (m_player->m_status.Test(PlayerStatus::HasWeapon)) {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_PICKUP_WEAPON, 0.0f);
            m_player->m_motion->SetAiming(false);
            m_player->m_weapon->CastWeapon();
            m_mode = MODE_PICKUP;
        } else {
            m_player->m_motion->SetMotion(PlayerMotion::STATE_PICKUP_WEAPON, 0.0f);
            m_mode = MODE_PICKUP;
        }
        m_item = pickupArgs->m_item;
    }
    m_player->m_motionEventHandler = boost::bind(&PickupWeapon::OnMotionEvent, this, _1);
    m_eventFired = false;
    m_player->m_velocity.Clear();
}

void PickupWeapon::Finalize(Type::Id) {
    m_player->m_motionEventHandler.Clear();
}

void PickupWeapon::Update(float) {
    if (m_eventFired) {
        switch (m_mode) {
        case MODE_PICKUP: {
            boost::shared_ptr<CharInfo> item = m_item.lock();
            if (item) {
                item->ReceiveCommand(new UseCommand(m_player->m_self));
            }
        }
            m_mode = MODE_END;
            break;
        case MODE_CAST:
            m_player->m_weapon->CastWeapon();
            m_mode = MODE_END;
            break;
        case MODE_CHANGE_CAST:
            m_player->m_weapon->CastWeapon();
            m_mode = MODE_CHANGE_END;
            break;
        }
        m_eventFired = false;
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsMotionEnd(m_player)) {
        switch (m_mode) {
        case MODE_CHANGE_END:
            m_player->m_motion->SetMotion(PlayerMotion::STATE_PICKUP_WEAPON, 0.0f);
            m_mode = MODE_PICKUP;
            break;
        case MODE_END:
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
            break;
        }
    }
}

void PickupWeapon::OnMotionEvent(MotionEventArgs &event) {
    switch (event.eventId) {
    case MOTION_EVENT_ATTRIBUTE:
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
