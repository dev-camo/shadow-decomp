/* EggPawnAI, the AI of the EGG_PAWN enemy, and its three attack states (class names from RTTI);
 * original filename unknown. */

/* First, because the order of the placeholders among the AI states matters. */
#include "Game/UnkEnemyAIRecords.h"

#include "Game/EggPawnAI.h"
#include "Game/EggPawn.h"
#include "Game/Enemy.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/TEnemyAIState.h"
#include "layout_check.h"

class EnemyAIState_EggPawnAI_DashAttack : public TEnemyAIState {
  public:
    EnemyAIState_EggPawnAI_DashAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggPawnAI_DashAttack *Instance();

    /* 0x4 */ EggPawnAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggPawnAI_DashAttack, 0x8);

EnemyAIState_EggPawnAI_DashAttack::EnemyAIState_EggPawnAI_DashAttack() : m_ai(0) {}

void EnemyAIState_EggPawnAI_DashAttack::SetOwner(EnemyBaseAI *ai) {
    EggPawnAI *owner = dynamic_cast<EggPawnAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggPawnAI_TukiAttack : public TEnemyAIState {
  public:
    EnemyAIState_EggPawnAI_TukiAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggPawnAI_TukiAttack *Instance();

    /* 0x4 */ EggPawnAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggPawnAI_TukiAttack, 0x8);

EnemyAIState_EggPawnAI_TukiAttack::EnemyAIState_EggPawnAI_TukiAttack() : m_ai(0) {}

void EnemyAIState_EggPawnAI_TukiAttack::SetOwner(EnemyBaseAI *ai) {
    EggPawnAI *owner = dynamic_cast<EggPawnAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggPawnAI_WeaponAttack : public TEnemyAIState {
  public:
    EnemyAIState_EggPawnAI_WeaponAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggPawnAI_WeaponAttack *Instance();

    /* 0x4 */ EggPawnAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggPawnAI_WeaponAttack, 0x8);

EnemyAIState_EggPawnAI_WeaponAttack::EnemyAIState_EggPawnAI_WeaponAttack() : m_ai(0) {}

void EnemyAIState_EggPawnAI_WeaponAttack::SetOwner(EnemyBaseAI *ai) {
    EggPawnAI *owner = dynamic_cast<EggPawnAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EggPawnAI::EggPawnAI() {
    m_pawn = dynamic_cast<EggPawnBase *>(m_enemy->m_display);
}

EggPawnAI::~EggPawnAI() {}

void EggPawnAI::OnStart() {
    switch (m_pawn->GetAppearType()) {
    case EggPawnBase::APPEAR_WAIT_ACT:
        if (m_pawn->GetWaitActMoveType() == WAIT_ACT_MOVE_STAND) {
            m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
        } else {
            m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Instance());
        }
        break;
    case EggPawnBase::APPEAR_OFFSET:
    case EggPawnBase::APPEAR_WARP:
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_ReturnHome::Instance());
        break;
    case EggPawnBase::APPEAR_DASH:
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_ReturnHomeDash::Instance());
        break;
    default:
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
        break;
    }
}

void EggPawnAI::OnWait() {
    if (m_pawn->GetWaitActMoveType() == WAIT_ACT_MOVE_STAND) {
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Instance());
    }
}

EnemyAIState_EggPawnAI_DashAttack *EnemyAIState_EggPawnAI_DashAttack::Instance() {
    static EnemyAIState_EggPawnAI_DashAttack instance;
    return &instance;
}

EnemyAIState_EggPawnAI_TukiAttack *EnemyAIState_EggPawnAI_TukiAttack::Instance() {
    static EnemyAIState_EggPawnAI_TukiAttack instance;
    return &instance;
}

EnemyAIState_EggPawnAI_WeaponAttack *EnemyAIState_EggPawnAI_WeaponAttack::Instance() {
    static EnemyAIState_EggPawnAI_WeaponAttack instance;
    return &instance;
}

void EggPawnAI::OnAttack() {
    switch (m_pawn->GetWeaponType()) {
    case EggPawnBase::WEAPON_NONE:
        m_stateMachine.ChangeState(EnemyAIState_EggPawnAI_DashAttack::Instance());
        break;
    case EggPawnBase::WEAPON_LANCE:
        m_stateMachine.ChangeState(EnemyAIState_EggPawnAI_TukiAttack::Instance());
        break;
    default:
        m_stateMachine.ChangeState(EnemyAIState_EggPawnAI_WeaponAttack::Instance());
        break;
    }
}

void EnemyAIState_EggPawnAI_DashAttack::Enter() {
    if (m_ai->m_pawn->HasShield()) {
        m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_YARI_ATTACK_SHIELD, true);
    } else {
        m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_YARI_ATTACK, true);
    }
    m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_EggPawnAI_DashAttack::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_timer.IsExpired() || m_ai->m_pawn->MoveToDestination()) {
            m_ai->m_timer.Set(1.0f);
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->OnWait();
        } else if (m_ai->m_timer.IsExpired()) {
            m_ai->m_timer.Set(3.0f);
            m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
            if (m_ai->m_pawn->HasShield()) {
                m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_YARI_ATTACK_SHIELD, true);
            } else {
                m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_YARI_ATTACK, true);
            }
            m_ai->m_step--;
        }
        break;
    }
}

void EnemyAIState_EggPawnAI_DashAttack::Exit() {}

void EnemyAIState_EggPawnAI_TukiAttack::Enter() {
    if (m_ai->m_pawn->HasShield()) {
        m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_YARI_ATTACK_SHIELD, true);
    } else {
        m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_YARI_ATTACK, true);
    }
    m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_EggPawnAI_TukiAttack::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_timer.IsExpired() || m_ai->m_targetInfo.GetDistanceXZ() < 15.0f ||
            m_ai->m_pawn->MoveToDestination()) {
            m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_TUKI_ATTACK, true);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_timer.Set(1.0f);
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
            m_ai->m_step++;
        }
        break;
    case 2:
        if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->OnWait();
        } else if (m_ai->m_timer.IsExpired()) {
            m_ai->m_timer.Set(3.0f);
            m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
            if (m_ai->m_pawn->HasShield()) {
                m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_YARI_ATTACK_SHIELD, true);
            } else {
                m_ai->m_enemy->m_status->SetMotion(EggPawnBase::MOTION_YARI_ATTACK, true);
            }
            m_ai->m_step = 0;
        }
        break;
    }
}

void EnemyAIState_EggPawnAI_TukiAttack::Exit() {}

void EnemyAIState_EggPawnAI_WeaponAttack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_pawn->GetAttackMotion(), true);
    m_ai->m_step = 0;
}

void EnemyAIState_EggPawnAI_WeaponAttack::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_pawn->GetMoveMotion(), true);
            m_ai->m_enemy->SetDestination(
                m_ai->m_pawn->GetRandomPositionAround(m_ai->m_enemy->GetPosition(), 30.0f));
            m_ai->m_timer.Set(2.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->OnWait();
        } else if (m_ai->m_pawn->MoveToDestination() || m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
            m_ai->m_step++;
        }
        break;
    case 2:
        if (m_ai->m_pawn->TurnToDesiredYaw()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_pawn->GetAttackMotion(), true);
            m_ai->m_step = 0;
        }
        break;
    }
}

void EnemyAIState_EggPawnAI_WeaponAttack::Exit() {}
