/* FlyerCommonAI, the AI base of the flying enemies, and its MoveOnPath and WaitFloating states
 * (class names from RTTI); original filename unknown. */
#include "Game/FlyerCommonAI.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/FlyerCommonBase.h"
#include "Game/SharedConstants.h"
#include "Game/Geometry.h"
#include <cmath>

EnemyAIState_FlyerCommonAI_WaitFloating::EnemyAIState_FlyerCommonAI_WaitFloating() : m_ai(0) {}

void EnemyAIState_FlyerCommonAI_WaitFloating::SetOwner(EnemyBaseAI *ai) {
    FlyerCommonAI *owner = dynamic_cast<FlyerCommonAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EnemyAIState_FlyerCommonAI_MoveOnPath::EnemyAIState_FlyerCommonAI_MoveOnPath() : m_ai(0) {}

void EnemyAIState_FlyerCommonAI_MoveOnPath::SetOwner(EnemyBaseAI *ai) {
    FlyerCommonAI *owner = dynamic_cast<FlyerCommonAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

FlyerCommonAI::FlyerCommonAI() {
    field_0x74 = dynamic_cast<FlyerCommonBase *>(m_enemy->m_display);
    field_0x78 = 1;
    field_0x7C = 0.0f;
}

void FlyerCommonAI::fn_8019CCB4() {
    m_enemy->m_display->PlayDeathEffect();
    m_enemy->m_set->RequestFinish();
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->field_0x74->GetWaitMotion(), true);
    m_ai->field_0x78 = 1;
    m_ai->field_0x7C = 0.0f;
    m_ai->field_0x80.Clear();
    m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Update() {
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
        if (m_ai->field_0x74->fn_80183AC4()) {
            m_ai->fn_8019D278();
            return;
        }
    } else {
        Vector3 direction = RotateY(Vector3(0.0f, 0.0f, -1.0f), m_ai->m_enemy->GetHomeRotation().y);
        m_ai->m_turnControl.TurnToDirection(direction);
    }

    if (m_ai->field_0x74->GetFloatWidth() > 0.1f) {
        float dt = m_ai->GetDeltaTime();
        float speed = m_ai->field_0x74->fn_80183EB4();
        float step = speed * dt;
        if (m_ai->field_0x78) {
            if ((m_ai->field_0x7C += step) > m_ai->field_0x74->GetFloatWidth()) {
                m_ai->field_0x78 = 0;
            }
        } else {
            if ((m_ai->field_0x7C -= step) < -m_ai->field_0x74->GetFloatWidth()) {
                m_ai->field_0x78 = 1;
            }
        }

        Vector3 offset = m_ai->m_enemy->GetHomePosition() - m_ai->m_enemy->GetPosition();
        float width = m_ai->field_0x74->GetFloatWidth();
        float wave = std::sin(0.5f * m_ai->field_0x7C * g_pi / width);
        float swing = wave * width;
        switch (m_ai->field_0x74->field_0x2D8) {
        case 0:
            offset -= RotateY(Vector3(swing, 0.0f, 0.0f), m_ai->m_enemy->GetHomeRotation().y);
            break;
        case 1:
            offset.y += swing;
            break;
        case 2:
            offset += RotateY(Vector3(swing, 0.0f, 0.0f), m_ai->m_enemy->GetHomeRotation().y);
            break;
        case 3:
            offset.y -= swing;
            break;
        }

        if (offset.Length() > 2.0f * step) {
            offset.Normalize();
            offset *= step;
        }
        m_ai->field_0x74->GetMovementDelta() += offset;
    }
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Exit() {}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Enter() {
    m_ai->m_step = 0;
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    FlyerCommonBase *base = m_ai->field_0x74;
    base->field_0x2F8 = 1.0f;
    base->field_0x2FC = 1.0f;
    /* The original reads the pointer again for this one (USA (GUPE8P) 0x80183B58). */
    m_ai->field_0x74->field_0x30C = 1;
}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->field_0x74->fn_80193720()) {
            m_ai->m_step++;
            m_ai->field_0x74->fn_80183AD4();
            m_ai->m_timer.Set(m_ai->field_0x74->fn_80183A5C());
        }
        break;
    case 1: {
        Vector3 direction(m_ai->m_targetInfo.GetDirection());
        float ratio = m_ai->m_timer.GetRatio();
        direction.y += 10.0f * (1.0f - ratio);
        m_ai->m_turnControl.TurnToDirection(direction);
        if (!m_ai->field_0x74->fn_80193720()) {
            m_ai->m_step--;
            m_ai->field_0x74->fn_80183A58();
        }
        break;
    }
    }
    m_ai->field_0x74->fn_80193460(m_ai->GetDeltaTime());
}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Exit() {
    m_ai->field_0x74->field_0x30C = 0;
}
