/* GunRobotAI, the AI of the GUN_ROBOT enemy, and its WeaponAttack state (class names from RTTI);
 * original filename unknown. */

/* First, because the order of the placeholders among the AI states matters. */
#include "Game/UnkEnemyAIRecords.h"

#include "Game/GunRobotAI.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/GunRobot.h"
#include "Game/TEnemyAIState.h"
#include "layout_check.h"

class EnemyAIState_GunRobotAI_WeaponAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunRobotAI_WeaponAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunRobotAI_WeaponAttack *Instance();

    /* 0x4 */ GunRobotAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunRobotAI_WeaponAttack, 0x8);

EnemyAIState_GunRobotAI_WeaponAttack::EnemyAIState_GunRobotAI_WeaponAttack() : m_ai(0) {}

void EnemyAIState_GunRobotAI_WeaponAttack::SetOwner(EnemyBaseAI *ai) {
    GunRobotAI *owner = dynamic_cast<GunRobotAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

GunRobotAI::GunRobotAI() {
    m_robot = dynamic_cast<GunRobot *>(m_enemy->m_display);
}

GunRobotAI::~GunRobotAI() {}

void GunRobotAI::fn_8019D4D8() {
    switch (m_robot->GetAppearType()) {
    case GunRobot::APPEAR_WAIT_ACT:
        if (m_robot->GetWaitActMoveType() == WAIT_ACT_MOVE_STAND) {
            m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
        } else {
            m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Instance());
        }
        break;
    case GunRobot::APPEAR_WARP:
    case GunRobot::APPEAR_OFFSET:
    case GunRobot::APPEAR_XXX:
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_ReturnHome::Instance());
        break;
    default:
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
        break;
    }
}

void GunRobotAI::fn_8019D428() {
    if (m_robot->GetWaitActMoveType() == WAIT_ACT_MOVE_STAND) {
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Instance());
    }
}

void GunRobotAI::fn_8019D278() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Caution::Instance());
}

EnemyAIState_GunRobotAI_WeaponAttack *EnemyAIState_GunRobotAI_WeaponAttack::Instance() {
    static EnemyAIState_GunRobotAI_WeaponAttack instance;
    return &instance;
}

void GunRobotAI::fn_8019D1C8() {
    m_stateMachine.ChangeState(EnemyAIState_GunRobotAI_WeaponAttack::Instance());
}

void GunRobotAI::fn_8019CCB4() {
    m_enemy->m_display->PlayDeathEffect();
    m_enemy->m_set->RequestFinish();
}

void EnemyAIState_GunRobotAI_WeaponAttack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_robot->GetAttackMotion(), true);
    m_ai->m_step = 0;
}

void EnemyAIState_GunRobotAI_WeaponAttack::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_robot->GetMoveMotion(), true);
            m_ai->m_enemy->SetDestination(
                m_ai->m_robot->GetRandomPositionAround(m_ai->m_enemy->GetPosition(), 30.0f));
            m_ai->m_step++;
        }
        break;
    case 1:
        if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->fn_8019D428();
        } else if (m_ai->m_robot->MoveToDestination()) {
            m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
            m_ai->m_step++;
        }
        break;
    case 2:
        if (m_ai->m_robot->TurnToDesiredYaw()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_robot->GetAttackMotion(), true);
            m_ai->m_step = 0;
        }
        break;
    }
}

void EnemyAIState_GunRobotAI_WeaponAttack::Exit() {}
