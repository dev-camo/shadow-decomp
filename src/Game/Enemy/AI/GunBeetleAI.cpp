/* GunBeetleAI, the AI of the GUN_BEETLE enemy, and its Attack and Caution states (class names
 * from RTTI); original filename unknown. */
#include "Game/Enemy/AI/GunBeetleAI.h"
#include "Game/Enemy/GunBeetle.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/AI/TEnemyAIState.h"
#include "layout_check.h"

class EnemyAIState_GunBeetleAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_GunBeetleAI_Caution();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBeetleAI_Caution *Instance() {
        static EnemyAIState_GunBeetleAI_Caution instance;
        return &instance;
    }

    /* 0x4 */ GunBeetleAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBeetleAI_Caution, 0x8);

class EnemyAIState_GunBeetleAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_GunBeetleAI_Attack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBeetleAI_Attack *Instance() {
        static EnemyAIState_GunBeetleAI_Attack instance;
        return &instance;
    }

    /* 0x4 */ GunBeetleAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBeetleAI_Attack, 0x8);

EnemyAIState_GunBeetleAI_Caution::EnemyAIState_GunBeetleAI_Caution() : m_ai(0) {}

void EnemyAIState_GunBeetleAI_Caution::SetOwner(EnemyBaseAI *ai) {
    GunBeetleAI *owner = dynamic_cast<GunBeetleAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

EnemyAIState_GunBeetleAI_Attack::EnemyAIState_GunBeetleAI_Attack() : m_ai(0) {}

void EnemyAIState_GunBeetleAI_Attack::SetOwner(EnemyBaseAI *ai) {
    GunBeetleAI *owner = dynamic_cast<GunBeetleAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

GunBeetleAI::GunBeetleAI() {
    m_beetle = dynamic_cast<GunBeetleBase *>(m_enemy->m_display);
}

void GunBeetleAI::OnWait() {
    if (m_beetle->FollowsPath()) {
        m_stateMachine.ChangeState(EnemyAIState_FlyerCommonAI_MoveOnPath::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_FlyerCommonAI_WaitFloating::Instance());
    }
}

void GunBeetleAI::OnCaution() {
    m_stateMachine.ChangeState(EnemyAIState_GunBeetleAI_Caution::Instance());
}

void EnemyAIState_GunBeetleAI_Caution::Enter() {
    m_ai->m_timer.Set(1.0f);
}

void EnemyAIState_GunBeetleAI_Caution::Update() {
    Vector3 direction(m_ai->m_targetInfo.GetDirection());
    direction.y += 10.0f;
    m_ai->m_turnControl.TurnToDirection(direction);
    if (m_ai->m_timer.IsExpired()) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunBeetleAI_Attack::Instance());
    }
}

void EnemyAIState_GunBeetleAI_Caution::Exit() {}

void EnemyAIState_GunBeetleAI_Attack::Enter() {
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
    m_ai->m_beetle->StartAttack();
}

void EnemyAIState_GunBeetleAI_Attack::Update() {
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_FlyerCommonAI_WaitFloating::Instance());
    } else {
        Vector3 direction(m_ai->m_targetInfo.GetDirection());
        direction.y += 10.0f;
        m_ai->m_turnControl.TurnToDirection(direction);
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_GunBeetleAI_Caution::Instance());
        }
    }
}

void EnemyAIState_GunBeetleAI_Attack::Exit() {
    m_ai->m_beetle->StopAttack();
}
