/* Player::Behavior::DarkSpin (class name from RTTI): the player spins along a path. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorDarkSpin.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/NearZero.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"

namespace Player {
namespace Behavior {

const char *DarkSpin::s_name = "DarkSpin";

namespace {

/* The speed that m_speed approaches (name inferred). */
const float s_maxSpeed = MetersToUnits(34.0f);

} // namespace

DarkSpin::DarkSpin(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::DarkSpin) {}

DarkSpin::~DarkSpin() {}

bool DarkSpin::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void DarkSpin::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsDarkSpin &darkSpinArgs = static_cast<const InitializeArgsDarkSpin &>(args);
    m_path = darkSpinArgs.m_path;
    m_path.SetRotationBlend(true);
    m_speed = m_player->m_velocity.Length();
    m_pathUp = m_player->GetUp();
    m_player->StartIgnoreInput();
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Set(PlayerStatus::NoChaosPower);
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::OnGround);
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPathUntilLeft);
#endif
    m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 0.0f);
    m_player->m_sound->PlaySound(0x1D);
    m_sound = m_player->m_sound->PlayLoopSound(0x1E, this);
    m_mode = MODE_START;
}

void DarkSpin::Finalize(Type::Id) {
    m_player->EndIgnoreInput();
    m_player->m_status.Reset(PlayerStatus::IgnoreSearchPath);
    m_player->m_status.Reset(PlayerStatus::NoChaosPower);
    m_player->m_status.Set(PlayerStatus::IgnoreSearchPathUntilLeft);
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_path.Reset();
    float zeroRad = DegreesToRadians(0.0f);
    m_player->m_rotation.x = zeroRad;
    m_player->m_rotation.z = zeroRad;
    m_sound.Stop();
    StopEffect();
}

void DarkSpin::OnCommand(CharCommand *) {}

void DarkSpin::Update(float dt) {
    switch (m_mode) {
    case MODE_START:
        StartEffect();
        m_mode = MODE_MOVE;
        break;
    case MODE_MOVE:
        if (!MoveAlongPath(dt)) {
            m_mode = MODE_END;
        }
        break;
    case MODE_END: {
        Vector3 up;
        if (m_path.IsValid()) {
            m_path.GetTransform(0, 0, &up);
        } else {
            up = m_player->GetUp();
        }
        m_player->m_sound->PlaySound(0x1F);
        m_sound.Stop();
        StopEffect();
        m_player->m_executer->ChangeBehavior(InitializeArgsJump(up));
        return;
    }
    }

    if (!m_effect.expired()) {
        if (m_player->IsHidden()) {
            m_effect.lock()->Hide();
        } else {
            m_effect.lock()->Show();
        }
    }
}

bool DarkSpin::MoveAlongPath(float dt) {
    m_speed += 0.05f * (s_maxSpeed - m_speed);
    if (m_path.IsValid() && m_path.Move(dt * m_speed)) {
        UpdateTransform(dt);
    } else {
        return false;
    }
    if (!IsNearZero(dt)) {
        m_player->m_velocity = (m_player->m_position - m_player->m_previousPosition) / dt;
    }
    return true;
}

void DarkSpin::UpdateTransform(float) {
    Vector3 pos;
    m_path.GetTransform(&pos, &m_forward, &m_pathUp);
    m_player->m_position = pos;
    m_player->m_rotation = ForwardUpToRotationZXY(m_forward, m_pathUp);
}

void DarkSpin::StartEffect() {
    if (m_effect.expired()) {
        m_effect = m_player->m_effect->LaunchEffectFollowingNode(PlayerMotion::NODE_EFFECT,
                                                                 COMMON_EFFECT_DARK_SPIN_PATH);
    }
}

void DarkSpin::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

void DarkSpin::PrintDebug() {}

Behavior *DarkSpin::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new DarkSpin(player);
}

void DarkSpin::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_darkSpinBehaviorDesc = {DarkSpin::Create, DarkSpin::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
