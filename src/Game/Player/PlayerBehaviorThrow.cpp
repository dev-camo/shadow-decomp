/* Player::Behavior::Throw (class name from RTTI): the player throws the object that it holds. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorThrow.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerUtility.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "Throw";

Throw::Throw(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Throw) {}

Throw::~Throw() {}

bool Throw::CanInitialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsThrow &throwArgs = dynamic_cast<const InitializeArgsThrow &>(args);
    if (throwArgs.m_object.expired() && m_player->GetHeldObject().expired()) {
        return false;
    }
    return true;
}

void Throw::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsThrow &throwArgs = dynamic_cast<const InitializeArgsThrow &>(args);
    if (!throwArgs.m_object.expired()) {
        m_player->SetHeldObject(throwArgs.m_object);
    }
    m_player->StartIgnoreInput();
    m_player->m_motion->SetMotion(PlayerMotion::STATE_THROW, 0.0f);
    m_player->m_motionEventHandler = boost::bind(&Throw::OnMotionEvent, this, _1);
    m_player->m_status.Reset(PlayerStatus::PickupFinished);
    m_mode = MODE_START;
    m_flags.Clear();
}

void Throw::Finalize(Type::Id) {
    m_player->ClearHeldObject();
    m_player->m_motionEventHandler.Clear();
    m_player->EndIgnoreInput();
}

void Throw::OnCommand(CharCommand *) {}

void Throw::Update(float) {
    switch (m_mode) {
    case MODE_START:
        if (m_flags.Test(FLAG_RELEASE_OBJECT)) {
            ThrowHeldObject(m_player);
            m_mode++;
        }
        break;
    }
    if (IsMotionEnd(m_player)) {
        ThrowHeldObject(m_player);
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle));
    }
}

void Throw::OnMotionEvent(MotionEventArgs &event) {
    switch (event.eventId) {
    case MOTION_EVENT_ATTRIBUTE:
        switch (*static_cast<const int *>(event.payload)) {
        case MOTION_ATTRIBUTE_RELEASE_OBJECT:
            m_flags.Set(FLAG_RELEASE_OBJECT);
            break;
        }
        break;
    }
}

void Throw::PrintDebug() {}

Behavior *Throw::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Throw(player);
}

void Throw::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_throwBehaviorDesc = {Throw::Create, Throw::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
