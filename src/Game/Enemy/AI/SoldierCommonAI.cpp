/* SoldierCommonAI, the AI that the soldier enemies' AI classes share, and its two waiting states
 * (class names from RTTI); original filename unknown. */
#include "Game/Enemy/AI/SoldierCommonAI.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Math/NearZero.h"
#include "Game/Enemy/SoldierCommonBase.h"
#include "Game/Math/Geometry.h"

EnemyAIState_SoldierCommonAI_WaitAction_Standing::EnemyAIState_SoldierCommonAI_WaitAction_Standing()
    : m_ai(0) {}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::SetOwner(EnemyBaseAI *ai) {
    SoldierCommonAI *owner = dynamic_cast<SoldierCommonAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EnemyAIState_SoldierCommonAI_WaitAction_Moving::EnemyAIState_SoldierCommonAI_WaitAction_Moving()
    : m_ai(0) {}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::SetOwner(EnemyBaseAI *ai) {
    SoldierCommonAI *owner = dynamic_cast<SoldierCommonAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

SoldierCommonAI::SoldierCommonAI() {
    m_soldier = dynamic_cast<SoldierCommonBase *>(m_enemy->m_display);
}

Vector3 SoldierCommonAI::GetHomeDirection() {
    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateY(forward, m_enemy->GetHomeRotation().y);
    return forward;
}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::Enter() {
    m_ai->m_soldier->m_waitPointIndex = WAIT_ACT_POS0;
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
    m_ai->m_step = 0;
}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->MoveToDestination()) {
            m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->TurnToDesiredYaw()) {
            m_ai->m_enemy->m_status->SetMotion(
                m_ai->m_soldier->GetWaitActMotion(m_ai->m_soldier->m_waitPointIndex), true);
            m_ai->m_timer.Set(5.0f);
            m_ai->m_step++;
        }
        m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
        break;
    case 2:
        if (m_ai->m_timer.IsExpired() || m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
            m_ai->m_timer.Set(5.0f);
            m_ai->m_step++;
        }
        break;
    case 3:
        if (m_ai->m_timer.IsExpired() || m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(
                m_ai->m_soldier->GetWaitActMotion(m_ai->m_soldier->m_waitPointIndex), true);
            m_ai->m_timer.Set(5.0f);
            m_ai->m_step--;
        }
        break;
    }
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->OnCaution();
        return;
    }
}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::Exit() {}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Enter() {
    m_ai->m_step = 0;
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
    switch (m_ai->m_soldier->GetWaitActMoveType()) {
    case WAIT_ACT_MOVE_RANDOM:
        m_ai->m_soldier->m_waitPointIndex = WAIT_ACT_RANDOM_POS;
        break;
    case WAIT_ACT_MOVE_LINEAR:
    case WAIT_ACT_MOVE_TRIANGLE:
        m_ai->m_soldier->m_waitPointIndex = WAIT_ACT_POS1;
        break;
    default:
        m_ai->m_soldier->m_waitPointIndex = WAIT_ACT_POS0;
        break;
    }
    m_ai->m_enemy->SetDestination(
        m_ai->m_soldier->GetWaitActPosition(m_ai->m_soldier->GetWaitPointIndex()));
}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Update() {
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->OnCaution();
        return;
    }
    Vector3 direction = m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition();
    direction.y = 0.0f;
    switch (m_ai->m_step) {
    case 0:
        if (direction.LengthSquared() < 100.0f) {
            m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
        } else {
            float speed = Dot(direction.Normalized(),
                              RotateY(Vector3(0.0f, 0.0f, -1.0f), m_ai->m_enemy->GetRotation().y));
            if (speed < 0.0f) {
                speed = 0.2f;
            }
            m_ai->m_enemy->m_display->SetRootMotionScale(speed);
        }
        if (m_ai->m_turnControl.TurnYawToDirection(direction)) {
            m_ai->m_step = 1;
            m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
            float time = 3.0f + direction.Length() / m_ai->m_enemy->m_parameter->GetMoveSpeed();
            m_ai->m_timer.Set(time);
        }
        break;
    case 1:
        m_ai->m_turnControl.TurnYawToDirection(direction);
        if (m_ai->m_timer.IsExpired() || direction.Length() < 10.0f) {
            m_ai->m_step = 2;
            m_ai->m_enemy->m_display->SetRootMotionScale(0.2f);
        } else {
            if (direction.Length() < m_ai->m_enemy->m_parameter->GetMoveSpeed()) {
                if (IsNearZero(m_ai->m_enemy->GetDeltaTime())) {
                    m_ai->m_enemy->m_display->SetRootMotionScale(0.0f);
                } else {
                    m_ai->m_enemy->m_display->SetRootMotionScale(
                        direction.Length() / m_ai->m_enemy->m_parameter->GetMoveSpeed());
                }
            }
        }
        break;
    case 2:
        m_ai->m_enemy->m_display->SetRootMotionScale(0.2f);
        if (m_ai->m_turnControl.TurnYawToDirection(m_ai->GetHomeDirection())) {
            m_ai->m_step = 3;
            m_ai->m_enemy->m_status->SetMotion(
                m_ai->m_soldier->GetWaitActMotion(m_ai->m_soldier->m_waitPointIndex), true);
            m_ai->m_timer.Set(
                m_ai->m_soldier->GetWaitActTime(m_ai->m_soldier->GetWaitPointIndex()));
            m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
        }
        break;
    case 3:
        if (m_ai->m_timer.IsExpired()) {
            switch (m_ai->m_soldier->GetWaitActMoveType()) {
            case WAIT_ACT_MOVE_LINEAR: {
                SoldierCommonBase *soldier = m_ai->m_soldier;
                if (soldier->m_waitPointIndex == WAIT_ACT_POS1) {
                    soldier->m_waitPointIndex = WAIT_ACT_POS0;
                } else {
                    soldier->m_waitPointIndex = WAIT_ACT_POS1;
                }
                break;
            }
            case WAIT_ACT_MOVE_TRIANGLE: {
                SoldierCommonBase *soldier = m_ai->m_soldier;
                if (soldier->m_waitPointIndex == WAIT_ACT_POS1) {
                    soldier->m_waitPointIndex = WAIT_ACT_POS2;
                } else if (soldier->m_waitPointIndex == WAIT_ACT_POS2) {
                    soldier->m_waitPointIndex = WAIT_ACT_POS0;
                } else {
                    soldier->m_waitPointIndex = WAIT_ACT_POS1;
                }
                break;
            }
            }
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
            m_ai->m_enemy->SetDestination(
                m_ai->m_soldier->GetWaitActPosition(m_ai->m_soldier->GetWaitPointIndex()));
            m_ai->m_step = 0;
        } else if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(
                m_ai->m_soldier->GetWaitActMotion(m_ai->m_soldier->m_waitPointIndex), true);
        }
        break;
    }
}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Exit() {
    m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
}
