/* Player::Behavior::ElectricCircuit (class name from RTTI): the player travels through an electric
 * circuit. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Player/PlayerBehaviorElectricCircuit.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"

namespace {

/* The speed that m_speed approaches, and the player's speed when it leaves the circuit (names
 * inferred). */
const float s_maxSpeed = MetersToUnits(80.0f);
const float s_exitSpeed = MetersToUnits(25.0f);

} // namespace

namespace Player {
namespace Behavior {

const char *ElectricCircuit::s_name = "ElectricCircuit";

ElectricCircuit::ElectricCircuit(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::ElectricCircuit) {}

ElectricCircuit::~ElectricCircuit() {}

bool ElectricCircuit::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void ElectricCircuit::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsElectricCircuit &ecArgs =
        static_cast<const InitializeArgsElectricCircuit &>(args);
    m_player->DropHeldObject();
    m_path = ecArgs.m_path;
    m_path.SetRotationBlend(ecArgs.m_blendRotation);
    m_speed = m_player->m_velocity.Length();
    m_pathUp = m_player->GetUp();
    m_player->m_status.Set(PlayerStatus::ElectricCircuit);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Set(PlayerStatus::NoChaosPower);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_JUMP_DASH, 0.0f);
    m_player->m_effect->StartElectric();
    Vibration::Start(1, Vibration::PAD_ALL);
    m_mode = MODE_START;
}

void ElectricCircuit::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::ElectricCircuit);
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Reset(PlayerStatus::NoChaosPower);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_path.Reset();
    float zeroRad = DegreesToRadians(0.0f);
    m_player->m_rotation.x = zeroRad;
    m_player->m_rotation.z = zeroRad;
    m_player->m_effect->StopElectric();
    Vibration::Start(5, Vibration::PAD_ALL);
}

void ElectricCircuit::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case CharCommand::TYPE_DAMAGE:
        if (!m_player->m_status.Test(PlayerStatus::Invincible) &&
            !m_player->m_status.Test(PlayerStatus::InvincibleForTime)) {
            if (m_player->IsDamageFatal()) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Dead));
            } else {
                ScatterRings(m_player, 10);
                m_player->SetInvincibleTime(2.0f);
            }
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
}

void ElectricCircuit::Update(float dt) {
    switch (m_mode) {
    case MODE_START:
        m_mode = MODE_MOVE;
        AudioManager::Instance()->Play(SE_Z2047_DASH, 0, 0);
        break;
    case MODE_MOVE:
        if (!MoveAlongPath(dt)) {
            m_mode = MODE_END;
        } else {
            AudioManager::Instance()->Play(SE_Z2048_LIGHTSPEED_LP, 0, this, SE_OPTION_RENEW, 0, 5);
        }
        break;
    case MODE_END: {
        Vector3 dir;
        dir = m_player->m_velocity.Normalized();
        m_player->m_executer->ChangeBehavior(InitializeArgsJump(dir));
        float speed = m_player->m_velocity.Length();
        if (speed != 0.0f) {
            m_player->m_velocity *= s_exitSpeed / speed;
        }
        break;
    }
    }
}

bool ElectricCircuit::MoveAlongPath(float dt) {
    m_speed += 0.05f * (s_maxSpeed - m_speed);
    if (m_path.IsValid() && m_path.Move(dt * m_speed)) {
        UpdateTransform(dt);
    } else {
        return false;
    }
    if (!IsNearZero(dt)) {
        m_player->m_velocity = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
    return true;
}

void ElectricCircuit::UpdateTransform(float) {
    Vector3 pos;
    m_path.GetTransform(&pos, &m_forward, &m_pathUp);
    m_player->m_position = pos;
    m_player->m_rotation = ForwardUpToRotationZXY(m_forward, m_pathUp);
}

void ElectricCircuit::PrintDebug() {}

Behavior *ElectricCircuit::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ElectricCircuit(player);
}

void ElectricCircuit::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_electricCircuitBehaviorDesc = {ElectricCircuit::Create,
                                                    ElectricCircuit::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
