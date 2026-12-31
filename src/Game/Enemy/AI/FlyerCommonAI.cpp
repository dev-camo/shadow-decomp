/* FlyerCommonAI, the AI base of the flying enemies, and its MoveOnPath and WaitFloating states
 * (class names from RTTI); original filename unknown. */
#include "Game/Enemy/AI/FlyerCommonAI.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Enemy/FlyerCommonBase.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/Geometry.h"
#include <cmath>

EnemyAIState_FlyerCommonAI_WaitFloating::EnemyAIState_FlyerCommonAI_WaitFloating() : m_ai(0) {}

void EnemyAIState_FlyerCommonAI_WaitFloating::SetOwner(EnemyBaseAI *ai) {
    FlyerCommonAI *owner = dynamic_cast<FlyerCommonAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EnemyAIState_FlyerCommonAI_MoveOnPath::EnemyAIState_FlyerCommonAI_MoveOnPath() : m_ai(0) {}

void EnemyAIState_FlyerCommonAI_MoveOnPath::SetOwner(EnemyBaseAI *ai) {
    FlyerCommonAI *owner = dynamic_cast<FlyerCommonAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

FlyerCommonAI::FlyerCommonAI() {
    m_flyer = dynamic_cast<FlyerCommonBase *>(m_enemy->m_display);
    m_swingIncreasing = true;
    m_swing = 0.0f;
}

void FlyerCommonAI::OnDefeat() {
    m_enemy->m_display->PlayDeathEffect();
    m_enemy->m_set->RequestFinish();
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_flyer->GetWaitMotion(), true);
    m_ai->m_swingIncreasing = true;
    m_ai->m_swing = 0.0f;
    m_ai->field_0x80.Clear();
    m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Update() {
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
        if (m_ai->m_flyer->CanAttack()) {
            m_ai->OnCaution();
            return;
        }
    } else {
        Vector3 direction = RotateY(Vector3(0.0f, 0.0f, -1.0f), m_ai->m_enemy->GetHomeRotation().y);
        m_ai->m_turnControl.TurnToDirection(direction);
    }

    if (m_ai->m_flyer->GetFloatWidth() > 0.1f) {
        float dt = m_ai->GetDeltaTime();
        float speed = m_ai->m_flyer->GetFloatSpeed();
        float step = speed * dt;
        if (m_ai->m_swingIncreasing) {
            if ((m_ai->m_swing += step) > m_ai->m_flyer->GetFloatWidth()) {
                m_ai->m_swingIncreasing = false;
            }
        } else {
            if ((m_ai->m_swing -= step) < -m_ai->m_flyer->GetFloatWidth()) {
                m_ai->m_swingIncreasing = true;
            }
        }

        Vector3 offset = m_ai->m_enemy->GetHomePosition() - m_ai->m_enemy->GetPosition();
        float width = m_ai->m_flyer->GetFloatWidth();
        float wave = std::sin(0.5f * m_ai->m_swing * g_pi / width);
        float swing = wave * width;
        switch (m_ai->m_flyer->m_floatDirection) {
        case FlyerCommonBase::FLOAT_LEFT_RIGHT:
            offset -= RotateY(Vector3(swing, 0.0f, 0.0f), m_ai->m_enemy->GetHomeRotation().y);
            break;
        case FlyerCommonBase::FLOAT_UP_DOWN:
            offset.y += swing;
            break;
        case FlyerCommonBase::FLOAT_RIGHT_LEFT:
            offset += RotateY(Vector3(swing, 0.0f, 0.0f), m_ai->m_enemy->GetHomeRotation().y);
            break;
        case FlyerCommonBase::FLOAT_DOWN_UP:
            offset.y -= swing;
            break;
        }

        if (offset.Length() > 2.0f * step) {
            offset.Normalize();
            offset *= step;
        }
        m_ai->m_flyer->GetMovementDelta() += offset;
    }
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Exit() {}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Enter() {
    m_ai->m_step = 0;
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    FlyerCommonBase *flyer = m_ai->m_flyer;
    flyer->m_rotationBlend = 1.0f;
    flyer->m_rotationBlendRate = 1.0f;
    /* The original reads the pointer again for this one (USA (GUPE8P) 0x80183B58). */
    m_ai->m_flyer->m_movingOnPath = true;
}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_flyer->IsInAttackSection()) {
            m_ai->m_step++;
            m_ai->m_flyer->StartAttack();
            m_ai->m_timer.Set(m_ai->m_flyer->GetAttackDuration());
        }
        break;
    case 1: {
        Vector3 direction(m_ai->m_targetInfo.GetDirection());
        float ratio = m_ai->m_timer.GetRatio();
        direction.y += 10.0f * (1.0f - ratio);
        m_ai->m_turnControl.TurnToDirection(direction);
        if (!m_ai->m_flyer->IsInAttackSection()) {
            m_ai->m_step--;
            m_ai->m_flyer->StopAttack();
        }
        break;
    }
    }
    m_ai->m_flyer->MoveOnPath(m_ai->GetDeltaTime());
}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Exit() {
    m_ai->m_flyer->m_movingOnPath = false;
}
