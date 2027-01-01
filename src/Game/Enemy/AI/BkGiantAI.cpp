/* BkGiant::BkGiantAI and its states (class names from RTTI); original filename unknown. */
#include "Game/Enemy/AI/BkGiantAI.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Enemy/BkGiant.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Enemy/EnemyWeapon.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"
#include <cmath>

namespace BkGiant {

class EnemyAIState_BkGiantAI_ChaseTarget : public TEnemyAIState {
  public:
    EnemyAIState_BkGiantAI_ChaseTarget();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkGiantAI_ChaseTarget *Instance() {
        static EnemyAIState_BkGiantAI_ChaseTarget instance;
        return &instance;
    }

    /* 0x4 */ BkGiantAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkGiantAI_ChaseTarget, 0x8);

EnemyAIState_BkGiantAI_ChaseTarget::EnemyAIState_BkGiantAI_ChaseTarget() : m_ai(0) {}

void EnemyAIState_BkGiantAI_ChaseTarget::SetOwner(EnemyBaseAI *ai) {
    BkGiantAI *owner = dynamic_cast<BkGiantAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkGiantAI_StickAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkGiantAI_StickAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkGiantAI_StickAttack *Instance() {
        static EnemyAIState_BkGiantAI_StickAttack instance;
        return &instance;
    }

    /* 0x4 */ BkGiantAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkGiantAI_StickAttack, 0x8);

EnemyAIState_BkGiantAI_StickAttack::EnemyAIState_BkGiantAI_StickAttack() : m_ai(0) {}

void EnemyAIState_BkGiantAI_StickAttack::SetOwner(EnemyBaseAI *ai) {
    BkGiantAI *owner = dynamic_cast<BkGiantAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkGiantAI_GunAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkGiantAI_GunAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkGiantAI_GunAttack *Instance() {
        static EnemyAIState_BkGiantAI_GunAttack instance;
        return &instance;
    }

    /* 0x4 */ BkGiantAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkGiantAI_GunAttack, 0x8);

EnemyAIState_BkGiantAI_GunAttack::EnemyAIState_BkGiantAI_GunAttack() : m_ai(0) {}

void EnemyAIState_BkGiantAI_GunAttack::SetOwner(EnemyBaseAI *ai) {
    BkGiantAI *owner = dynamic_cast<BkGiantAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkGiantAI_RejectAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkGiantAI_RejectAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkGiantAI_RejectAttack *Instance() {
        static EnemyAIState_BkGiantAI_RejectAttack instance;
        return &instance;
    }

    /* 0x4 */ BkGiantAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkGiantAI_RejectAttack, 0x8);

EnemyAIState_BkGiantAI_RejectAttack::EnemyAIState_BkGiantAI_RejectAttack() : m_ai(0) {}

void EnemyAIState_BkGiantAI_RejectAttack::SetOwner(EnemyBaseAI *ai) {
    BkGiantAI *owner = dynamic_cast<BkGiantAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

BkGiantAI::BkGiantAI() {
    m_giant = dynamic_cast<BkGiant *>(m_enemy->m_display);
}

BkGiantAI::~BkGiantAI() {}

/* After EnemyBaseAI's version: three counted hits (m_hitCount) start the RejectAttack state. */
void BkGiantAI::PreUpdate() {
    EnemyBaseAI::PreUpdate();
    BkGiant *giant = m_giant;
    if (giant->m_hitCount >= 3) {
        giant->m_hitCount = 0;
        m_stateMachine.ChangeState(EnemyAIState_BkGiantAI_RejectAttack::Instance());
    }
}

void BkGiantAI::OnStart() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
}

void BkGiantAI::OnWait() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

/* The BIG_BARREL weapon shoots; the others close in first. */
void BkGiantAI::OnAttack() {
    if (m_giant->m_setData.weaponType == BkGiant::WEAPON_BIG_BARREL) {
        m_stateMachine.ChangeState(EnemyAIState_BkGiantAI_GunAttack::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_BkGiantAI_ChaseTarget::Instance());
    }
}

void BkGiantAI::OnGuard() {
    if (m_enemy->m_status->GetStatusFlags()->Test(EnemyStatFunc::BIT_WAIT_FINISH_DAMAGED)) {
        m_stateMachine.Unlock();
    }
    EnemyBaseAI::OnGuard();
}

void EnemyAIState_BkGiantAI_ChaseTarget::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->GetTargetPosition());
    m_ai->m_timer.Set(3.0f);
}

void EnemyAIState_BkGiantAI_ChaseTarget::Update() {
    m_ai->m_enemy->SetDestination(m_ai->GetTargetPosition());
    m_ai->m_enemy->MoveToDestination();
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        return;
    }

    if (m_ai->m_targetInfo.GetDistanceXZ() < 30.0f) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkGiantAI_StickAttack::Instance());
        return;
    }

    if (m_ai->m_timer.IsExpired()) {
        m_ai->OnWait();
        return;
    }
}

void EnemyAIState_BkGiantAI_ChaseTarget::Exit() {}

void EnemyAIState_BkGiantAI_StickAttack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
    if (m_ai->m_giant->m_weapon) {
        m_ai->m_giant->m_weapon->StartStickAttack();
    }
}

void EnemyAIState_BkGiantAI_StickAttack::Update() {
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->OnWait();
        return;
    }

    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        if (m_ai->m_targetInfo.GetDistanceXZ() > 30.0f) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkGiantAI_ChaseTarget::Instance());
            return;
        }

        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
    }
}

void EnemyAIState_BkGiantAI_StickAttack::Exit() {
    if (m_ai->m_giant->m_weapon) {
        m_ai->m_giant->m_weapon->EndStickAttack();
    }
}

void EnemyAIState_BkGiantAI_GunAttack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_timer.Set(1.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_BkGiantAI_GunAttack::Update() {
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
        if (m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection()) ||
            m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
            m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
            m_ai->m_timer.Set(3.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_timer.IsExpired() ||
            (m_ai->m_enemy->m_status->IsMotionEnd() &&
             std::fabs(m_ai->m_targetInfo.GetYawError()) > DegreesToRadians(30.0f))) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
            m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step--;
            return;
        }
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
        }
        break;
    }
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        return;
    }
}

void EnemyAIState_BkGiantAI_GunAttack::Exit() {
    m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
}

void EnemyAIState_BkGiantAI_RejectAttack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(BkGiant::MOTION_REJECT_ATTACK, true);
    m_ai->m_step = 0;
    if (m_ai->m_giant->m_weapon) {
        m_ai->m_giant->m_weapon->StartStickAttack();
    }
}

void EnemyAIState_BkGiantAI_RejectAttack::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_timer.Set(1.0f);
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_stateMachine.ReturnToPreviousState();
        }
        break;
    }
}

void EnemyAIState_BkGiantAI_RejectAttack::Exit() {
    if (m_ai->m_giant->m_weapon) {
        m_ai->m_giant->m_weapon->EndStickAttack();
    }
}

} // namespace BkGiant
