/* EggPierrot::EggPierrotAI and its states (class names from RTTI); original filename unknown. */
#include "Game/Enemy/EggPierrot.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace EggPierrot {

class EnemyAIState_EggPierrotAI_Wait : public TEnemyAIState {
  public:
    EnemyAIState_EggPierrotAI_Wait();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggPierrotAI_Wait *Instance() {
        static EnemyAIState_EggPierrotAI_Wait instance;
        return &instance;
    }

    /* 0x4 */ EggPierrotAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggPierrotAI_Wait, 0x8);

EnemyAIState_EggPierrotAI_Wait::EnemyAIState_EggPierrotAI_Wait() : m_ai(0) {}

void EnemyAIState_EggPierrotAI_Wait::SetOwner(EnemyBaseAI *ai) {
    EggPierrotAI *owner = dynamic_cast<EggPierrotAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_EggPierrotAI_GoHome : public TEnemyAIState {
  public:
    EnemyAIState_EggPierrotAI_GoHome();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggPierrotAI_GoHome *Instance() {
        static EnemyAIState_EggPierrotAI_GoHome instance;
        return &instance;
    }

    /* 0x4 */ EggPierrotAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggPierrotAI_GoHome, 0x8);

EnemyAIState_EggPierrotAI_GoHome::EnemyAIState_EggPierrotAI_GoHome() : m_ai(0) {}

void EnemyAIState_EggPierrotAI_GoHome::SetOwner(EnemyBaseAI *ai) {
    EggPierrotAI *owner = dynamic_cast<EggPierrotAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_EggPierrotAI_Ottoto : public TEnemyAIState {
  public:
    EnemyAIState_EggPierrotAI_Ottoto();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggPierrotAI_Ottoto *Instance() {
        static EnemyAIState_EggPierrotAI_Ottoto instance;
        return &instance;
    }

    /* 0x4 */ EggPierrotAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggPierrotAI_Ottoto, 0x8);

EnemyAIState_EggPierrotAI_Ottoto::EnemyAIState_EggPierrotAI_Ottoto() : m_ai(0) {}

void EnemyAIState_EggPierrotAI_Ottoto::SetOwner(EnemyBaseAI *ai) {
    EggPierrotAI *owner = dynamic_cast<EggPierrotAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_EggPierrotAI_DashAttack : public TEnemyAIState {
  public:
    EnemyAIState_EggPierrotAI_DashAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggPierrotAI_DashAttack *Instance() {
        static EnemyAIState_EggPierrotAI_DashAttack instance;
        return &instance;
    }

    /* 0x4 */ EggPierrotAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggPierrotAI_DashAttack, 0x8);

EnemyAIState_EggPierrotAI_DashAttack::EnemyAIState_EggPierrotAI_DashAttack() : m_ai(0) {}

void EnemyAIState_EggPierrotAI_DashAttack::SetOwner(EnemyBaseAI *ai) {
    EggPierrotAI *owner = dynamic_cast<EggPierrotAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_EggPierrotAI_BakudanAttack : public TEnemyAIState {
  public:
    EnemyAIState_EggPierrotAI_BakudanAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggPierrotAI_BakudanAttack *Instance() {
        static EnemyAIState_EggPierrotAI_BakudanAttack instance;
        return &instance;
    }

    /* 0x4 */ EggPierrotAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggPierrotAI_BakudanAttack, 0x8);

EnemyAIState_EggPierrotAI_BakudanAttack::EnemyAIState_EggPierrotAI_BakudanAttack() : m_ai(0) {}

void EnemyAIState_EggPierrotAI_BakudanAttack::SetOwner(EnemyBaseAI *ai) {
    EggPierrotAI *owner = dynamic_cast<EggPierrotAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EggPierrotAI::EggPierrotAI() {
    m_pierrot = dynamic_cast<EggPierrot *>(m_enemy->m_display);
}

EggPierrotAI::~EggPierrotAI() {}

/* Enters the Ottoto state while IsBallWeak holds (the ball exists and its m_hp is at most 2) and
 * returns to Wait once it no longer does, then runs EnemyBaseAI's version. */
void EggPierrotAI::PreUpdate() {
    if (m_pierrot->IsBallWeak()) {
        if (!m_stateMachine.IsState(EnemyAIState_EggPierrotAI_Ottoto::Instance())) {
            m_stateMachine.ChangeState(EnemyAIState_EggPierrotAI_Ottoto::Instance());
        }
    } else if (m_stateMachine.IsState(EnemyAIState_EggPierrotAI_Ottoto::Instance())) {
        OnWait();
    }
    EnemyBaseAI::PreUpdate();
}

void EggPierrotAI::OnStart() {
    switch (m_pierrot->m_setData.appearType) {
    case EggPierrot::APPEAR_OFFSET:
        m_stateMachine.ChangeState(EnemyAIState_EggPierrotAI_GoHome::Instance());
        break;
    default:
        m_stateMachine.ChangeState(EnemyAIState_EggPierrotAI_Wait::Instance());
        break;
    }
}

void EggPierrotAI::OnWait() {
    m_stateMachine.ChangeState(EnemyAIState_EggPierrotAI_Wait::Instance());
}

void EggPierrotAI::OnAttack() {
    if (m_pierrot->IsBallWeak()) {
        m_stateMachine.ChangeState(EnemyAIState_EggPierrotAI_Ottoto::Instance());
        return;
    }
    if (m_pierrot->m_isTargetInMoveRange) {
        m_stateMachine.ChangeState(EnemyAIState_EggPierrotAI_DashAttack::Instance());
        return;
    }
    m_stateMachine.ChangeState(EnemyAIState_EggPierrotAI_BakudanAttack::Instance());
}

void EnemyAIState_EggPierrotAI_Wait::Enter() {
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
    m_ai->m_step = -1;
}

void EnemyAIState_EggPierrotAI_Wait::Update() {
    if (m_ai->m_enemy->CheckNearestPlayer()) {
        m_ai->OnCaution();
        return;
    }
    switch (m_ai->m_step) {
    case -1:
        if (m_ai->m_enemy->m_status->IsMotionEnd()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), false);
            m_ai->m_step++;
        }
        break;
    case 0:
        if (m_ai->m_enemy->MoveToDestination()) {
            m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->TurnToDesiredYaw() && m_ai->m_enemy->m_status->IsMotionEnd()) {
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

void EnemyAIState_EggPierrotAI_Wait::Exit() {}

void EnemyAIState_EggPierrotAI_GoHome::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), false);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

void EnemyAIState_EggPierrotAI_GoHome::Update() {
    if (m_ai->m_enemy->MoveToDestination()) {
        m_ai->OnWait();
        return;
    }
}

void EnemyAIState_EggPierrotAI_GoHome::Exit() {}

void EnemyAIState_EggPierrotAI_Ottoto::Enter() {
    m_ai->m_enemy->m_status->SetMotion(EggPierrot::MOTION_OTTOTO, true);
    m_ai->m_pierrot->StopBakudan();
    const Vector3 *home = &m_ai->m_enemy->GetHomePosition();
    const Vector3 *position = &m_ai->m_enemy->GetPosition();
    Vector3 target(LerpVector(position, home, 0.2f));
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetRandomPositionAround(target, 5.0f));
    m_ai->m_timer.Set(3.0f);
    m_ai->m_enemy->GetVelocity().Clear();
}

void EnemyAIState_EggPierrotAI_Ottoto::Update() {
    m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
    m_ai->m_enemy->TurnToDesiredYaw();
    Vector3 direction(m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition());
    float speed = m_ai->m_enemy->m_parameter->GetMoveSpeed() * m_ai->m_enemy->GetDeltaTime();
    float distance = direction.Length();
    if (speed > distance) {
        speed = distance;
    }
    direction.Normalize();
    direction *= speed;
    m_ai->m_enemy->GetVelocity() += direction;
    m_ai->m_enemy->GetMovementDelta() +=
        m_ai->m_enemy->GetVelocity() * m_ai->m_enemy->GetDeltaTime();
    if (m_ai->m_timer.IsExpired() ||
        m_ai->m_enemy->GetHorizontalDistance(m_ai->m_enemy->GetDestination()) < 2.0f) {
        m_ai->m_timer.Set(3.0f);
        const Vector3 *home = &m_ai->m_enemy->GetHomePosition();
        const Vector3 *position = &m_ai->m_enemy->GetPosition();
        Vector3 target(LerpVector(position, home, 0.01f));
        m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetRandomPositionAround(target, 5.0f));
    }
}

void EnemyAIState_EggPierrotAI_Ottoto::Exit() {
    m_ai->m_pierrot->StartBakudan();
    m_ai->m_enemy->GetVelocity().Clear();
}

void EnemyAIState_EggPierrotAI_DashAttack::Enter() {
    m_ai->m_pierrot->StopBakudan();
    m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
    m_ai->m_enemy->m_status->SetMotion(EggPierrot::MOTION_DASH_ATTACK, true);
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_EggPierrotAI_DashAttack::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_timer.IsExpired() || m_ai->m_pierrot->MoveToDestination()) {
            m_ai->m_timer.Set(1.0f);
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), false);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->OnWait();
            return;
        }
        if (!m_ai->m_pierrot->m_isTargetInMoveRange) {
            m_ai->OnAttack();
            return;
        }
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
            m_ai->m_enemy->m_status->SetMotion(EggPierrot::MOTION_DASH_ATTACK, true);
            m_ai->m_timer.Set(3.0f);
            m_ai->m_step--;
        }
        break;
    }
}

void EnemyAIState_EggPierrotAI_DashAttack::Exit() {
    m_ai->m_pierrot->StartBakudan();
}

void EnemyAIState_EggPierrotAI_BakudanAttack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(EggPierrot::MOTION_WAIT, false);
    m_ai->m_pierrot->m_canThrowBomb = true;
}

void EnemyAIState_EggPierrotAI_BakudanAttack::Update() {
    m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
    m_ai->m_enemy->TurnToDesiredYaw();
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->OnWait();
        return;
    }

    if (m_ai->m_pierrot->m_isTargetInMoveRange) {
        m_ai->OnAttack();
        return;
    }
}

void EnemyAIState_EggPierrotAI_BakudanAttack::Exit() {
    m_ai->m_pierrot->m_canThrowBomb = false;
}

} // namespace EggPierrot
