/* Player::Behavior::ChaosControl (class name from RTTI): the player's Chaos Control. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Player/PlayerBehaviorChaosControl.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Player/PlayerCharaColli.h"
#include "Game/Sound/PlayerJingle.h"
#include "Game/Common/CharCommand.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerAttack.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerMotion.h"
#include "Game/Player/SoundBase.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/NearZero.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"

namespace {

/* The speed that m_speed approaches (name inferred). */
const float s_maxSpeed = MetersToUnits(90.0f);

} // namespace

namespace Player {
namespace Behavior {

void IgnoreCommandDuringChaosPower(CharCommand *command) {
    switch (command->m_type) {
    case CharCommand::TYPE_SET_POSITION:
    case CharCommand::TYPE_SET_ANGLE:
    case CharCommand::TYPE_CLR_VELOCITY:
    case CharCommand::TYPE_SET_VELOCITY:
    case CharCommand::TYPE_ACCELERATE:
    case PlayerCommand::TYPE_CANCEL_BEHAVIOR:
    case PlayerCommand::TYPE_HOMING_JUMP:
    case PlayerCommand::TYPE_GRIND:
    case PlayerCommand::TYPE_TOUCH_LINE:
    case PlayerCommand::TYPE_TOUCH_HANG:
    case PlayerCommand::TYPE_LAUNCH:
    case PlayerCommand::TYPE_STREAM:
    case PlayerCommand::TYPE_PRESS_GROUND:
    case PlayerCommand::TYPE_ACTING_ACCELERATE:
    case PlayerCommand::TYPE_ELECTRIC_CIRCUIT:
    case PlayerCommand::TYPE_SET_MOTION:
    case PlayerCommand::TYPE_SET_EXTERNAL_MOTION:
    case PlayerCommand::TYPE_START_EXTERNAL_CONTROL:
    case PlayerCommand::TYPE_END_EXTERNAL_CONTROL:
        command->SetReceived();
        break;
    }
}

static const char *s_name = "ChaosControl";

ChaosControl::ChaosControl(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::ChaosControl) {}

ChaosControl::~ChaosControl() {}

bool ChaosControl::CanInitialize(Type::Id previousId, const InitializeArgs &) {
    if (previousId == Type::ChaosControl || m_player->m_status.Test(PlayerStatus::Slow)) {
        return false;
    }
    if (!m_player->m_status.Test(PlayerStatus::NoChaosPower)) {
        m_flags.Clear();
        if (g_gameState.currentStage.chaosControlSlowsTime) {
            m_flags.Set(FLAG_SLOW_TIME);
            return true;
        }
        if (m_path.SearchChaosControlPath(m_player)) {
            Vector3 pos;
            m_path.GetTransform(&pos, 0, 0);
            if (CanStartChaosControl(pos)) {
                return true;
            }
        }
    }
    m_player->m_sound->PlaySound(0x1B);
    return false;
}

void ChaosControl::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::OnGround);
    m_player->m_status.Set(PlayerStatus::ChaosControl);
    m_player->SetInvincible(true);
    g_gameState.currentStage.SetChaosControlActive(true);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_CHAOS_CONTROL, 0.0f);
    m_player->m_motionEventHandler = boost::bind(&ChaosControl::OnMotionEvent, this, _1);
    m_player->m_velocity.Clear();
    m_speed = 0.0f;
    m_time = 0.0f;
    if (m_flags.Test(FLAG_SLOW_TIME)) {
        m_mode = MODE_SLOW_TIME;
        PlayPlayerJingle(PLAYER_JINGLE_CHAOS_CONTROL_SLOW);
    } else {
        m_path.SetRotationBlend(true);
        m_mode = MODE_START;
        PlayPlayerJingle(PLAYER_JINGLE_CHAOS_CONTROL);
    }
    m_player->m_effect->StartCameraDemo(Effect::CAMERA_DEMO_CHAOS_CONTROL);
    m_player->SetIgnoreCameraTranparent(m_player->GetUserID(), true);
}

void ChaosControl::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::ChaosControl);
    m_player->SetInvincible(false);
    g_gameState.currentStage.SetChaosControlActive(false);
    m_player->m_motionEventHandler.Clear();
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
    Vibration::Stop(m_vibration);
    if (m_flags.Test(FLAG_SLOW_TIME)) {
        m_player->m_effect->StartSlow();
    } else {
        m_player->m_effect->StopChaosControl();
    }
    m_player->SetIgnoreCameraTranparent(m_player->GetUserID(), false);
}

void ChaosControl::OnCommand(CharCommand *command) {
    IgnoreCommandDuringChaosPower(command);
    if ((command->m_flags & CharCommand::FLAG_RECEIVED) == 0) {
        switch (command->m_type) {
        case PlayerCommand::TYPE_START_ACTION:
            m_flags.Set(FLAG_CANCEL);
            command->SetReceived();
            break;
        }
    }
}

void ChaosControl::Update(float dt) {
    if (!m_flags.Test(FLAG_SLOW_TIME) && m_path.GetKind() != Path::KIND_CHAOS_CONTROL) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    StageStatus *stageStatus = StageStatus::Instance();
    switch (m_mode) {
    case MODE_START:
        m_mode = MODE_CHARGE;
        break;
    case MODE_CHARGE:
        if (m_flags.Test(FLAG_CHARGED)) {
            m_player->m_status.Set(PlayerStatus::BehaviorAttack);
            m_player->m_attack->Start(Attack::KIND_CHAOS_CONTROL);
            m_player->m_effect->StartChaosControl();
            m_vibration = Vibration::StartLoop(8, m_player->GetUserID());
            m_mode = MODE_MOVE;
        }
        break;
    case MODE_MOVE: {
        m_time += dt;
        int drain = static_cast<int>(dt * stageStatus->m_gauges.GetMax() / 4.5f);
        if (drain <= 0) {
            drain = 1;
        }
        stageStatus->m_gauges.Add(HeroDarkGauges::HERO, -drain);
        if (stageStatus->m_gauges.m_states[HeroDarkGauges::HERO].value <= 0.0f) {
            m_flags.Set(FLAG_CANCEL);
        }
        m_speed += 0.03f * (s_maxSpeed - m_speed);
        if (!m_path.IsValid() || !m_path.Move(dt * m_speed)) {
            m_mode = MODE_END;
        }
        break;
    }
    case MODE_END:
        m_player->m_sound->PlaySound(0x1C);
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        Vibration::Stop(m_vibration);
        break;
    case MODE_SLOW_TIME:
        m_player->m_acceleration += m_player->GetUp() * 12.5f;
        if (m_flags.Test(FLAG_CHARGED)) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        break;
    }
    if (m_flags.Test(FLAG_SLOW_TIME)) {
        m_player->UpdatePosition();
        MoveWithCollision(m_player, 0);
        return;
    }
    if (m_player->m_touchFlags.Test(PlayerTouch::ChaosControlCancelOn)) {
        m_flags.Reset(FLAG_NO_CANCEL);
    }
    if (m_player->m_touchFlags.Test(PlayerTouch::ChaosControlCancelOff)) {
        m_flags.Set(FLAG_NO_CANCEL);
    }
    if (m_player->m_touchFlags.Test(PlayerTouch::ChaosControlStop)) {
        m_mode = MODE_END;
    } else if (m_flags.Test(FLAG_CANCEL)) {
        if (m_flags.Test(FLAG_NO_CANCEL) || m_time <= 2.0f) {
            m_flags.Reset(FLAG_CANCEL);
        } else {
            m_mode = MODE_END;
        }
    }
    UpdateTransform(dt);
    if (!IsNearZero(dt)) {
        m_player->m_velocity = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
    AlignToNormal(m_player, m_player->m_up);
}

void ChaosControl::OnMotionEvent(MotionEventArgs &event) {
    if (event.eventId == MOTION_EVENT_ATTRIBUTE) {
        m_flags.Set(FLAG_CHARGED);
    }
}

void ChaosControl::UpdateTransform(float) {
    Vector3 pos;
    Vector3 forward;
    Vector3 up;
    m_path.GetTransform(&pos, &forward, &up);
    m_player->m_position = pos;
    m_player->m_rotation = ForwardUpToRotationZXY(forward, up);
}

void ChaosControl::PrintDebug() {}

Behavior *ChaosControl::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new ChaosControl(player);
}

void ChaosControl::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_chaosControlBehaviorDesc = {ChaosControl::Create,
                                                 ChaosControl::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
