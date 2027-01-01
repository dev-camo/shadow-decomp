/* BkWormAI, the AI of the BK_WORM enemy, and its WaitAppear, Appear, WaitStanding, Attack,
 * AfterAttack and Move states (class names from RTTI); original filename unknown. */
#include "Game/Enemy/AI/BkWormAI.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Enemy/BkWorm.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Math/Random.h"
#include "Game/Enemy/AI/EnemyAIState.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

class EnemyAIState_BkWormAI_WaitAppear : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_WaitAppear();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_WaitAppear *Instance() {
        static EnemyAIState_BkWormAI_WaitAppear instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_WaitAppear, 0x8);

EnemyAIState_BkWormAI_WaitAppear::EnemyAIState_BkWormAI_WaitAppear() : m_ai(0) {}

void EnemyAIState_BkWormAI_WaitAppear::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_Appear : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_Appear();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_Appear *Instance() {
        static EnemyAIState_BkWormAI_Appear instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_Appear, 0x8);

EnemyAIState_BkWormAI_Appear::EnemyAIState_BkWormAI_Appear() : m_ai(0) {}

void EnemyAIState_BkWormAI_Appear::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_WaitStanding : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_WaitStanding();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_WaitStanding *Instance() {
        static EnemyAIState_BkWormAI_WaitStanding instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_WaitStanding, 0x8);

EnemyAIState_BkWormAI_WaitStanding::EnemyAIState_BkWormAI_WaitStanding() : m_ai(0) {}

void EnemyAIState_BkWormAI_WaitStanding::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_Attack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_Attack *Instance() {
        static EnemyAIState_BkWormAI_Attack instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_Attack, 0x8);

EnemyAIState_BkWormAI_Attack::EnemyAIState_BkWormAI_Attack() : m_ai(0) {}

void EnemyAIState_BkWormAI_Attack::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_AfterAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_AfterAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_AfterAttack *Instance() {
        static EnemyAIState_BkWormAI_AfterAttack instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_AfterAttack, 0x8);

EnemyAIState_BkWormAI_AfterAttack::EnemyAIState_BkWormAI_AfterAttack() : m_ai(0) {}

void EnemyAIState_BkWormAI_AfterAttack::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_Move : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_Move();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_Move *Instance() {
        static EnemyAIState_BkWormAI_Move instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_Move, 0x8);

EnemyAIState_BkWormAI_Move::EnemyAIState_BkWormAI_Move() : m_ai(0) {}

void EnemyAIState_BkWormAI_Move::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

BkWormAI::BkWormAI() {
    m_worm = dynamic_cast<BkWormBase *>(m_enemy->m_display);
    m_waitToAppear = true;
}

void BkWormAI::OnStart() {
    m_enemy->m_status->SetMotion(BkWormBase::MOTION_WAIT_APPEAR, true);
    m_stateMachine.ChangeState(EnemyAIState_BkWormAI_WaitAppear::Instance());
}

void BkWormAI::OnWait() {
    if (m_waitToAppear) {
        m_stateMachine.ChangeState(EnemyAIState_BkWormAI_WaitAppear::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_BkWormAI_WaitStanding::Instance());
    }
}

void BkWormAI::OnDefeat() {
    m_enemy->m_display->PlayDeathEffect();
    m_enemy->m_set->RequestFinish();
}

void BkWormAI::ChooseMoveTarget(Vector3 *out) {
    Vector3 offset(m_enemy->GetHomePosition() - m_enemy->GetPosition());
    offset.y = 0.0f;
    if (offset.Length() < m_enemy->GetMoveRange() - 50.0f) {
        *out = m_enemy->GetPosition() +
               RotateY(Vector3(0.0f, 0.0f, 50.0f), RandomRange(0.0f, DegreesToRadians(360.0f)));
    } else {
        offset.Normalize();
        offset *= 50.0f;
        *out = m_enemy->GetPosition() + RotateY(offset, RandomRange(0.0f, DegreesToRadians(90.0f)) -
                                                            DegreesToRadians(45.0f));
    }
}

void EnemyAIState_BkWormAI_WaitAppear::Enter() {
    BkWormAI *ai = m_ai;
    ai->m_enemy->m_status->SetHidden(true);
    ai->m_enemy->m_status->SetAttackAndDamageEnabled(false, false);
    ai->m_enemy->m_status->SetTargetsEnabled(false);
    m_ai->m_waitToAppear = true;
    m_ai->m_timer.Set(m_ai->m_worm->GetIntervalSec());
    m_ai->m_step = 0;
}

void EnemyAIState_BkWormAI_WaitAppear::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition()) && m_ai->m_timer.IsExpired()) {
            m_ai->m_worm->PlayHoleEffect(m_ai->m_enemy->GetPosition(), BkWormBase::HOLE_APPEAR);
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWormAI_Appear::Instance());
            return;
        }
        break;
    }
}

void EnemyAIState_BkWormAI_WaitAppear::Exit() {}

void EnemyAIState_BkWormAI_Appear::Enter() {
    BkWormAI *ai = m_ai;
    ai->m_enemy->m_status->SetHidden(false);
    ai->m_enemy->m_status->SetAttackAndDamageEnabled(true, true);
    ai->m_enemy->m_status->SetTargetsEnabled(true);
    EnemyMotion *motion = m_ai->m_enemy->m_display->GetMotion();
    motion->m_enabled = true;
    m_ai->m_waitToAppear = false;
    m_ai->m_enemy->m_status->SetMotion(BkWormBase::MOTION_APPEAR, true);
    m_ai->m_enemy->GetRotation().y =
        -m_ai->m_enemy->GetDirectionYaw(m_ai->m_targetInfo.GetDirection());
}

void EnemyAIState_BkWormAI_Appear::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWormAI_WaitStanding::Instance());
        return;
    }
}

void EnemyAIState_BkWormAI_Appear::Exit() {}

void EnemyAIState_BkWormAI_WaitStanding::Enter() {
    float time = RandomRange(1.0f, 3.0f);
    m_ai->m_timer.Set(time);
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
}

void EnemyAIState_BkWormAI_WaitStanding::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (m_ai->m_timer.IsExpired()) {
        m_ai->m_attacksLeft = m_ai->m_worm->m_setData.attackTimes;
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWormAI_Attack::Instance());
        return;
    }
}

void EnemyAIState_BkWormAI_WaitStanding::Exit() {}

void EnemyAIState_BkWormAI_Attack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(BkWormBase::MOTION_ATTACK, true);
}

void EnemyAIState_BkWormAI_Attack::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWormAI_AfterAttack::Instance());
        return;
    }
}

void EnemyAIState_BkWormAI_Attack::Exit() {}

void EnemyAIState_BkWormAI_AfterAttack::Enter() {
    float time = RandomRange(0.8f, 1.2f);
    m_ai->m_timer.Set(time);
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
}

void EnemyAIState_BkWormAI_AfterAttack::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (m_ai->m_timer.IsExpired()) {
        if (--m_ai->m_attacksLeft < 1) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWormAI_Move::Instance());
        } else {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWormAI_Attack::Instance());
        }
        return;
    }
}

void EnemyAIState_BkWormAI_AfterAttack::Exit() {}

void EnemyAIState_BkWormAI_Move::Enter() {
    m_ai->m_stateMachine.Lock();
    float time = RandomRange(0.8f, 1.2f);
    m_ai->m_timer.Set(time);
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
    Vector3 target;
    m_ai->ChooseMoveTarget(&target);
    m_ai->m_enemy->SetDestination(target);
    m_ai->m_step = 0;
}

void EnemyAIState_BkWormAI_Move::Update() {
    Vector3 direction(m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition());
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_turnControl.TurnYawToDirection(direction)) {
            m_ai->m_enemy->m_status->SetMotion(BkWormBase::MOTION_MOVE, true);
            m_ai->m_worm->PlayHoleEffect(m_ai->m_enemy->GetDestination(), BkWormBase::HOLE_MOVE);
            m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(true, false);
            m_ai->m_enemy->m_status->SetTargetsEnabled(false);
            m_ai->m_waitToAppear = true;
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            Vector3 position;
            m_ai->m_enemy->GetRandomPositionNearHome(&position, -1.0f);
            m_ai->m_enemy->SetDestination(position);
            /* The destination address is taken before the position lookup. */
            const Vector3 &target = m_ai->m_enemy->GetDestination();
            Vector3 &current = m_ai->m_enemy->GetPosition();
            current = target;
            m_ai->m_worm->StopHoleEffect(BkWormBase::HOLE_MOVE);
            m_ai->m_stateMachine.Unlock();
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWormAI_WaitAppear::Instance());
        }
        break;
    }
}

void EnemyAIState_BkWormAI_Move::Exit() {
    m_ai->m_stateMachine.Unlock();
}
