/* SoldierCommonAI, the AI that the soldier enemies' AI classes share, and its two waiting states
 * (class names from RTTI); original filename unknown. */
#include "Game/SoldierCommonAI.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/SoldierCommonBase.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"

EnemyAIState_SoldierCommonAI_WaitAction_Standing::EnemyAIState_SoldierCommonAI_WaitAction_Standing()
    : m_ai(0) {}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::SetOwner(EnemyBaseAI *ai) {
    SoldierCommonAI *owner = dynamic_cast<SoldierCommonAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EnemyAIState_SoldierCommonAI_WaitAction_Moving::EnemyAIState_SoldierCommonAI_WaitAction_Moving()
    : m_ai(0) {}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::SetOwner(EnemyBaseAI *ai) {
    SoldierCommonAI *owner = dynamic_cast<SoldierCommonAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

SoldierCommonAI::SoldierCommonAI() {
    field_0x78 = dynamic_cast<SoldierCommonBase *>(m_enemy->m_display);
}

Fn8040Vector3 SoldierCommonAI::fn_801892E0() {
    Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = fn_8040D0AC(forward, m_enemy->field_0x60.y);
    return forward;
}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::Enter() {
    m_ai->field_0x78->field_0x280 = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->fn_8019AD0C()) {
            fn_8019B0F8(m_ai->m_enemy, &m_ai->m_enemy->field_0x60);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->fn_8019ABF4()) {
            m_ai->m_enemy->m_status->fn_8017B61C(
                m_ai->field_0x78->fn_8018D6E4(m_ai->field_0x78->field_0x280), true);
            m_ai->field_0x6C = 5.0f;
            m_ai->field_0x70 = 5.0f;
            m_ai->field_0x24++;
        }
        m_ai->m_enemy->m_display->fn_8017F234(false);
        break;
    case 2:
        if (m_ai->field_0x6C < 0.0f || m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
            m_ai->field_0x6C = 5.0f;
            m_ai->field_0x70 = 5.0f;
            m_ai->field_0x24++;
        }
        break;
    case 3:
        if (m_ai->field_0x6C < 0.0f || m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(
                m_ai->field_0x78->fn_8018D6E4(m_ai->field_0x78->field_0x280), true);
            m_ai->field_0x6C = 5.0f;
            m_ai->field_0x70 = 5.0f;
            m_ai->field_0x24--;
        }
        break;
    }
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->fn_8019D278();
    }
}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::Exit() {}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Enter() {
    m_ai->field_0x24 = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->m_display->fn_8017F234(false);
    switch (m_ai->field_0x78->fn_8018D694()) {
    case 3:
        m_ai->field_0x78->field_0x280 = 3;
        break;
    case 1:
    case 2:
        m_ai->field_0x78->field_0x280 = 1;
        break;
    default:
        m_ai->field_0x78->field_0x280 = 0;
        break;
    }
    // Matching workaround: index is declared before base and assigned after base is loaded. With
    // `SoldierCommonBase *base = m_ai->field_0x78; int index = base->field_0x280;` the two locals
    // swap registers (base in r30 and index in r29, where the original has r29 and r30): 6 words
    // differ in this function (0x80188E10, USA) and 6 in the same tail of Update (0x801887E4),
    // register colouring only, in USA, Japan and PAL. Revisit if another form of this tail is
    // found.
    int index;
    SoldierCommonBase *base = m_ai->field_0x78;
    index = base->field_0x280;
    if (index == 3) {
        base->fn_80198B5C();
    }
    m_ai->m_enemy->fn_8017DE10(base->field_0x288[index].field_0x0);
}

int SoldierCommonBase::fn_80188E04() {
    return field_0x280;
}

float SoldierCommonBase::fn_80188DF4(int index) {
    return field_0x288[index].field_0xC;
}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Update() {
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->fn_8019D278();
        return;
    }
    Fn8040Vector3 direction = m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy);
    direction.y = 0.0f;
    switch (m_ai->field_0x24) {
    case 0:
        if (fn_8040CF2C(direction) < 100.0f) {
            m_ai->m_enemy->m_display->fn_8017F234(false);
        } else {
            float speed =
                fn_8040CF90(fn_8040CEE8(direction), fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -1.0f),
                                                                fn_8017C684(m_ai->m_enemy)->y));
            if (speed < 0.0f) {
                speed = 0.2f;
            }
            m_ai->m_enemy->m_display->fn_80188E0C(speed);
        }
        if (m_ai->field_0x60.fn_8019F53C(&direction)) {
            m_ai->field_0x24 = 1;
            m_ai->m_enemy->m_display->fn_8017F234(true);
            float time = 3.0f + fn_8040CF50(direction) / m_ai->m_enemy->m_parameter->fn_80181F04();
            m_ai->field_0x6C = time;
            m_ai->field_0x70 = time;
        }
        break;
    case 1:
        m_ai->field_0x60.fn_8019F53C(&direction);
        if (m_ai->field_0x6C < 0.0f || fn_8040CF50(direction) < 10.0f) {
            m_ai->field_0x24 = 2;
            m_ai->m_enemy->m_display->fn_80188E0C(0.2f);
        } else {
            if (fn_8040CF50(direction) < m_ai->m_enemy->m_parameter->fn_80181F04()) {
                if (fn_8000A950(fn_8017C3B0(m_ai->m_enemy))) {
                    m_ai->m_enemy->m_display->fn_80188E0C(0.0f);
                } else {
                    m_ai->m_enemy->m_display->fn_80188E0C(
                        fn_8040CF50(direction) / m_ai->m_enemy->m_parameter->fn_80181F04());
                }
            }
        }
        break;
    case 2: {
        m_ai->m_enemy->m_display->fn_80188E0C(0.2f);
        const Fn8040Vector3 &front = m_ai->fn_801892E0();
        if (m_ai->field_0x60.fn_8019F53C(&front)) {
            m_ai->field_0x24 = 3;
            m_ai->m_enemy->m_status->fn_8017B61C(
                m_ai->field_0x78->fn_8018D6E4(m_ai->field_0x78->field_0x280), true);
            float time = m_ai->field_0x78->fn_80188DF4(m_ai->field_0x78->fn_80188E04());
            m_ai->field_0x6C = time;
            m_ai->field_0x70 = time;
            m_ai->m_enemy->m_display->fn_8017F234(true);
        }
        break;
    }
    case 3:
        if (m_ai->field_0x6C < 0.0f) {
            switch (m_ai->field_0x78->fn_8018D694()) {
            case 1:
                if (m_ai->field_0x78->field_0x280 == 1) {
                    m_ai->field_0x78->field_0x280 = 0;
                } else {
                    m_ai->field_0x78->field_0x280 = 1;
                }
                break;
            case 2:
                if (m_ai->field_0x78->field_0x280 == 1) {
                    m_ai->field_0x78->field_0x280 = 2;
                } else if (m_ai->field_0x78->field_0x280 == 2) {
                    m_ai->field_0x78->field_0x280 = 0;
                } else {
                    m_ai->field_0x78->field_0x280 = 1;
                }
                break;
            }
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
            int index;
            SoldierCommonBase *base = m_ai->field_0x78;
            index = base->field_0x280;
            if (index == 3) {
                base->fn_80198B5C();
            }
            m_ai->m_enemy->fn_8017DE10(base->field_0x288[index].field_0x0);
            m_ai->field_0x24 = 0;
        } else if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(
                m_ai->field_0x78->fn_8018D6E4(m_ai->field_0x78->field_0x280), true);
        }
        break;
    }
}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Exit() {
    m_ai->m_enemy->m_display->fn_8017F234(true);
}
