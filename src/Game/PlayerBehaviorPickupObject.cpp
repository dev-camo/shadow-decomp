/* Player::Behavior::PickupObject (class name from RTTI): player object-pickup behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorPickupObject.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/PickupCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/Target.h"
#include "Game/fn_80169BB0.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "PickupObject";

/* Grab offset in player local space passed to PickupCommand (USA (GUPE8P) .bss 0x805767B0). */
static Vector3 s_grabOffset(1.68f, 3.394f, 0.117f);

PickupObject::PickupObject(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::PickupObject) {}

PickupObject::~PickupObject() {}

bool PickupObject::CanInitialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsPickupObject &pickupArgs =
        dynamic_cast<const InitializeArgsPickupObject &>(args);
    if (pickupArgs.m_target.expired()) {
        return false;
    }
    boost::shared_ptr<Target> target = pickupArgs.m_target.lock();
    boost::shared_ptr<CharInfo> owner = target->m_info.lock();
    boost::shared_ptr<PickupCharInfo> pickup = boost::dynamic_pointer_cast<PickupCharInfo>(owner);
    if (!pickup) {
        return false;
    }
    return true;
}

void PickupObject::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsPickupObject &pickupArgs =
        dynamic_cast<const InitializeArgsPickupObject &>(args);
    m_player->StartIgnoreInput();
    m_player->m_motion->SetMotion(PlayerMotion::STATE_PICKUP_OBJECT, 5.0f);
    m_player->m_motionEventHandler = boost::bind(&PickupObject::fn_8008BEE4, this, _1);
    boost::shared_ptr<Target> target = pickupArgs.m_target.lock();
    boost::shared_ptr<CharInfo> owner = target->m_info.lock();
    m_target = boost::dynamic_pointer_cast<PickupCharInfo>(owner);
    m_flags.Clear();
    m_state = 0;
    m_player->SetHeldObject(m_target);
}

void PickupObject::Finalize(Type::Id) {
    m_player->EndIgnoreInput();
    m_player->m_motionEventHandler.Clear();
    m_target.reset();
    if (!m_flags.Test(1)) {
        m_player->ClearHeldObject();
    }
}

void PickupObject::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 0xE:
        m_flags.Set(1);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0xF:
        m_flags.Set(2);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void PickupObject::Update(float) {
    if (m_target.expired()) {
        m_flags.Set(3);
    } else {
        boost::shared_ptr<CharInfo> target(m_target.lock());
        switch (m_state) {
        case 0:
            if (m_flags.Test(0)) {
                target->ReceiveCommand(new PickupCommand(
                    m_player->m_self,
                    m_player->m_position + m_player->TransformDirection(s_grabOffset), 0.4f,
                    m_player->m_worldUp));
                m_player->m_sound->PlaySound(0x16);
                m_state++;
            }
            break;
        case 1:
            if (m_flags.Test(1)) {
                fn_8034DF48(6, m_player->field_0x54);
                m_state++;
            }
            break;
        }
        if (IsMotionEnd(m_player)) {
            m_player->m_status.Set(PlayerStatus::PickupFinished);
            m_flags.Set(3);
        }
    }
    if (m_flags.Test(2) || m_flags.Test(3)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
    }
}

void PickupObject::fn_8008BEE4(MotionEventArgs &event) {
    switch (event.eventId) {
    case 0x5000:
        switch (*static_cast<const int *>(event.payload)) {
        case 1:
            m_flags.Set(0);
            break;
        }
        break;
    }
}

void PickupObject::PrintDebug() {}

Behavior *PickupObject::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new PickupObject(player);
}

const BehaviorDesc g_pickupObjectBehaviorDesc = {PickupObject::Create, 0, 0};

} // namespace Behavior
} // namespace Player
