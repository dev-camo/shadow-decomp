/* Player::Behavior::Idle (class name from RTTI): idle behaviour. File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerBehaviorIdle.h"
#include "Game/CharCommand.h"
#include "Game/Player.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Idle";

/* Matching workaround: a local inline helper at inline depth 1 keeps the smart-pointer operator->
 * call in Idle::Update (USA 0x80086CAC) out of line, as in the original. The original inline helper
 * (likely on Vector3) is not yet identified. Revisit when it is identified. */
static inline bool IsNearZero(const Vector3 &v) {
    return v.x * v.x + v.y * v.y + v.z * v.z < 0.0001f;
}

Idle::Idle(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, Type::Idle) {}

Idle::~Idle() {}

void Idle::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 0x132:
        m_idleCount++;
        if (m_idleCount >= 5 && !m_player->m_status.Test(PlayerStatus::HoldObject)) {
            m_idleCount = 0;
            m_player->m_motion->SetMotionParameter(-2.0f);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        } else {
            m_player->m_motion->SetMotionParameter(-1.0f);
        }
        break;
    }
}

bool Idle::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Idle::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_abilities.Reset(PlayerAbility::StickToGround);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_abilities.Set(PlayerAbility::LightDash);
    m_player->m_abilities.Set(PlayerAbility::SpinDash);
    m_player->m_abilities.Set(PlayerAbility::Attack);
    m_player->m_abilities.Set(PlayerAbility::UseWeapon);
    m_player->m_abilities.Set(PlayerAbility::WaitTalking);
    m_player->m_motion->SetLookAtTarget(true);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_IDLE, 5.0f);
    m_idleCount = 0;
}

void Idle::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_status.Reset(PlayerStatus::StandStill);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_abilities.Reset(PlayerAbility::LightDash);
    m_player->m_abilities.Reset(PlayerAbility::SpinDash);
    m_player->m_abilities.Reset(PlayerAbility::Attack);
    m_player->m_abilities.Reset(PlayerAbility::UseWeapon);
    m_player->m_abilities.Reset(PlayerAbility::WaitTalking);
    m_player->m_motion->SetLookAtTarget(false);
}

void Idle::Update(float) {
    if (!m_player->m_status.Test(PlayerStatus::Loaded2)) {
        return;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);

    if (CanStandStill(m_player) && !m_player->m_status.Test(PlayerStatus::HasInput) &&
        IsNearZero(m_player->field_0x18) && m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_status.Set(PlayerStatus::StandStill);
    } else {
        m_player->m_status.Reset(PlayerStatus::StandStill);
    }

    if (!m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }

    if (m_player->field_0x18.LengthSquared() > 25.0f ||
        m_player->m_status.Test(PlayerStatus::HasInput)) {
        m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
    }
}

Behavior *Idle::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Idle(player);
}

void Idle::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_idleBehaviorDesc = {Idle::Create, Idle::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
