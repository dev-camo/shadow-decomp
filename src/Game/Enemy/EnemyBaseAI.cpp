/* EnemyBaseAI, its states, target information and turn control. The AI and state class names come
 * from RTTI except for one placeholder. The original file name is unknown. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/EnemyBaseAI.h"
#include "Game/Math/AdjustAngle.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Camera/CameraUtility.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/GameState/ScreenMode.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyMoveFunc.h"
#include "Game/Enemy/EnemyParamCommon.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Enemy/EnemyVacuumObject.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Random.h"
#include "Game/Sound/SoundId.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "rw/rwcore.h"
#include <cmath>

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraView;
using SonicteamUSA::System::Camera::ProjectPosition;
namespace ScreenType = SonicteamUSA::System::Camera::ScreenType;

EnemyAIState_EnemyBaseAI_None::EnemyAIState_EnemyBaseAI_None() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_None::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Idle::EnemyAIState_EnemyBaseAI_Idle() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Idle::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_CaptureWait::EnemyAIState_EnemyBaseAI_CaptureWait() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_CaptureWait::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_WarpWait::EnemyAIState_EnemyBaseAI_WarpWait() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_WarpWait::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Wait::EnemyAIState_EnemyBaseAI_Wait() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Wait::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Guard::EnemyAIState_EnemyBaseAI_Guard() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Guard::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Caution::EnemyAIState_EnemyBaseAI_Caution() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Caution::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_GoHome::EnemyAIState_EnemyBaseAI_GoHome() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_GoHome::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_WaitFinishDamaged::EnemyAIState_EnemyBaseAI_WaitFinishDamaged()
    : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_WaitFinishDamaged::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_WaitFinishFalling::EnemyAIState_EnemyBaseAI_WaitFinishFalling()
    : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_WaitFinishFalling::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Dead::EnemyAIState_EnemyBaseAI_Dead() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Dead::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Recover::EnemyAIState_EnemyBaseAI_Recover() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Recover::SetOwner(EnemyBaseAI *ai) {
    if (ai) {
        m_ai = ai;
    }
}

void EnemyAIStateMachine::Lock() {
    m_locked = 1;
}

void EnemyAIStateMachine::Unlock() {
    m_locked = 0;
}

void EnemyAIStateMachine::ChangeState(TEnemyAIState *state) {
    if (m_locked == 0) {
        if (m_current) {
            m_current->SetOwner(m_ai);
            m_current->Exit();
        }
        if (state) {
            m_previous = m_current;
            m_current = state;
            m_current->SetOwner(m_ai);
            m_current->Enter();
        }
    }
}

void EnemyAIStateMachine::ReturnToPreviousState() {
    ChangeState(m_previous);
}

bool EnemyAIStateMachine::IsState(const TEnemyAIState *state) const {
    if (m_current && state && m_current == state) {
        return true;
    }
    return false;
}

EnemyAIStateMachine::EnemyAIStateMachine() : m_ai(0), m_current(0), m_previous(0) {
    //! @bug The original tests m_locked before clearing it in Initialize (USA (GUPE8P)
    //! 0x8019F188). A nonzero byte prevents the initial transition to the None state.
    //! Allow that transition in portable builds.
#ifndef SHADOW_MATCHING
    m_locked = 0;
#endif
}

EnemyTargetInfo::EnemyTargetInfo() : m_isUpdated(false) {}

void EnemyTargetInfo::Update() {
    m_isUpdated = true;
    m_direction = m_ai->GetTargetPosition() - m_enemy->GetPosition();
    Vector3 offset(m_direction);
    offset.y = 0.0f;
    m_distanceXZ = offset.Length();
    if (m_distanceXZ > 0.1f) {
        m_angleFromBack = m_enemy->GetYawDifference(m_direction);
        offset = -m_direction;
        m_yawError = m_enemy->GetYawDifference(offset);
        m_yaw = std::atan2(-m_direction.x, -m_direction.z);
    } else {
        m_angleFromBack = 0.0f;
        m_yawError = g_pi;
        m_yaw = m_enemy->GetRotation().y;
    }
}

float EnemyTargetInfo::GetDistanceXZ() {
    if (!m_isUpdated) {
        Update();
    }
    return m_distanceXZ;
}

float EnemyTargetInfo::GetYaw() {
    if (!m_isUpdated) {
        Update();
    }
    return m_yaw;
}

float EnemyTargetInfo::GetYawError() {
    if (!m_isUpdated) {
        Update();
    }
    return m_yawError;
}

const Vector3 &EnemyTargetInfo::GetDirection() {
    if (!m_isUpdated) {
        Update();
    }
    return m_direction;
}

bool EnemyTurnControl::TurnYawToDirection(const Vector3 &direction) {
    float yaw = std::atan2(-direction.x, -direction.z);
    float limit = m_turnSpeed * m_ai->GetDeltaTime();
    float step = std::fabs(0.5f * NormalizeAngle(m_enemy->GetRotation().y - yaw));
    step = limit < step ? limit : step;
    float minimum = DegreesToRadians(1.0f);
    step = step > minimum ? step : minimum;
    bool done = false;
    m_enemy->GetRotation().y = AdjustAngle(yaw, m_enemy->GetRotation().y, step);
    if (std::fabs(yaw - m_enemy->GetRotation().y) < DegreesToRadians(1.0f)) {
        done = true;
    }
    return done;
}

bool EnemyTurnControl::TurnToDirection(const Vector3 &direction) {
    Angle2 angles = ForwardToAngles(direction);
    if (angles.x > DegreesToRadians(45.0f)) {
        angles.x = DegreesToRadians(45.0f);
    } else if (angles.x < DegreesToRadians(-45.0f)) {
        angles.x = DegreesToRadians(-45.0f);
    }
    float limit = m_turnSpeed * m_ai->GetDeltaTime();
    float pitchStep = std::fabs(0.5f * NormalizeAngle(m_enemy->GetRotation().x - angles.x));
    float yawStep = std::fabs(0.5f * NormalizeAngle(m_enemy->GetRotation().y - angles.y));
    pitchStep = limit < pitchStep ? limit : pitchStep;
    float minimum = DegreesToRadians(1.0f);
    pitchStep = pitchStep > minimum ? pitchStep : minimum;
    yawStep = limit < yawStep ? limit : yawStep;
    yawStep = yawStep > minimum ? yawStep : minimum;
    m_enemy->GetRotation().y = AdjustAngle(angles.y, m_enemy->GetRotation().y, yawStep);
    m_enemy->GetRotation().x = AdjustAngle(angles.x, m_enemy->GetRotation().x, pitchStep);
    m_enemy->GetRotation().z = AdjustAngle(0.0f, m_enemy->GetRotation().z, limit);
    bool pitchDone = false;
    bool yawDone = false;
    if (std::fabs(angles.y - m_enemy->GetRotation().y) < DegreesToRadians(1.0f)) {
        yawDone = true;
    }
    if (std::fabs(angles.x - m_enemy->GetRotation().x) < DegreesToRadians(1.0f)) {
        pitchDone = true;
    }
    // Both flags are combined with a bitwise AND here and in the PS2 release
    // (SLUS-21261, 0x3BE6BC).
    return pitchDone & yawDone;
}

EnemyTurnControl::EnemyTurnControl() {}

void EnemyAIStateMachine::Initialize(EnemyBaseAI *ai) {
    m_ai = ai;
    ChangeState(EnemyAIState_EnemyBaseAI_None::Instance());
    m_locked = 0;
}

void EnemyTargetInfo::Initialize(Enemy *enemy, EnemyBaseAI *ai) {
    SetEnemy(enemy);
    m_ai = ai;
}

void EnemyTurnControl::Initialize(Enemy *enemy, EnemyBaseAI *ai) {
    SetEnemy(enemy);
    m_ai = ai;
    m_turnSpeed = m_enemy->m_parameter->GetTurnSpeed();
}

EnemyBaseAI::EnemyBaseAI() {
    m_stateMachine.Initialize(this);
    m_targetInfo.Initialize(m_enemy, this);
    m_turnControl.Initialize(m_enemy, this);
    boost::shared_ptr<EnemyCharInfo> charInfo = m_enemy->GetCharInfo().lock();
    if (charInfo) {
        charInfo->SetCommandHandler(
            CharCommandHandler(boost::bind(&EnemyBaseAI::OnCommand, this, _1)));
    }
}

void EnemyBaseAI::SetupCtrl() {
    OnStart();
}

void EnemyBaseAI::PreUpdate() {
    m_targetInfo.m_isUpdated = false;
    m_timer.Update(m_deltaTime);
    if (m_enemy->m_status->IsDead()) {
        if (!m_enemy->m_status->WasDead()) {
            m_stateMachine.Unlock();
            OnDefeat();
        }
        return;
    }
    if (g_gameState.currentStage.IsStopped()) {
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Idle::Instance());
        return;
    }
    if (m_enemy->m_status->GetStatusFlags()->Test(EnemyStatFunc::BIT_GUARD_REQUESTED)) {
        m_enemy->m_status->GetStatusFlags()->Reset(EnemyStatFunc::BIT_GUARD_REQUESTED);
        OnGuard();
        return;
    }
    if (m_enemy->m_status->IsKnockedBack()) {
        m_stateMachine.Unlock();
        OnDamaged();
        return;
    }
    if (!m_enemy->m_movement->IsFlyer() && m_enemy->m_status->IsInAir()) {
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_WaitFinishFalling::Instance());
        return;
    }
}

void EnemyBaseAI::PostUpdate() {}

void EnemyBaseAI::UpdateCtrl(float dt) {
    m_deltaTime = dt;
    PreUpdate();
    if (m_stateMachine.m_current) {
        m_stateMachine.m_current->SetOwner(m_stateMachine.m_ai);
        m_stateMachine.m_current->Update();
    }
    PostUpdate();
}

/* The first switch calls slots 0x34 through 0x60 in command order. The second handles
 * common commands. Only commands still unmarked after both switches reach Execute, which
 * gets a weak pointer to the enemy's character info (USA 0x8019E4F0). */
void EnemyBaseAI::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case COMMAND_IDLE:
        OnIdle();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_START:
        OnStart();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_WAIT:
        OnWait();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_UNKNOWN_204:
        OnCommand0x204();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_CAUTION:
        OnCaution();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_ATTACK:
        OnAttack();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_UNKNOWN_207:
        OnCommand0x207();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_GUARD:
        OnGuard();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_DAMAGED:
        OnDamaged();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_DEAD:
        OnDefeat();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_UNKNOWN_20B:
        OnCommand0x20B();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case COMMAND_RECOVER:
        OnRecover();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }

    switch (command.m_type) {
    case CharCommand::TYPE_ANNOUNCE_ATTACK:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_GENERATE:
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_WarpWait::Instance());
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_BIND:
        if (g_gameState.clock.stageFrameCount - m_enemy->m_appearanceFrame < 10 &&
            !m_enemy->m_status->GetStatusFlags()->Test(EnemyStatFunc::BIT_IGNORE_BIND) &&
            !m_enemy->m_status->IsDead()) {
            m_enemy->m_status->GetStatusFlags()->Set(EnemyStatFunc::BIT_IGNORE_BIND);
            m_stateMachine.Unlock();
            m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_CaptureWait::Instance());
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_RELEASE:
        // Release sets BIT_IGNORE_BIND even without a preceding Bind. The original then
        // tests the whole word, which is always nonzero after Set (USA 0x8019E07C).
        if (m_enemy->m_status->GetStatusFlags()->Set(EnemyStatFunc::BIT_IGNORE_BIND).m_bits != 0 &&
            !m_enemy->m_status->IsDead()) {
            m_stateMachine.Unlock();
            OnWait();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case CharCommand::TYPE_RECOVER: {
        RecoverCommand &recover = static_cast<RecoverCommand &>(command);
        m_enemy->m_status->AddHp(recover.m_amount);
        Matrix34 *matrix =
            m_enemy->m_display->GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
        if (matrix) {
            LaunchEnemyEffectAtMatrix(matrix, COMMON_EFFECT_HEALSPHERE_GET);
            m_enemy->PlaySound(SE_SY47_HEALCANNON3);
        }
        if (!m_enemy->m_status->GetStatusFlags()->Test(EnemyStatFunc::BIT_RECOVERING) &&
            !recover.m_sender.expired()) {
            SetAdapter *owner = m_enemy->m_set->GetSetAdapter();
            if (owner && !owner->TestFlags(SetAdapter::FLAG_RECOVERY_SCORED)) {
                owner->SetFlags(SetAdapter::FLAG_RECOVERY_SCORED);
                boost::shared_ptr<CharInfo> sender = recover.m_sender.lock();
                m_enemy->m_status->AddRecoveryScore(sender);
            }
        }
        OnRecover();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);
        m_enemy->SetCameraTransparency(transparent.m_enable, transparent.m_cameraIndex);
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case CharCommand::TYPE_VACUUM: {
        VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);
        boost::shared_ptr<EnemyRender> model = m_enemy->m_display->GetRender();
        if (model) {
            model->ClearMotionEventCallback();
            model->GetModel()->HideSecondaryParts();
            if (GetEnemyVacuumBulletMotionId(m_enemy->GetKind()) != 0) {
                model->PlayMotion(GetEnemyVacuumBulletMotionId(m_enemy->GetKind()), 30.0f);
                model->GetMotion()->SetLoop(true);
                model->Show();
                RwFrame *frame = model->GetModel()->GetFrame();
                if (frame) {
                    RwFrameUpdateObjects(frame);
                }
            }
            CreateEnemyVacuumObject(&vacuum, model, &m_enemy->GetPosition(),
                                    &m_enemy->GetRotation(), false);
            if (boost::shared_ptr<CharInfo> owner = vacuum.GetOwner().lock()) {
                m_enemy->m_status->AddKillScore(owner);
                if (IsPlayerOrOption(owner)) {
                    m_enemy->m_status->GetStatusFlags()->Set(EnemyStatFunc::BIT_COUNT_BY_PLAYER);
                }
            }
            m_enemy->m_status->UpdateEnemyCounts(ENEMY_COUNT_DEAD);
            m_enemy->m_status->OnDeath();
            if (m_enemy->GetKind() == ENEMY_GUN_SOLDIER) {
                m_enemy->m_set->DeactivateUntilOutOfRange();
            } else {
                m_enemy->m_set->DeactivateAndKeepState();
            }
            m_enemy->m_set->RequestFinish();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }

    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        command.Execute(m_enemy->GetCharInfo());
    }
}

const Vector3 &EnemyBaseAI::GetTargetPosition() {
    boost::weak_ptr<CharInfo> target =
        PlayerManager::Instance()->GetNearestPlayer(&m_enemy->GetPosition());
    if (!target.expired()) {
        boost::shared_ptr<CharInfo> character = target.lock();
        return character->m_position;
    }
    return m_enemy->GetPosition();
}

const Angle3 &EnemyBaseAI::GetTargetRotation() {
    boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> character = target.lock();
    if (character) {
        return character->m_rotation;
    }
    return m_enemy->GetRotation();
}

float EnemyBaseAI::GetTargetYaw() {
    boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> character = target.lock();
    if (character) {
        return character->m_rotation.y;
    }
    return m_enemy->GetRotation().y;
}

/* Aim at the nearest player. With no player or a user ID of -1, use the enemy's own position.
 * Both calls to ProjectPosition use that player's view and the full screen, even in a split
 * view. The AI counts a point as off screen if x or y is outside [-1, 1] or z is positive.
 * When the enemy is off screen, shift the aim sideways by 30 units if the player is on
 * screen or 50 if both are off screen. With a horizontal separation below 1e-6f, Normalize
 * gives a zero vector and there is no shift. A positive radius adds a random horizontal
 * offset of that length.
 *
 * PlayerManager holds the player objects. The original uses the result of the cast to
 * Player::PlayerBase without testing it. */
Vector3 EnemyBaseAI::GetAimPosition(float radius) {
    boost::weak_ptr<CharInfo> target =
        PlayerManager::Instance()->GetNearestPlayer(&m_enemy->GetPosition());
    if (!target.expired()) {
        boost::shared_ptr<Player::PlayerBase> player =
            boost::dynamic_pointer_cast<Player::PlayerBase>(target.lock());
        if (player->GetUserID() != -1) {
            const CameraView &view = CameraManager::Instance()->GetView(player->GetUserID());

            Vector3 enemyScreen(ProjectPosition(view, m_enemy->GetPosition(), ScreenType::Full));
            bool enemyVisible = true;
            if (enemyScreen.x < -1.0f || enemyScreen.x > 1.0f || enemyScreen.y < -1.0f ||
                enemyScreen.y > 1.0f || enemyScreen.z > 0.0f) {
                enemyVisible = false;
            }

            Vector3 playerScreen(ProjectPosition(view, player->m_position, ScreenType::Full));
            bool playerVisible = true;
            if (playerScreen.x < -1.0f || playerScreen.x > 1.0f || playerScreen.y < -1.0f ||
                playerScreen.y > 1.0f || playerScreen.z > 0.0f) {
                playerVisible = false;
            }

            Vector3 result(player->m_position);
            if (!enemyVisible) {
                float distance;
                if (playerVisible) {
                    distance = 30.0f;
                } else {
                    distance = 50.0f;
                }
                Vector3 offset(m_enemy->GetPosition() - player->m_position);
                offset.y = 0.0f;
                offset.Normalize();
                offset *= distance;
                if (playerScreen.z > enemyScreen.z) {
                    if (playerScreen.x > enemyScreen.x) {
                        result += RotateY(offset, ToRadians(-90.0f));
                    } else {
                        result += RotateY(offset, ToRadians(90.0f));
                    }
                } else {
                    if (playerScreen.x > enemyScreen.x) {
                        result += RotateY(offset, ToRadians(90.0f));
                    } else {
                        result += RotateY(offset, ToRadians(-90.0f));
                    }
                }
            }
            if (radius > 0.0f) {
                result +=
                    RotateY(Vector3(0.0f, 0.0f, radius), RandomRange(0.0f, ToRadians(360.0f)));
            }
            return result;
        }
    }
    return m_enemy->GetPosition();
}

void EnemyBaseAI::OnIdle() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Idle::Instance());
}

void EnemyBaseAI::OnStart() {
    OnWait();
}

void EnemyBaseAI::OnWait() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EnemyBaseAI::OnCommand0x204() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EnemyBaseAI::OnCaution() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Caution::Instance());
}

void EnemyBaseAI::OnAttack() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EnemyBaseAI::OnCommand0x207() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EnemyBaseAI::OnGuard() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Guard::Instance());
}

void EnemyBaseAI::OnDamaged() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_WaitFinishDamaged::Instance());
}

void EnemyBaseAI::OnDefeat() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Dead::Instance());
}

void EnemyBaseAI::OnCommand0x20B() {}

void EnemyBaseAI::OnRecover() {
    m_stateMachine.Unlock();
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Recover::Instance());
}

void EnemyAIState_EnemyBaseAI_None::Enter() {}

void EnemyAIState_EnemyBaseAI_None::Update() {}

void EnemyAIState_EnemyBaseAI_None::Exit() {}

void EnemyAIState_EnemyBaseAI_Idle::Enter() {
    if (m_ai->m_enemy->m_status->GetCurrentMotion() !=
        m_ai->m_enemy->m_parameter->GetWaitMotion()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
    }
    m_ai->m_stateMachine.Lock();
}

void EnemyAIState_EnemyBaseAI_Idle::Update() {
    if (!g_gameState.currentStage.IsStopped()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->m_stateMachine.ReturnToPreviousState();
        return;
    }
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
    }
}

void EnemyAIState_EnemyBaseAI_Idle::Exit() {
    m_ai->m_stateMachine.Unlock();
}

void EnemyAIState_EnemyBaseAI_CaptureWait::Enter() {
    if (m_ai->m_enemy->m_status->GetCurrentMotion() !=
        m_ai->m_enemy->m_parameter->GetWaitMotion()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
    }
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(false, false);
    m_ai->m_enemy->m_status->SetTargetsEnabled(false);
    m_ai->m_enemy->m_status->SetPushOutEnabled(false);
    m_ai->m_stateMachine.Lock();
}

void EnemyAIState_EnemyBaseAI_CaptureWait::Update() {
    m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
    }
}

void EnemyAIState_EnemyBaseAI_CaptureWait::Exit() {
    m_ai->m_stateMachine.Unlock();
    m_ai->m_enemy->m_status->SetTargetsEnabled(true);
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(true, true);
    m_ai->m_enemy->m_status->SetPushOutEnabled(true);
}

void EnemyAIState_EnemyBaseAI_WarpWait::Enter() {
    if (m_ai->m_enemy->m_status->GetCurrentMotion() !=
        m_ai->m_enemy->m_parameter->GetWaitMotion()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
    }
    m_ai->m_enemy->m_display->PlayWarpEffect();
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(false, false);
    m_ai->m_enemy->m_status->SetTargetsEnabled(false);
    m_ai->m_enemy->m_status->GetStatusFlags()->Set(EnemyStatFunc::BIT_WARP_WAIT);
    m_ai->m_enemy->SetAlpha(0.0f);
    m_ai->m_timer.Set(0.5f);
    m_ai->m_stateMachine.Lock();
}

void EnemyAIState_EnemyBaseAI_WarpWait::Update() {
    if (m_ai->m_timer.IsExpired()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->OnStart();
        return;
    }
    m_ai->m_enemy->SetAlpha(0.0f);
}

void EnemyAIState_EnemyBaseAI_WarpWait::Exit() {
    m_ai->m_stateMachine.Unlock();
    m_ai->m_enemy->m_status->SetTargetsEnabled(true);
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(true, true);
    m_ai->m_enemy->m_status->GetStatusFlags()->Reset(EnemyStatFunc::BIT_WARP_WAIT);
}

void EnemyAIState_EnemyBaseAI_Caution::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), false);
    m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_EnemyBaseAI_Caution::Update() {
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->m_display->SetRootMotionScale(0.2f);
        if (m_ai->m_enemy->TurnToDesiredYaw() || m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetCautionMotion(),
                                               false);
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->IsSequenceFinished() || m_ai->m_timer.IsExpired()) {
            m_ai->OnAttack();
            return;
        }
        break;
    }
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
    }
}

void EnemyAIState_EnemyBaseAI_Caution::Exit() {}

void EnemyAIState_EnemyBaseAI_Guard::Enter() {
    if (m_ai->m_enemy->m_status->GetCurrentMotion() !=
        m_ai->m_enemy->m_parameter->GetGuardMotion()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetGuardMotion(), true);
    }
    m_ai->m_timer.Set(1.0f);
}

void EnemyAIState_EnemyBaseAI_Guard::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (m_ai->m_enemy->m_status->IsSequenceFinished() || m_ai->m_timer.IsExpired()) {
        m_ai->OnWait();
    }
}

void EnemyAIState_EnemyBaseAI_Guard::Exit() {}

void EnemyAIState_EnemyBaseAI_Wait::Enter() {
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
    Vector3 offset(m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition());
    offset.y = 0.0f;
    if (m_ai->m_enemy->GetHorizontalDistance(m_ai->m_enemy->GetDestination()) < 10.0f &&
        std::fabs(m_ai->m_enemy->GetYawDifference(offset)) < DegreesToRadians(1.0f)) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), false);
        m_ai->m_step = 1;
    } else {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), false);
        m_ai->m_step = 0;
    }
}

void EnemyAIState_EnemyBaseAI_Wait::Update() {
    if (m_ai->m_enemy->CheckNearestPlayer()) {
        m_ai->OnCaution();
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->MoveToDestination()) {
            m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
            m_ai->m_step++;
        }
        break;
    case 1:
        m_ai->m_enemy->m_display->SetRootMotionScale(0.2f);
        if (m_ai->m_enemy->TurnToDesiredYaw()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), false);
            m_ai->m_step++;
        }
        break;
    case 2:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), false);
        }
        break;
    }
}

void EnemyAIState_EnemyBaseAI_Wait::Exit() {}

/* Matching workaround: stands in for a function that the linker removed; the class has the evidence
 * (EnemyBaseAI.h). Known is its place and that it called GoHome's accessor. That it was the state's
 * Update is inferred: the calls of accessors in the functions of the other states are all in an
 * Update. What else it did is not known. */
void UnkEnemyAIState_8019BC58::Update() {
    m_ai->m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
}

void EnemyAIState_EnemyBaseAI_GoHome::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

void EnemyAIState_EnemyBaseAI_GoHome::Update() {
    if (m_ai->m_enemy->MoveToDestination()) {
        m_ai->OnWait();
        return;
    }
}

void EnemyAIState_EnemyBaseAI_GoHome::Exit() {}

void EnemyAIState_EnemyBaseAI_WaitFinishDamaged::Enter() {
    m_ai->m_stateMachine.Lock();
    m_ai->m_enemy->m_status->GetStatusFlags()->Set(EnemyStatFunc::BIT_WAIT_FINISH_DAMAGED);
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetDamageMotion(), true);
}

void EnemyAIState_EnemyBaseAI_WaitFinishDamaged::Update() {
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->OnWait();
        return;
    }
}

void EnemyAIState_EnemyBaseAI_WaitFinishDamaged::Exit() {
    m_ai->m_enemy->m_status->GetStatusFlags()->Reset(EnemyStatFunc::BIT_WAIT_FINISH_DAMAGED);
    m_ai->m_stateMachine.Unlock();
}

void EnemyAIState_EnemyBaseAI_WaitFinishFalling::Enter() {
    m_ai->m_stateMachine.Lock();
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetFallMotion(), true);
}

void EnemyAIState_EnemyBaseAI_WaitFinishFalling::Update() {
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->m_stateMachine.ReturnToPreviousState();
        return;
    }
}

void EnemyAIState_EnemyBaseAI_WaitFinishFalling::Exit() {
    m_ai->m_stateMachine.Unlock();
}

void EnemyAIState_EnemyBaseAI_Dead::Enter() {
    m_ai->m_stateMachine.Lock();
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetDeadMotion(), true);
    m_ai->m_timer.Set(0.5f);
    m_ai->m_step = 0;
}

void EnemyAIState_EnemyBaseAI_Dead::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_timer.IsExpired() || m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_display->PlayDeathEffect();
            m_ai->m_enemy->m_set->RequestFinish();
            m_ai->m_step = 1;
        }
        break;
    case 1:
        break;
    }
}

void EnemyAIState_EnemyBaseAI_Dead::Exit() {
    m_ai->m_stateMachine.Unlock();
}

void EnemyAIState_EnemyBaseAI_Recover::Enter() {
    m_ai->m_enemy->m_status->GetStatusFlags()->Set(EnemyStatFunc::BIT_RECOVERING);
    if (m_ai->m_enemy->m_status->GetCurrentMotion() !=
        m_ai->m_enemy->m_parameter->GetWaitMotion()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
    }
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(false, true);
    m_ai->m_timer.Set(60.0f);
}

void EnemyAIState_EnemyBaseAI_Recover::Update() {
    if (m_ai->m_timer.IsExpired() || m_ai->m_enemy->m_status->IsDamaged()) {
        m_ai->OnWait();
        return;
    }
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
    }
}

void EnemyAIState_EnemyBaseAI_Recover::Exit() {
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(true, true);
    m_ai->m_enemy->m_status->GetStatusFlags()->Reset(EnemyStatFunc::BIT_RECOVERING);
}
