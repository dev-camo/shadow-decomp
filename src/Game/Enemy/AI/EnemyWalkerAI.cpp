/* EnemyWalkerAI, the AI that the walking enemies' AI classes share, and its five states (class
 * names from RTTI); original filename unknown. */
#include "Game/Enemy/AI/EnemyWalkerAI.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Enemy/EnemyWalker.h"
#include "Game/Math/Geometry.h"

EnemyAIState_EnemyWalkerAI_ReturnHome::EnemyAIState_EnemyWalkerAI_ReturnHome() : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_ReturnHome::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EnemyAIState_EnemyWalkerAI_ReturnHomeDash::EnemyAIState_EnemyWalkerAI_ReturnHomeDash() : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_ReturnHomeDash::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EnemyAIState_EnemyWalkerAI_WaitAction_Standing::EnemyAIState_EnemyWalkerAI_WaitAction_Standing()
    : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_WaitAction_Standing::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EnemyAIState_EnemyWalkerAI_WaitAction_Moving::EnemyAIState_EnemyWalkerAI_WaitAction_Moving()
    : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_WaitAction_Moving::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EnemyAIState_EnemyWalkerAI_Caution::EnemyAIState_EnemyWalkerAI_Caution() : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_Caution::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EnemyWalkerAI::EnemyWalkerAI() {
    m_walker = dynamic_cast<EnemyWalker *>(m_enemy->m_display);
    //! @bug Standing can read a previous enemy's wait point index before Moving sets it.
    //! Portable builds start at point 0, the wait action getters' default.
#ifndef SHADOW_MATCHING
    m_waitPointIndex = WAIT_ACT_POS0;
#endif
}

EnemyWalkerAI::~EnemyWalkerAI() {}

void EnemyWalkerAI::OnCaution() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_Caution::Instance());
}

void EnemyAIState_EnemyWalkerAI_ReturnHome::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

void EnemyAIState_EnemyWalkerAI_ReturnHome::Update() {
    if (m_ai->m_walker->MoveToDestination()) {
        m_ai->OnWait();
        return;
    }
}

void EnemyAIState_EnemyWalkerAI_ReturnHome::Exit() {}

void EnemyAIState_EnemyWalkerAI_ReturnHomeDash::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_walker->GetDashMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

void EnemyAIState_EnemyWalkerAI_ReturnHomeDash::Update() {
    if (m_ai->m_walker->MoveToDestination()) {
        m_ai->OnWait();
        return;
    }
}

void EnemyAIState_EnemyWalkerAI_ReturnHomeDash::Exit() {}

void EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Enter() {
    m_ai->m_step = 0;
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

/* Standing alternates the point's action and the usual wait motion. In the original,
 * the first read of the index at 0x8019A068 in USA (GUPE8P) can pick up the previous
 * enemy's index. Only 1 and 2 select settings other than point 0's. */
void EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Update() {
    if (m_ai->m_walker->CheckNearestPlayer()) {
        m_ai->OnCaution();
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_walker->MoveToDestination()) {
            m_ai->m_step++;
            Vector3 forward(0.0f, 0.0f, -1.0f);
            forward = RotateY(forward, m_ai->m_enemy->GetHomeRotation().y);
            m_ai->m_enemy->SetDesiredDirection(forward);
        }
        break;
    case 1:
        if (m_ai->m_walker->TurnToDesiredYaw()) {
            m_ai->m_step++;
            float time = m_ai->m_walker->GetWaitActTime(m_ai->m_waitPointIndex);
            m_ai->m_timer.Set(time);
            m_ai->m_enemy->m_status->SetMotion(
                m_ai->m_walker->GetWaitActMotion(m_ai->m_waitPointIndex), true);
        }
        break;
    case 2:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_step++;
            float time = m_ai->m_walker->GetWaitActTime(m_ai->m_waitPointIndex);
            m_ai->m_timer.Set(time);
            if (m_ai->m_walker->GetCurrentMotion() != m_ai->m_walker->GetWaitMotion()) {
                m_ai->m_enemy->m_status->SetMotion(m_ai->m_walker->GetWaitMotion(), true);
            }
        }
        break;
    case 3:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_step--;
            float time = m_ai->m_walker->GetWaitActTime(m_ai->m_waitPointIndex);
            m_ai->m_timer.Set(time);
            m_ai->m_enemy->m_status->SetMotion(
                m_ai->m_walker->GetWaitActMotion(m_ai->m_waitPointIndex), true);
        }
        break;
    }
}

void EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Exit() {}

void EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Enter() {
    m_ai->m_step = 0;
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_walker->GetMoveMotion(), true);
    if (m_ai->m_walker->GetWaitActMoveType() == WAIT_ACT_MOVE_RANDOM) {
        m_ai->m_waitPointIndex = WAIT_ACT_RANDOM_POS;
    } else {
        m_ai->m_waitPointIndex = WAIT_ACT_POS0;
    }
    m_ai->m_enemy->SetDestination(m_ai->m_walker->GetWaitActPosition(m_ai->m_waitPointIndex));
}

void EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Update() {
    if (m_ai->m_walker->CheckNearestPlayer()) {
        m_ai->OnCaution();
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_walker->TurnToDesiredYaw()) {
            m_ai->m_step = 1;
            m_ai->m_timer.Set(2.0f);
        }
        break;
    case 1:
        if (m_ai->m_walker->MoveToDestination() || m_ai->m_timer.IsExpired()) {
            m_ai->m_step = 2;
            Vector3 forward(0.0f, 0.0f, -1.0f);
            forward = RotateY(forward, m_ai->m_enemy->GetHomeRotation().y);
            m_ai->m_enemy->SetDesiredDirection(forward);
        }
        break;
    case 2:
        if (m_ai->m_walker->TurnToDesiredYaw()) {
            m_ai->m_step = 3;
            m_ai->m_enemy->m_status->SetMotion(
                m_ai->m_walker->GetWaitActMotion(m_ai->m_waitPointIndex), true);
            float time = m_ai->m_walker->GetWaitActTime(m_ai->m_waitPointIndex);
            m_ai->m_timer.Set(time);
        }
        break;
    case 3:
        if (m_ai->m_timer.IsExpired()) {
            switch (m_ai->m_walker->GetWaitActMoveType()) {
            case WAIT_ACT_MOVE_LINEAR:
                if (m_ai->m_waitPointIndex == WAIT_ACT_POS1) {
                    m_ai->m_waitPointIndex = WAIT_ACT_POS0;
                } else {
                    m_ai->m_waitPointIndex = WAIT_ACT_POS1;
                }
                break;
            case WAIT_ACT_MOVE_TRIANGLE:
                if (m_ai->m_waitPointIndex == WAIT_ACT_POS1) {
                    m_ai->m_waitPointIndex = WAIT_ACT_POS2;
                } else if (m_ai->m_waitPointIndex == WAIT_ACT_POS2) {
                    m_ai->m_waitPointIndex = WAIT_ACT_POS0;
                } else {
                    m_ai->m_waitPointIndex = WAIT_ACT_POS1;
                }
                break;
            default:
                break;
            }
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_walker->GetMoveMotion(), true);
            m_ai->m_enemy->SetDestination(
                m_ai->m_walker->GetWaitActPosition(m_ai->m_waitPointIndex));
            m_ai->m_step = 0;
        } else if (m_ai->m_walker->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(
                m_ai->m_walker->GetWaitActMotion(m_ai->m_waitPointIndex), true);
        }
        break;
    }
}

void EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Exit() {}

void EnemyAIState_EnemyWalkerAI_Caution::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetCautionMotion(), true);
    m_ai->m_timer.Set(1.0f);
}

void EnemyAIState_EnemyWalkerAI_Caution::Update() {
    m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
    m_ai->m_enemy->TurnToDesiredYaw();
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->OnWait();
        return;
    }
    if (m_ai->m_timer.IsExpired()) {
        m_ai->OnAttack();
        return;
    }
}

void EnemyAIState_EnemyWalkerAI_Caution::Exit() {}
