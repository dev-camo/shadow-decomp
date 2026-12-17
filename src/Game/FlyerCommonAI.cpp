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
#include "Game/fn_8040_vector_types.h"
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
    m_enemy->m_display->fn_801834D4();
    m_enemy->m_set->fn_80180BE4();
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017E14C(), true);
    m_ai->field_0x78 = 1;
    m_ai->field_0x7C = 0.0f;
    fn_8040CE60(&m_ai->field_0x80);
    fn_8019B0F8(m_ai->m_enemy, &m_ai->m_enemy->field_0x60);
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Update() {
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
        if (m_ai->field_0x74->fn_80183AC4()) {
            m_ai->fn_8019D278();
            return;
        }
    } else {
        Fn8040Vector3 direction =
            fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -1.0f), fn_80183EAC(m_ai->m_enemy)->y);
        m_ai->field_0x60.fn_8019F2E0(&direction);
    }

    if (m_ai->field_0x74->field_0x2DC > 0.1f) {
        float dt = m_ai->field_0x20;
        float speed = m_ai->field_0x74->fn_80183EB4();
        float step = speed * dt;
        /* Both bounds use the same owner as the phase update. The direction store reloads it. */
        FlyerCommonAI *ai = m_ai;
        if (ai->field_0x78) {
            float phase = ai->field_0x7C + step;
            ai->field_0x7C = phase;
            if (phase > ai->field_0x74->field_0x2DC) {
                m_ai->field_0x78 = 0;
            }
        } else {
            float phase = ai->field_0x7C - step;
            ai->field_0x7C = phase;
            if (phase < -ai->field_0x74->field_0x2DC) {
                m_ai->field_0x78 = 1;
            }
        }

        Fn8040Vector3 offset = m_ai->m_enemy->field_0x48 - *fn_8017C690(m_ai->m_enemy);
        float width = m_ai->field_0x74->field_0x2DC;
        float wave = std::sin(0.5f * m_ai->field_0x7C * lbl_805FAD38 / width);
        float swing = wave * width;
        switch (m_ai->field_0x74->field_0x2D8) {
        case 0:
            SubtractVector(&offset, fn_8040D0AC(Fn8040Vector3(swing, 0.0f, 0.0f),
                                                fn_80183EAC(m_ai->m_enemy)->y));
            break;
        case 1:
            offset.y += swing;
            break;
        case 2:
            AddVector(&offset,
                      fn_8040D0AC(Fn8040Vector3(swing, 0.0f, 0.0f), fn_80183EAC(m_ai->m_enemy)->y));
            break;
        case 3:
            offset.y -= swing;
            break;
        }

        if (fn_8040CF50(offset) > 2.0f * step) {
            fn_8040CE74(&offset);
            fn_8040CE38(&offset, step);
        }
        fn_8040CFF8(fn_80181F0C(m_ai->field_0x74), &offset);
    }
}

void EnemyAIState_FlyerCommonAI_WaitFloating::Exit() {}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Enter() {
    m_ai->field_0x24 = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    /* Only the two float stores share this pointer. */
    FlyerCommonBase *flyer = m_ai->field_0x74;
    flyer->field_0x2F8 = 1.0f;
    flyer->field_0x2FC = 1.0f;
    m_ai->field_0x74->field_0x30C = 1;
}

void FlyerCommonBase::fn_80183AD4() {}

float FlyerCommonBase::fn_80183A5C() {
    if (fn_80183ACC() && fn_80183AC4()) {
        return field_0x2F0;
    }
    return 0.0f;
}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->field_0x74->fn_80193720()) {
            m_ai->field_0x24++;
            m_ai->field_0x74->fn_80183AD4();
            float value = m_ai->field_0x74->fn_80183A5C();
            m_ai->SetTimer(value);
        }
        break;
    case 1: {
        Fn8040Vector3 direction(*m_ai->field_0x38.fn_8019F65C());
        float ratio = m_ai->field_0x70 > 0.01f ? m_ai->field_0x6C / m_ai->field_0x70 : 0.0f;
        direction.y += 10.0f * (1.0f - ratio);
        m_ai->field_0x60.fn_8019F2E0(&direction);
        if (!m_ai->field_0x74->fn_80193720()) {
            m_ai->field_0x24--;
            m_ai->field_0x74->fn_80183A58();
        }
        break;
    }
    }
    m_ai->field_0x74->fn_80193460(m_ai->GetField0x20());
}

void EnemyAIState_FlyerCommonAI_MoveOnPath::Exit() {
    m_ai->field_0x74->field_0x30C = 0;
}
