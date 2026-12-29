/* GunBigfoot::GunBigfootAI and its states (class names from RTTI); original filename unknown. */
#include "Game/GunBigfootAI.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/GunBigfoot.h"
#include "Game/SharedConstants.h"
#include "Game/Geometry.h"
#include "layout_check.h"
#include <cmath>

namespace GunBigfoot {

class EnemyAIState_GunBigfootAI_WaitCrouching : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_WaitCrouching();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_WaitCrouching *Instance() {
        static EnemyAIState_GunBigfootAI_WaitCrouching instance;
        return &instance;
    }

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_WaitCrouching, 0x8);

EnemyAIState_GunBigfootAI_WaitCrouching::EnemyAIState_GunBigfootAI_WaitCrouching() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_WaitCrouching::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunBigfootAI_WaitHovering : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_WaitHovering();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_WaitHovering *Instance() {
        static EnemyAIState_GunBigfootAI_WaitHovering instance;
        return &instance;
    }

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_WaitHovering, 0x8);

EnemyAIState_GunBigfootAI_WaitHovering::EnemyAIState_GunBigfootAI_WaitHovering() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_WaitHovering::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunBigfootAI_WaitActAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_WaitActAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_WaitActAttack *Instance() {
        static EnemyAIState_GunBigfootAI_WaitActAttack instance;
        return &instance;
    }

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_WaitActAttack, 0x8);

EnemyAIState_GunBigfootAI_WaitActAttack::EnemyAIState_GunBigfootAI_WaitActAttack() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_WaitActAttack::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunBigfootAI_GunAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_GunAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_GunAttack *Instance() {
        static EnemyAIState_GunBigfootAI_GunAttack instance;
        return &instance;
    }

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_GunAttack, 0x8);

EnemyAIState_GunBigfootAI_GunAttack::EnemyAIState_GunBigfootAI_GunAttack() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_GunAttack::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunBigfootAI_HoverAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_HoverAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_HoverAttack *Instance() {
        static EnemyAIState_GunBigfootAI_HoverAttack instance;
        return &instance;
    }

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_HoverAttack, 0x8);

EnemyAIState_GunBigfootAI_HoverAttack::EnemyAIState_GunBigfootAI_HoverAttack() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_HoverAttack::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

GunBigfootAI::GunBigfootAI() {
    m_bigfoot = dynamic_cast<GunBigfoot *>(m_enemy->m_display);
    m_hoverSwingDir = m_enemy->m_registrationId & 1;
    m_hoverSwingOffset = 0.0f;
}

GunBigfootAI::~GunBigfootAI() {}

void GunBigfootAI::fn_8019D4D8() {
    switch (m_bigfoot->m_setData.appearType) {
    case GunBigfoot::APPEAR_WAIT_CROUCH:
        m_stateMachine.ChangeState(EnemyAIState_GunBigfootAI_WaitCrouching::Instance());
        break;
    case GunBigfoot::APPEAR_HOVERING:
    case GunBigfoot::APPEAR_ZUTTO_HOVERING:
        m_stateMachine.ChangeState(EnemyAIState_GunBigfootAI_WaitHovering::Instance());
        break;
    case GunBigfoot::APPEAR_DROP:
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        break;
    case GunBigfoot::APPEAR_ACT_ATTACKING:
        m_stateMachine.ChangeState(EnemyAIState_GunBigfootAI_WaitActAttack::Instance());
        break;
    }
}

void GunBigfootAI::fn_8019D428() {
    if (m_bigfoot->m_hovering) {
        m_stateMachine.ChangeState(EnemyAIState_GunBigfootAI_WaitHovering::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
    }
}

void GunBigfootAI::fn_8019D1C8() {
    if (m_bigfoot->m_hovering) {
        m_stateMachine.ChangeState(EnemyAIState_GunBigfootAI_HoverAttack::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_GunBigfootAI_GunAttack::Instance());
    }
}

void EnemyAIState_GunBigfootAI_WaitCrouching::Enter() {
    m_ai->m_enemy->m_status->SetMotion(GunBigfoot::MOTION_WAIT_CROUCHING, true);
    m_ai->m_step = 0;
}

void EnemyAIState_GunBigfootAI_WaitCrouching::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->m_enemy->m_status->SetMotion(GunBigfoot::MOTION_STAND_UP, true);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->fn_8019D1C8();
        }
        break;
    }
}

void EnemyAIState_GunBigfootAI_WaitCrouching::Exit() {}

void EnemyAIState_GunBigfootAI_WaitHovering::Enter() {
    m_ai->m_enemy->m_status->SetMotion(GunBigfoot::MOTION_WAIT_HOVERING, true);
    m_ai->m_step = 0;
}

void EnemyAIState_GunBigfootAI_WaitHovering::Update() {
    switch (m_ai->m_step) {
    case 0: {
        m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
        m_ai->m_enemy->TurnToDesiredYaw();
        float amplitude = m_ai->m_bigfoot->m_setData.offsetY;
        if (amplitude > 0.1f) {
            float step = 20.0f * m_ai->GetDeltaTime();
            if (m_ai->m_hoverSwingDir) {
                float phase = m_ai->m_hoverSwingOffset + step;
                m_ai->m_hoverSwingOffset = phase;
                if (phase > amplitude) {
                    m_ai->m_hoverSwingDir = false;
                }
            } else {
                float phase = m_ai->m_hoverSwingOffset - step;
                m_ai->m_hoverSwingOffset = phase;
                if (phase < -amplitude) {
                    m_ai->m_hoverSwingDir = true;
                }
            }
            Vector3 offset = m_ai->m_enemy->GetHomePosition() - m_ai->m_enemy->GetPosition();
            float sway = amplitude * std::sin(0.5f * m_ai->m_hoverSwingOffset * g_pi / amplitude);
            offset -= RotateY(Vector3(sway, 0.0f, 0.0f), m_ai->m_enemy->GetHomeRotation().y);
            if (offset.Length() > 2.0f * step) {
                offset.Normalize();
                offset *= step;
            }
            m_ai->m_enemy->GetMovementDelta() += offset;
        }
        if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            if (m_ai->m_bigfoot->m_setData.appearType == GunBigfoot::APPEAR_HOVERING) {
                m_ai->m_enemy->m_status->SetMotion(GunBigfoot::MOTION_HOVER_END, true);
                m_ai->m_bigfoot->m_hovering = false;
                m_ai->m_step++;
            } else {
                m_ai->fn_8019D1C8();
            }
        }
        break;
    }
    case 1:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->fn_8019D1C8();
        }
        break;
    }
}

void EnemyAIState_GunBigfootAI_WaitHovering::Exit() {}

void EnemyAIState_GunBigfootAI_WaitActAttack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_bigfoot->GetAttackMotion(), true);
    m_ai->m_step = 0;
}

void EnemyAIState_GunBigfootAI_WaitActAttack::Update() {
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->fn_8019D1C8();
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
            m_ai->m_enemy->SetDestination(
                m_ai->m_enemy->GetRandomPositionAround(m_ai->m_enemy->GetPosition(), 30.0f));
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->MoveToDestination()) {
            m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
            m_ai->m_step++;
        }
        break;
    case 2:
        if (m_ai->m_enemy->TurnToDesiredYaw()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
            m_ai->m_step = 0;
        }
        break;
    }
}

void EnemyAIState_GunBigfootAI_WaitActAttack::Exit() {}

void EnemyAIState_GunBigfootAI_GunAttack::Enter() {
    m_ai->m_bigfoot->ResetMissileSlot();
    m_ai->m_step = -1;
}

void EnemyAIState_GunBigfootAI_GunAttack::Update() {
    m_ai->m_bigfoot->SetAimPosition(m_ai->GetTargetPosition() +
                                    RotateY(Vector3(0.0f, 0.0f, -20.0f), m_ai->GetTargetYaw()));
    switch (m_ai->m_step) {
    case -1:
        if (m_ai->m_enemy->m_status->IsMotionEnd()) {
            m_ai->m_bigfoot->m_aiming = true;
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_bigfoot->GetAttackMotion(), true);
            m_ai->m_step = 0;
        }
        break;
    case 0:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
            m_ai->m_timer.Set(2.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->fn_8019D428();
        } else if (m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
            m_ai->m_step++;
        }
        break;
    case 2:
        if (m_ai->m_enemy->TurnToDesiredYaw()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
            m_ai->m_step = 0;
        }
        break;
    }
}

void EnemyAIState_GunBigfootAI_GunAttack::Exit() {
    m_ai->m_bigfoot->m_aiming = false;
}

void EnemyAIState_GunBigfootAI_HoverAttack::Enter() {
    m_ai->m_bigfoot->m_aiming = true;
    m_ai->m_timer.Set(1.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_GunBigfootAI_HoverAttack::Update() {
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->fn_8019D428();
        return;
    }
    switch (m_ai->m_step) {
    case 0: {
        m_ai->m_bigfoot->SetAimPosition(m_ai->GetAimPosition(-1.0f) +
                                        RotateY(Vector3(0.0f, 0.0f, -20.0f), m_ai->GetTargetYaw()));
        Vector3 target(m_ai->m_targetInfo.GetDirection());
        m_ai->m_turnControl.TurnYawToDirection(target);
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_timer.Set(2.0f);
            m_ai->m_enemy->m_status->SetMotion(GunBigfoot::MOTION_HOVER_ATTACK, true);
            m_ai->m_bigfoot->ResetMissileSlot();
            m_ai->m_step++;
        }
        break;
    }
    case 1: {
        float ratio = m_ai->m_timer.GetRatio();
        m_ai->m_bigfoot->SetAimPosition(
            m_ai->GetAimPosition(-1.0f) +
            RotateY(Vector3(0.0f, 0.0f, -20.0f * ratio), m_ai->GetTargetYaw()));
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(GunBigfoot::MOTION_WAIT_HOVERING, true);
            m_ai->m_enemy->SetDestination(
                m_ai->m_enemy->GetRandomPositionAround(m_ai->m_enemy->GetPosition(), 30.0f));
            m_ai->m_step++;
        }
        break;
    }
    case 2: {
        m_ai->m_bigfoot->SetAimPosition(m_ai->GetAimPosition(-1.0f) +
                                        RotateY(Vector3(0.0f, 0.0f, -20.0f), m_ai->GetTargetYaw()));
        Vector3 target(m_ai->m_targetInfo.GetDirection());
        m_ai->m_turnControl.TurnYawToDirection(target);
        if (m_ai->m_enemy->GetHorizontalDistance(m_ai->m_enemy->GetDestination()) < 2.0f) {
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step = 0;
        } else {
            Vector3 direction = m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition();
            float speed =
                m_ai->m_enemy->m_parameter->GetMoveSpeed() * m_ai->m_enemy->GetDeltaTime();
            float distance = direction.Length();
            if (speed > distance) {
                speed = distance;
            }
            direction.Normalize();
            direction *= speed;
            m_ai->m_enemy->GetMovementDelta() += direction;
        }
        break;
    }
    }
}

void EnemyAIState_GunBigfootAI_HoverAttack::Exit() {
    m_ai->m_bigfoot->m_aiming = false;
}

} // namespace GunBigfoot
