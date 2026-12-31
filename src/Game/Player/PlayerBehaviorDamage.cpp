/* Player::Behavior::Damage (class name from RTTI): the player is hit and flies back. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorDamage.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Player/SoundBase.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Damage";

/* The speed with which the player flies back in a super flight (name inferred). */
static const float s_superFlightKnockbackSpeed = MetersToUnits(70.0f);

Damage::Damage(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::Damage) {}

Damage::~Damage() {}

void Damage::OnCommand(CharCommand *) {}

bool Damage::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Damage::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsDamage &damageArgs = dynamic_cast<const InitializeArgsDamage &>(args);
    m_player->DropHeldObject();
    m_player->m_status.Set(PlayerStatus::Damage);
    m_player->m_status.Set(PlayerStatus::NoTarget);
    m_player->m_charaColli->Disable();

    if (!IsNearZero(damageArgs.m_direction)) {
        TurnToDirection(m_player, -damageArgs.m_direction, 1.0f);
    }

    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_SUPER_DAMAGE, 5.0f);
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->m_velocity = m_player->GetForward() * -s_superFlightKnockbackSpeed;
    } else {
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_player->m_motion->SetMotion(PlayerMotion::STATE_DAMAGE, 5.0f);
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->m_velocity = m_player->GetUp() * 100.0f - m_player->GetForward() * 100.0f;
        ScatterRings(m_player, 10);
    }

    m_player->m_sound->PlaySound(0xF);
    Vibration::Start(4, m_player->GetUserID());
    m_mode = MODE_START;
    m_step = 0;
    m_timer = 0.0f;
}

void Damage::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Damage);
    m_player->m_status.Reset(PlayerStatus::NoTarget);
    m_player->SetInvincibleTime(2.0f);
}

void Damage::Update(float dt) {
    m_timer += dt;
    switch (m_mode) {
    case MODE_START:
        m_mode = MODE_KNOCKED_BACK;
        m_step = 0;
        break;
    case MODE_KNOCKED_BACK:
        if (!m_player->m_status.Test(PlayerStatus::SuperFlight) &&
            !m_player->m_status.Test(PlayerStatus::OnGround) && m_timer >= 1.5f) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        } else if (IsMotionEnd(m_player)) {
            m_mode = MODE_RECOVER;
            m_step = 0;
        }
        break;
    case MODE_RECOVER:
        UpdateRecovery(dt);
        break;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
}

void Damage::UpdateRecovery(float) {
    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Super));
    } else {
        m_player->SetInvincibleTime(2.0f);
        switch (m_step) {
        case 0: {
            m_player->m_status.Reset(PlayerStatus::OnGround);
            m_player->m_velocity += m_player->m_up * 130.0f;
            Vector3 rideVelocity(m_player->GetRideVelocity());
            if (Dot(rideVelocity, m_player->m_velocity) >= 0.0f) {
                m_player->m_velocity += rideVelocity;
            }
            m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 15.0f);
            m_step++;
            break;
        }
        case 1:
            if (IsPlayerFalling(m_player) || m_player->m_status.Test(PlayerStatus::OnGround)) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
                m_step++;
            }
            break;
        }
    }
}

Behavior *Damage::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Damage(player);
}

void Damage::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_damageBehaviorDesc = {Damage::Create, Damage::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
