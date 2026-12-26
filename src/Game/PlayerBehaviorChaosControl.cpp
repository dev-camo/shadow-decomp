/* Player::Behavior::ChaosControl (class name from RTTI): Chaos Control behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorChaosControl.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/fn_801D3838.h"
#include "Game/CharCommand.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/GameState.h"
#include "Game/StageStatus.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"

namespace {

/* The speed that m_speed approaches (name inferred). */
const float s_maxSpeed = MetersToUnits(90.0f);

} // namespace

extern "C" void fn_8007C810(CharCommand *command) {
    switch (command->m_type) {
    case 0x2:
    case 0x3:
    case 0x4:
    case 0x5:
    case 0x6:
    case 0x101:
    case 0x10B:
    case 0x10D:
    case 0x111:
    case 0x112:
    case 0x121:
    case 0x122:
    case 0x129:
    case 0x12A:
    case 0x12B:
    case 0x12C:
    case 0x12E:
    case 0x131:
    case 0x134:
        command->SetReceived();
        break;
    }
}

namespace Player {
namespace Behavior {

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
            m_flags.Set(3);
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
    m_player->m_motionEventHandler = boost::bind(&ChaosControl::fn_8007BA24, this, _1);
    m_player->field_0x18.Clear();
    m_speed = 0.0f;
    m_timer = 0.0f;
    if (m_flags.Test(3)) {
        m_state = 4;
        fn_801D3888(2);
    } else {
        m_path.SetRotationBlend(true);
        m_state = 0;
        fn_801D3888(1);
    }
    m_player->m_effect->StartCameraDemo(Effect::CAMERA_DEMO_CHAOS_CONTROL);
    m_player->SetIgnoreCameraTranparent(m_player->field_0x54, true);
}

void ChaosControl::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::KeepRotation);
    m_player->m_status.Reset(PlayerStatus::ChaosControl);
    m_player->SetInvincible(false);
    g_gameState.currentStage.SetChaosControlActive(false);
    m_player->m_motionEventHandler.Clear();
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
    fn_8034DB60(m_effect);
    if (m_flags.Test(3)) {
        m_player->m_effect->StartSlow();
    } else {
        m_player->m_effect->StopChaosControl();
    }
    m_player->SetIgnoreCameraTranparent(m_player->field_0x54, false);
}

void ChaosControl::OnCommand(CharCommand *command) {
    fn_8007C810(command);
    if ((command->m_flags & CharCommand::FLAG_RECEIVED) == 0) {
        switch (command->m_type) {
        case 0x106:
            m_flags.Set(1);
            command->SetReceived();
            break;
        }
    }
}

void ChaosControl::Update(float dt) {
    if (!m_flags.Test(3) && m_path.GetKind() != Path::KIND_CHAOS_CONTROL) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        return;
    }
    StageStatus *stageStatus = StageStatus::Instance();
    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        if (m_flags.Test(2)) {
            m_player->m_status.Set(PlayerStatus::BehaviorAttack);
            m_player->m_attack->Start(Attack::KIND_CHAOS_CONTROL);
            m_player->m_effect->StartChaosControl();
            m_effect = fn_8034DEE4(8, m_player->field_0x54);
            m_state = 2;
        }
        break;
    case 2: {
        m_timer += dt;
        int drain = static_cast<int>(dt * stageStatus->m_gauges.GetMax() / 4.5f);
        if (drain <= 0) {
            drain = 1;
        }
        stageStatus->m_gauges.Add(HeroDarkGauges::HERO, -drain);
        if (stageStatus->m_gauges.m_states[HeroDarkGauges::HERO].value <= 0.0f) {
            m_flags.Set(1);
        }
        m_speed += 0.03f * (s_maxSpeed - m_speed);
        if (!m_path.IsValid() || !m_path.Move(dt * m_speed)) {
            m_state = 3;
        }
        break;
    }
    case 3:
        m_player->m_sound->PlaySound(0x1C);
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        fn_8034DB60(m_effect);
        break;
    case 4:
        /* Matching workaround: calls m_player.operator->() explicitly instead of m_player.get() so
         * the out-of-line boost::shared_ptr<PlayerBase>::operator->() call before PlayerBase::GetUp
         * matches USA (GUPE8P) 0x8007BCE4 (.get() inlines to lwz). Revisit if PlayerBase::GetUp
         * becomes a member function on PlayerBase. */
        m_player->field_0x24 += m_player->GetUp() * 12.5f;
        if (m_flags.Test(2)) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
            return;
        }
        break;
    }
    if (m_flags.Test(3)) {
        m_player->UpdatePosition();
        MoveWithCollision(m_player, 0);
        return;
    }
    if (m_player->m_touchFlags.Test(PlayerTouch::ChaosControlCancelOn)) {
        m_flags.Reset(0);
    }
    if (m_player->m_touchFlags.Test(PlayerTouch::ChaosControlCancelOff)) {
        m_flags.Set(0);
    }
    if (m_player->m_touchFlags.Test(PlayerTouch::ChaosControlStop)) {
        m_state = 3;
    } else if (m_flags.Test(1)) {
        if (m_flags.Test(0) || m_timer <= 2.0f) {
            m_flags.Reset(1);
        } else {
            m_state = 3;
        }
    }
    fn_8007B9AC(dt);
    if (!fn_8000A950(dt)) {
        m_player->field_0x18 = (m_player->m_position - m_player->m_previousPosition) * (1.0f / dt);
    }
    AlignToNormal(m_player, m_player->m_up);
}

void ChaosControl::fn_8007BA24(MotionEventArgs &event) {
    if (event.eventId == 0x5000) {
        m_flags.Set(2);
    }
}

void ChaosControl::fn_8007B9AC(float) {
    Vector3 pos;
    Vector3 forward;
    Vector3 up;
    m_path.GetTransform(&pos, &forward, &up);
    m_player->m_position = pos;
    m_player->m_rotation = fn_8040F364(forward, up);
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
