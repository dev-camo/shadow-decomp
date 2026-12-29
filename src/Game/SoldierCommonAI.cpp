/* SoldierCommonAI, the AI that the soldier enemies' AI classes share, and its two waiting states
 * (class names from RTTI); original filename unknown. */
#include "Game/SoldierCommonAI.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/NearZero.h"
#include "Game/SoldierCommonBase.h"
#include "Game/Geometry.h"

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

Vector3 SoldierCommonAI::fn_801892E0() {
    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateY(forward, m_enemy->GetHomeRotation().y);
    return forward;
}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::Enter() {
    m_ai->field_0x78->field_0x280 = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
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
            m_ai->m_enemy->m_status->fn_8017B61C(
                m_ai->field_0x78->fn_8018D6E4(m_ai->field_0x78->field_0x280), true);
            m_ai->m_timer.Set(5.0f);
            m_ai->m_step++;
        }
        m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
        break;
    case 2:
        if (m_ai->m_timer.IsExpired() || m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
            m_ai->m_timer.Set(5.0f);
            m_ai->m_step++;
        }
        break;
    case 3:
        if (m_ai->m_timer.IsExpired() || m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(
                m_ai->field_0x78->fn_8018D6E4(m_ai->field_0x78->field_0x280), true);
            m_ai->m_timer.Set(5.0f);
            m_ai->m_step--;
        }
        break;
    }
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->fn_8019D278();
    }
}

void EnemyAIState_SoldierCommonAI_WaitAction_Standing::Exit() {}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Enter() {
    m_ai->m_step = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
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
    m_ai->m_enemy->SetDestination(base->field_0x288[index].field_0x0);
}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Update() {
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->fn_8019D278();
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
    case 2: {
        m_ai->m_enemy->m_display->SetRootMotionScale(0.2f);
        const Vector3 &front = m_ai->fn_801892E0();
        if (m_ai->m_turnControl.TurnYawToDirection(front)) {
            m_ai->m_step = 3;
            m_ai->m_enemy->m_status->fn_8017B61C(
                m_ai->field_0x78->fn_8018D6E4(m_ai->field_0x78->field_0x280), true);
            m_ai->m_timer.Set(m_ai->field_0x78->fn_80188DF4(m_ai->field_0x78->fn_80188E04()));
            m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
        }
        break;
    }
    case 3:
        if (m_ai->m_timer.IsExpired()) {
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
            m_ai->m_enemy->SetDestination(base->field_0x288[index].field_0x0);
            m_ai->m_step = 0;
        } else if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(
                m_ai->field_0x78->fn_8018D6E4(m_ai->field_0x78->field_0x280), true);
        }
        break;
    }
}

void EnemyAIState_SoldierCommonAI_WaitAction_Moving::Exit() {
    m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
}
