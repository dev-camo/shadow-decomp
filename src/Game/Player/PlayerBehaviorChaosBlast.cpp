/* Player::Behavior::ChaosBlast (class name from RTTI): the player's Chaos Blast. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Player/PlayerBehaviorChaosBlast.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/PlayerBehaviorChaosControl.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Sound/PlayerJingle.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "boost/bind.hpp"
#include <cmath>

using SonicteamUSA::System::Camera::CameraManager;

namespace {

/* The blast's radius grows from the first to the second (names inferred). */
const float s_minRadius = MetersToUnits(1.0f);
const float s_maxRadius = MetersToUnits(20.0f);

} // namespace

namespace Player {
namespace Behavior {

static const char *s_name = "ChaosBlast";

ChaosBlast::ChaosBlast(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::ChaosBlast) {}

ChaosBlast::~ChaosBlast() {}

bool ChaosBlast::CanInitialize(Type::Id, const InitializeArgs &) {
    if (!m_player->m_status.Test(PlayerStatus::NoChaosPower)) {
        return true;
    }
    m_player->m_sound->PlaySound(0x1B);
    return false;
}

void ChaosBlast::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::ChaosBlast);
    m_player->SetInvincible(true);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_CHAOS_BLAST, 0.0f);
    m_player->m_motionEventHandler = boost::bind(&ChaosBlast::OnMotionEvent, this, _1);
    m_player->m_effect->StartCameraDemo(Effect::CAMERA_DEMO_CHAOS_BLAST);
    m_player->m_velocity.Clear();
    m_mode = MODE_START;
    m_flags.Clear();
    PlayPlayerJingle(PLAYER_JINGLE_CHAOS_BLAST);
    Vibration::StartTimed(7, 3.0f, m_player->GetUserID());
    m_player->SetIgnoreCameraTranparent(m_player->GetUserID(), true);
}

void ChaosBlast::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::ChaosBlast);
    m_player->SetInvincible(false);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
    m_player->m_motionEventHandler.Clear();
    CameraManager::Instance()->StopShake(0);
    StopPlayerJingle(PLAYER_JINGLE_CHAOS_BLAST);
    m_player->SetIgnoreCameraTranparent(m_player->GetUserID(), false);
}

void ChaosBlast::OnCommand(CharCommand *command) {
    IgnoreCommandDuringChaosPower(command);
}

void ChaosBlast::Update(float dt) {
    switch (m_mode) {
    case MODE_START:
        m_player->m_effect->LaunchEffectAtDirection(&m_player->m_position, &m_player->m_velocity,
                                                    COMMON_EFFECT_CHAOS_BLAST);
        m_mode = MODE_CHARGE;
        break;
    case MODE_CHARGE:
        if (m_flags.Test(FLAG_CHARGED)) {
            m_player->m_velocity.Clear();
            m_player->m_effect->LaunchEffectAtDirection(
                &m_player->m_position, &m_player->m_velocity, COMMON_EFFECT_CHAOS_BLAST_B);
            m_player->m_status.Set(PlayerStatus::BehaviorAttack);
            m_player->m_attack->Start(Attack::KIND_CHAOS_BLAST);
            m_radius = s_minRadius;
            m_timer = 0.0f;
            CameraManager::Instance()->StartShake(-1.0f, 2.0f, 15.0f, 0);
            StageStatus::Instance()->m_gauges.Add(HeroDarkGauges::DARK, -10000);
            m_mode = MODE_BLAST;
        } else {
            m_player->m_acceleration += m_player->GetUp() * 12.5f;
        }
        break;
    case MODE_BLAST:
        m_timer += dt;
        if (m_timer >= 1.5f) {
            m_timer = 1.5f;
        }
        {
            float t = std::pow(m_timer / 1.5f, 0.75f);
            m_radius = t * (s_maxRadius - s_minRadius) + s_minRadius;
        }
        m_player->m_attack->SetRadius(m_radius);
        break;
    case MODE_END:
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsMotionEnd(m_player)) {
        m_mode = MODE_END;
    }
}

void ChaosBlast::OnMotionEvent(MotionEventArgs &event) {
    if (event.eventId == MOTION_EVENT_ATTRIBUTE) {
        m_flags.Set(FLAG_CHARGED);
    }
}

Behavior *ChaosBlast::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ChaosBlast(player);
}

void ChaosBlast::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_chaosBlastBehaviorDesc = {ChaosBlast::Create, ChaosBlast::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
