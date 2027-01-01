/* BkWingSmallAI, the AI of the BK_WINGSMALL enemy, and its Caution, Attack and MoveOnPath states
 * (class names from RTTI); original filename unknown. */
#include "Game/Enemy/AI/BkWingSmallAI.h"
#include "Game/Enemy/BkWingSmall.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Sound/SoundId.h"
#include "Game/Enemy/FlyerCommonBase.h"
#include "Game/Math/MinMax.h"
#include "Game/Enemy/AI/EnemyAIState.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

class EnemyAIState_BkWingSmallAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_BkWingSmallAI_Caution();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingSmallAI_Caution *Instance() {
        static EnemyAIState_BkWingSmallAI_Caution instance;
        return &instance;
    }

    /* 0x4 */ BkWingSmallAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingSmallAI_Caution, 0x8);

EnemyAIState_BkWingSmallAI_Caution::EnemyAIState_BkWingSmallAI_Caution() : m_ai(0) {}

void EnemyAIState_BkWingSmallAI_Caution::SetOwner(EnemyBaseAI *ai) {
    BkWingSmallAI *owner = dynamic_cast<BkWingSmallAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWingSmallAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_BkWingSmallAI_Attack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingSmallAI_Attack *Instance() {
        static EnemyAIState_BkWingSmallAI_Attack instance;
        return &instance;
    }

    /* 0x4 */ BkWingSmallAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingSmallAI_Attack, 0x8);

EnemyAIState_BkWingSmallAI_Attack::EnemyAIState_BkWingSmallAI_Attack() : m_ai(0) {}

void EnemyAIState_BkWingSmallAI_Attack::SetOwner(EnemyBaseAI *ai) {
    BkWingSmallAI *owner = dynamic_cast<BkWingSmallAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWingSmallAI_MoveOnPath : public TEnemyAIState {
  public:
    EnemyAIState_BkWingSmallAI_MoveOnPath();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingSmallAI_MoveOnPath *Instance() {
        static EnemyAIState_BkWingSmallAI_MoveOnPath instance;
        return &instance;
    }

    /* 0x4 */ BkWingSmallAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingSmallAI_MoveOnPath, 0x8);

EnemyAIState_BkWingSmallAI_MoveOnPath::EnemyAIState_BkWingSmallAI_MoveOnPath() : m_ai(0) {}

void EnemyAIState_BkWingSmallAI_MoveOnPath::SetOwner(EnemyBaseAI *ai) {
    BkWingSmallAI *owner = dynamic_cast<BkWingSmallAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

BkWingSmallAI::BkWingSmallAI() {
    m_wing = dynamic_cast<BkWingSmallBase *>(m_enemy->m_display);
}

void BkWingSmallAI::OnWait() {
    if (m_wing->FollowsPath()) {
        m_stateMachine.ChangeState(EnemyAIState_BkWingSmallAI_MoveOnPath::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_FlyerCommonAI_WaitFloating::Instance());
    }
}

void BkWingSmallAI::OnCaution() {
    m_stateMachine.ChangeState(EnemyAIState_BkWingSmallAI_Caution::Instance());
}

void EnemyAIState_BkWingSmallAI_Caution::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_wing->GetCautionMotion(), true);
    m_ai->m_enemy->PlayVoice(SE_EN063_BKFVOICE2);
}

void EnemyAIState_BkWingSmallAI_Caution::Update() {
    m_ai->m_turnControl.TurnToDirection(m_ai->m_targetInfo.GetDirection());
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWingSmallAI_Attack::Instance());
        return;
    }
}

void EnemyAIState_BkWingSmallAI_Caution::Exit() {}

void EnemyAIState_BkWingSmallAI_Attack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_wing->GetAttackMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f) + Vector3(0.0f, 5.0f, 0.0f));
    m_ai->m_enemy->PlaySound(SE_EN061_BKFATTACK);
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_BkWingSmallAI_Attack::Update() {
    float distance = m_ai->m_enemy->GetDistance(m_ai->m_enemy->GetDestination());
    m_ai->m_toDestination = m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition();
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_turnControl.TurnToDirection(m_ai->m_toDestination);
        if (distance < 2.0f || m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_wing->GetWaitMotion(), true);
            if (m_ai->m_wing->FollowsPath()) {
                Vector3 position;
                m_ai->m_wing->GetAttackEndPosition(&position);
                m_ai->m_enemy->SetDestination(position);
            } else {
                m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
            }
            m_ai->m_step++;
        }
        m_ai->m_enemy->GetMovementDelta() +=
            m_ai->m_toDestination.Normalized() *
            MinFloat(m_ai->m_wing->GetAttackSpeed() * m_ai->GetDeltaTime(), distance);
        break;
    case 1:
        if (m_ai->m_turnControl.TurnToDirection(m_ai->m_toDestination)) {
            m_ai->m_timer.Set(3.0f);
            if (m_ai->m_wing->FollowsPath()) {
                m_ai->m_step = 2;
            } else {
                m_ai->m_step = 3;
            }
        }
        break;
    case 2:
        m_ai->m_enemy->GetMovementDelta() += m_ai->m_toDestination.Normalized() *
                                             m_ai->m_enemy->m_parameter->GetMoveSpeed() *
                                             m_ai->GetDeltaTime();
        break;
    case 3:
        if (distance < 2.0f || m_ai->m_timer.IsExpired()) {
            m_ai->OnWait();
        }
        m_ai->m_enemy->GetMovementDelta() +=
            m_ai->m_toDestination.Normalized() *
            MinFloat(m_ai->m_enemy->m_parameter->GetMoveSpeed() * m_ai->GetDeltaTime(), distance);
        break;
    }
}

void EnemyAIState_BkWingSmallAI_Attack::Exit() {}

void EnemyAIState_BkWingSmallAI_MoveOnPath::Enter() {
    m_ai->m_step = 0;
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    FlyerCommonBase *flyer = m_ai->m_flyer;
    flyer->m_rotationBlend = 1.0f;
    flyer->m_rotationBlendRate = 1.0f;
}

void EnemyAIState_BkWingSmallAI_MoveOnPath::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_flyer->IsInAttackSection()) {
            m_ai->m_step++;
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWingSmallAI_Caution::Instance());
        }
        break;
    }
    m_ai->m_flyer->MoveOnPath(m_ai->GetDeltaTime());
}

void EnemyAIState_BkWingSmallAI_MoveOnPath::Exit() {}
