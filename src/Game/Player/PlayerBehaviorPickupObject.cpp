/* Player::Behavior::PickupObject (class name from RTTI): the player picks up an object. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorPickupObject.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/Player/Player.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"
#include "Game/Common/Target.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "PickupObject";

/* The place of the player's hands when they take hold of the object, along the player's own axes
 * (name inferred). */
static const Vector3 s_grabOffset(1.68f, 3.394f, 0.117f);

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
    boost::shared_ptr<CharInfo> owner = target->GetInfo().lock();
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
    m_player->m_motionEventHandler = boost::bind(&PickupObject::OnMotionEvent, this, _1);
    boost::shared_ptr<Target> target = pickupArgs.m_target.lock();
    boost::shared_ptr<CharInfo> owner = target->GetInfo().lock();
    m_object = boost::dynamic_pointer_cast<PickupCharInfo>(owner);
    m_flags.Clear();
    m_mode = MODE_REACH;
    m_player->SetHeldObject(m_object);
}

void PickupObject::Finalize(Type::Id) {
    m_player->EndIgnoreInput();
    m_player->m_motionEventHandler.Clear();
    m_object.reset();
    if (!m_flags.Test(FLAG_PICKED_UP)) {
        m_player->ClearHeldObject();
    }
}

void PickupObject::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case CharCommand::TYPE_READY:
        m_flags.Set(FLAG_PICKED_UP);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_CANCEL:
        m_flags.Set(FLAG_CANCELLED);
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void PickupObject::Update(float) {
    if (m_object.expired()) {
        m_flags.Set(FLAG_FINISHED);
    } else {
        boost::shared_ptr<CharInfo> object(m_object.lock());
        switch (m_mode) {
        case MODE_REACH:
            if (m_flags.Test(FLAG_GRAB)) {
                object->ReceiveCommand(new PickupCommand(
                    m_player->m_self,
                    m_player->m_position + m_player->TransformDirection(s_grabOffset),
                    m_player->m_worldUp, 0.4f));
                m_player->m_sound->PlaySound(0x16);
                m_mode++;
            }
            break;
        case MODE_WAIT_READY:
            if (m_flags.Test(FLAG_PICKED_UP)) {
                Vibration::Start(6, m_player->GetUserID());
                m_mode++;
            }
            break;
        }
        if (IsMotionEnd(m_player)) {
            m_player->m_status.Set(PlayerStatus::PickupFinished);
            m_flags.Set(FLAG_FINISHED);
        }
    }
    if (m_flags.Test(FLAG_CANCELLED) || m_flags.Test(FLAG_FINISHED)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
    }
}

void PickupObject::OnMotionEvent(MotionEventArgs &event) {
    switch (event.eventId) {
    case MOTION_EVENT_ATTRIBUTE:
        switch (*static_cast<const int *>(event.payload)) {
        case MOTION_ATTRIBUTE_ACTION:
            m_flags.Set(FLAG_GRAB);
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
