/* EnemyWalkerAI, the AI that the walking enemies' AI classes share, and its five states (class
 * names from RTTI); original filename unknown. */
#include "Game/EnemyWalkerAI.h"
#include "Game/Enemy.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/EnemyWalker.h"
#include "Game/fn_8040_vector_types.h"

EnemyAIState_EnemyWalkerAI_ReturnHome::EnemyAIState_EnemyWalkerAI_ReturnHome() : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_ReturnHome::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EnemyAIState_EnemyWalkerAI_ReturnHomeDash::EnemyAIState_EnemyWalkerAI_ReturnHomeDash() : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_ReturnHomeDash::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EnemyAIState_EnemyWalkerAI_WaitAction_Standing::EnemyAIState_EnemyWalkerAI_WaitAction_Standing()
    : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_WaitAction_Standing::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EnemyAIState_EnemyWalkerAI_WaitAction_Moving::EnemyAIState_EnemyWalkerAI_WaitAction_Moving()
    : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_WaitAction_Moving::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EnemyAIState_EnemyWalkerAI_Caution::EnemyAIState_EnemyWalkerAI_Caution() : m_ai(0) {}

void EnemyAIState_EnemyWalkerAI_Caution::SetOwner(EnemyBaseAI *ai) {
    EnemyWalkerAI *owner = dynamic_cast<EnemyWalkerAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EnemyWalkerAI::EnemyWalkerAI() {
    field_0x74 = dynamic_cast<EnemyWalker *>(m_enemy->m_display);
}

EnemyWalkerAI::~EnemyWalkerAI() {}

void EnemyWalkerAI::fn_8019D278() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_Caution::Instance());
}

void EnemyAIState_EnemyWalkerAI_ReturnHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

void EnemyAIState_EnemyWalkerAI_ReturnHome::Update() {
    if (m_ai->field_0x74->fn_8019AD0C()) {
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_EnemyWalkerAI_ReturnHome::Exit() {}

void EnemyAIState_EnemyWalkerAI_ReturnHomeDash::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017C70C(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

void EnemyAIState_EnemyWalkerAI_ReturnHomeDash::Update() {
    if (m_ai->field_0x74->fn_8019AD0C()) {
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_EnemyWalkerAI_ReturnHomeDash::Exit() {}

void EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Enter() {
    m_ai->field_0x24 = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

/* Uses the index already in field_0x78 (first read at 0x8019A068): nothing in this state sets it,
 * and it is only stored by the Moving state (see EnemyWalkerAI.h). */
void EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Update() {
    if (fn_8019AF04(m_ai->field_0x74)) {
        m_ai->fn_8019D278();
        return;
    }
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->field_0x74->fn_8019AD0C()) {
            m_ai->field_0x24++;
            Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
            forward = fn_8040D0AC(forward, m_ai->m_enemy->field_0x60.y);
            fn_8019B0B0(m_ai->m_enemy, &forward);
        }
        break;
    case 1:
        if (m_ai->field_0x74->fn_8019ABF4()) {
            m_ai->field_0x24++;
            float time = m_ai->field_0x74->fn_8017C584(m_ai->field_0x78);
            m_ai->field_0x6C = time;
            m_ai->field_0x70 = time;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017C3D4(m_ai->field_0x78),
                                                 true);
        }
        break;
    case 2:
        if (m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x24++;
            float time = m_ai->field_0x74->fn_8017C584(m_ai->field_0x78);
            m_ai->field_0x6C = time;
            m_ai->field_0x70 = time;
            if (m_ai->field_0x74->fn_8017B6F8() != m_ai->field_0x74->fn_8017E14C()) {
                m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017E14C(), true);
            }
        }
        break;
    case 3:
        if (m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x24--;
            float time = m_ai->field_0x74->fn_8017C584(m_ai->field_0x78);
            m_ai->field_0x6C = time;
            m_ai->field_0x70 = time;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017C3D4(m_ai->field_0x78),
                                                 true);
        }
        break;
    }
}

void EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Exit() {}

void EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Enter() {
    m_ai->field_0x24 = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017EE98(), true);
    if (m_ai->field_0x74->fn_8017C3CC() == 3) {
        m_ai->field_0x78 = 3;
    } else {
        m_ai->field_0x78 = 0;
    }
    m_ai->m_enemy->fn_8017DE10(m_ai->field_0x74->fn_8017C494(m_ai->field_0x78));
}

void EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Update() {
    if (fn_8019AF04(m_ai->field_0x74)) {
        m_ai->fn_8019D278();
        return;
    }
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->field_0x74->fn_8019ABF4()) {
            m_ai->field_0x24 = 1;
            m_ai->field_0x6C = 2.0f;
            m_ai->field_0x70 = 2.0f;
        }
        break;
    case 1:
        if (m_ai->field_0x74->fn_8019AD0C() || m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x24 = 2;
            Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
            forward = fn_8040D0AC(forward, m_ai->m_enemy->field_0x60.y);
            fn_8019B0B0(m_ai->m_enemy, &forward);
        }
        break;
    case 2:
        if (m_ai->field_0x74->fn_8019ABF4()) {
            m_ai->field_0x24 = 3;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017C3D4(m_ai->field_0x78),
                                                 true);
            float time = m_ai->field_0x74->fn_8017C584(m_ai->field_0x78);
            m_ai->field_0x6C = time;
            m_ai->field_0x70 = time;
        }
        break;
    case 3:
        if (m_ai->field_0x6C < 0.0f) {
            switch (m_ai->field_0x74->fn_8017C3CC()) {
            case 1:
                if (m_ai->field_0x78 == 1) {
                    m_ai->field_0x78 = 0;
                } else {
                    m_ai->field_0x78 = 1;
                }
                break;
            case 2:
                if (m_ai->field_0x78 == 1) {
                    m_ai->field_0x78 = 2;
                } else if (m_ai->field_0x78 == 2) {
                    m_ai->field_0x78 = 0;
                } else {
                    m_ai->field_0x78 = 1;
                }
                break;
            }
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017EE98(), true);
            m_ai->m_enemy->fn_8017DE10(m_ai->field_0x74->fn_8017C494(m_ai->field_0x78));
            m_ai->field_0x24 = 0;
        } else if (m_ai->field_0x74->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017C3D4(m_ai->field_0x78),
                                                 true);
        }
        break;
    }
}

void EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Exit() {}

void EnemyAIState_EnemyWalkerAI_Caution::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8018019C(), true);
    m_ai->field_0x6C = 1.0f;
    m_ai->field_0x70 = 1.0f;
}

void EnemyAIState_EnemyWalkerAI_Caution::Update() {
    fn_8019B0B0(m_ai->m_enemy, m_ai->field_0x38.fn_8019F65C());
    m_ai->m_enemy->fn_8019ABF4();
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->fn_8019D428();
    } else if (m_ai->field_0x6C < 0.0f) {
        m_ai->fn_8019D1C8();
    }
}

void EnemyAIState_EnemyWalkerAI_Caution::Exit() {}
