/* BkSoldierAI and its states (class names from RTTI); original filename unknown. Each state has one
 * instance, constructed on first use by its accessor Instance (name inferred). */
#include "Game/Enemy/AI/BkSoldierAI.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Enemy/BkSoldier.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"
#include <cmath>

/* No retail release enters this state, so the linker removes the class there. The E3 2005
 * prototype (G9SJ8P) has it as the first state of this file (type information at 0x805B6910, vtable
 * at 0x8045577C). For the first appearance, OnWait selects WarpAppear for type 5 there.
 * The retail AI selects AppearHome for both 4 and 5. These functions follow the prototype, which
 * calls PlayAppearEffect directly and passes one argument to SetMotion. The second argument here
 * follows the other states. Between Caution's Enter and SelectAttackState the USA release
 * (GUPE8P) keeps a copy of EnemyStatFunc::HasAppeared (0x801801A4), which WarpAppear's Update
 * calls here. The PS2 release (SLUS-21261) also keeps a copy of EnemyParaFunc::GetWaitMotion
 * (0x374E80), which WarpAppear's Enter calls here. */
class EnemyAIState_BkSoldierAI_WarpAppear : public TEnemyAIState {
  public:
    EnemyAIState_BkSoldierAI_WarpAppear();
    virtual ~EnemyAIState_BkSoldierAI_WarpAppear() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkSoldierAI_WarpAppear *Instance() {
        static EnemyAIState_BkSoldierAI_WarpAppear instance;
        return &instance;
    }

    /* 0x4 */ BkSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkSoldierAI_WarpAppear, 0x8);

EnemyAIState_BkSoldierAI_WarpAppear::EnemyAIState_BkSoldierAI_WarpAppear() : m_ai(0) {}

void EnemyAIState_BkSoldierAI_WarpAppear::SetOwner(EnemyBaseAI *ai) {
    BkSoldierAI *owner = dynamic_cast<BkSoldierAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkSoldierAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_BkSoldierAI_Caution();
    virtual ~EnemyAIState_BkSoldierAI_Caution() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkSoldierAI_Caution *Instance() {
        static EnemyAIState_BkSoldierAI_Caution instance;
        return &instance;
    }

    /* 0x4 */ BkSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkSoldierAI_Caution, 0x8);

EnemyAIState_BkSoldierAI_Caution::EnemyAIState_BkSoldierAI_Caution() : m_ai(0) {}

void EnemyAIState_BkSoldierAI_Caution::SetOwner(EnemyBaseAI *ai) {
    BkSoldierAI *owner = dynamic_cast<BkSoldierAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkSoldierAI_ChaseTarget : public TEnemyAIState {
  public:
    EnemyAIState_BkSoldierAI_ChaseTarget();
    virtual ~EnemyAIState_BkSoldierAI_ChaseTarget() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkSoldierAI_ChaseTarget *Instance() {
        static EnemyAIState_BkSoldierAI_ChaseTarget instance;
        return &instance;
    }

    /* 0x4 */ BkSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkSoldierAI_ChaseTarget, 0x8);

EnemyAIState_BkSoldierAI_ChaseTarget::EnemyAIState_BkSoldierAI_ChaseTarget() : m_ai(0) {}

void EnemyAIState_BkSoldierAI_ChaseTarget::SetOwner(EnemyBaseAI *ai) {
    BkSoldierAI *owner = dynamic_cast<BkSoldierAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkSoldierAI_NearAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkSoldierAI_NearAttack();
    virtual ~EnemyAIState_BkSoldierAI_NearAttack() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkSoldierAI_NearAttack *Instance() {
        static EnemyAIState_BkSoldierAI_NearAttack instance;
        return &instance;
    }

    /* 0x4 */ BkSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkSoldierAI_NearAttack, 0x8);

EnemyAIState_BkSoldierAI_NearAttack::EnemyAIState_BkSoldierAI_NearAttack() : m_ai(0) {}

void EnemyAIState_BkSoldierAI_NearAttack::SetOwner(EnemyBaseAI *ai) {
    BkSoldierAI *owner = dynamic_cast<BkSoldierAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkSoldierAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_BkSoldierAI_Attack();
    virtual ~EnemyAIState_BkSoldierAI_Attack() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkSoldierAI_Attack *Instance() {
        static EnemyAIState_BkSoldierAI_Attack instance;
        return &instance;
    }

    /* 0x4 */ BkSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkSoldierAI_Attack, 0x8);

EnemyAIState_BkSoldierAI_Attack::EnemyAIState_BkSoldierAI_Attack() : m_ai(0) {}

void EnemyAIState_BkSoldierAI_Attack::SetOwner(EnemyBaseAI *ai) {
    BkSoldierAI *owner = dynamic_cast<BkSoldierAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkSoldierAI_AttackVacuum : public TEnemyAIState {
  public:
    EnemyAIState_BkSoldierAI_AttackVacuum();
    virtual ~EnemyAIState_BkSoldierAI_AttackVacuum() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkSoldierAI_AttackVacuum *Instance() {
        static EnemyAIState_BkSoldierAI_AttackVacuum instance;
        return &instance;
    }

    /* 0x4 */ BkSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkSoldierAI_AttackVacuum, 0x8);

EnemyAIState_BkSoldierAI_AttackVacuum::EnemyAIState_BkSoldierAI_AttackVacuum() : m_ai(0) {}

void EnemyAIState_BkSoldierAI_AttackVacuum::SetOwner(EnemyBaseAI *ai) {
    BkSoldierAI *owner = dynamic_cast<BkSoldierAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkSoldierAI_GoHome : public TEnemyAIState {
  public:
    EnemyAIState_BkSoldierAI_GoHome();
    virtual ~EnemyAIState_BkSoldierAI_GoHome() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkSoldierAI_GoHome *Instance() {
        static EnemyAIState_BkSoldierAI_GoHome instance;
        return &instance;
    }

    /* 0x4 */ BkSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkSoldierAI_GoHome, 0x8);

EnemyAIState_BkSoldierAI_GoHome::EnemyAIState_BkSoldierAI_GoHome() : m_ai(0) {}

void EnemyAIState_BkSoldierAI_GoHome::SetOwner(EnemyBaseAI *ai) {
    BkSoldierAI *owner = dynamic_cast<BkSoldierAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkSoldierAI_AppearHome : public TEnemyAIState {
  public:
    EnemyAIState_BkSoldierAI_AppearHome();
    virtual ~EnemyAIState_BkSoldierAI_AppearHome() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkSoldierAI_AppearHome *Instance() {
        static EnemyAIState_BkSoldierAI_AppearHome instance;
        return &instance;
    }

    /* 0x4 */ BkSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkSoldierAI_AppearHome, 0x8);

EnemyAIState_BkSoldierAI_AppearHome::EnemyAIState_BkSoldierAI_AppearHome() : m_ai(0) {}

void EnemyAIState_BkSoldierAI_AppearHome::SetOwner(EnemyBaseAI *ai) {
    BkSoldierAI *owner = dynamic_cast<BkSoldierAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

BkSoldierAI::BkSoldierAI() : m_appearanceStarted(false), m_nearAttackRestarted(false) {
    m_bkSoldier = dynamic_cast<BkSoldierBase *>(m_enemy->m_display);
}

void BkSoldierAI::OnWait() {
    switch (m_bkSoldier->m_appearType) {
    case BkSoldierBase::APPEAR_STAND:
        m_stateMachine.ChangeState(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        break;
    case BkSoldierBase::APPEAR_LINEAR_MOVE:
    case BkSoldierBase::APPEAR_TRIANGLE_MOVE:
    case BkSoldierBase::APPEAR_RANDOM_MOVE:
        m_stateMachine.ChangeState(EnemyAIState_SoldierCommonAI_WaitAction_Moving::Instance());
        break;
    case BkSoldierBase::APPEAR_OFFSET:
    case BkSoldierBase::APPEAR_WARP:
        if (m_appearanceStarted) {
            m_stateMachine.ChangeState(
                EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        } else {
            m_appearanceStarted = true;
            m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_AppearHome::Instance());
        }
        break;
    default:
        m_stateMachine.ChangeState(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        break;
    }
}

void BkSoldierAI::OnCaution() {
    m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_Caution::Instance());
}

void BkSoldierAI::SelectAttackState() {
    if (m_bkSoldier->GetWeaponType() == BkSoldierBase::WEAPON_NONE ||
        m_bkSoldier->GetWeaponType() == BkSoldierBase::WEAPON_BLACK_SWORD) {
        m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_ChaseTarget::Instance());
    } else if (m_bkSoldier->GetWeaponType() == BkSoldierBase::WEAPON_VACUUM_POD) {
        m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_AttackVacuum::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_Attack::Instance());
    }
}

void EnemyAIState_BkSoldierAI_WarpAppear::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
}

void EnemyAIState_BkSoldierAI_WarpAppear::Update() {
    if (m_ai->m_appearanceStarted && m_ai->m_enemy->m_status->HasAppeared()) {
        m_ai->m_bkSoldier->PlayAppearEffect();
        m_ai->OnWait();
    }
    m_ai->m_appearanceStarted = true;
}

void EnemyAIState_BkSoldierAI_WarpAppear::Exit() {}

void EnemyAIState_BkSoldierAI_Caution::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetCautionMotion(), true);
}

void EnemyAIState_BkSoldierAI_Caution::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (m_ai->m_bkSoldier->GetWeaponType() == BkSoldierBase::WEAPON_NONE ||
        m_ai->m_bkSoldier->GetWeaponType() == BkSoldierBase::WEAPON_BLACK_SWORD) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_ChaseTarget::Instance());
        return;
    }
    if (m_ai->m_enemy->m_status->IsMotionEnd()) {
        m_ai->SelectAttackState();
        return;
    }
}

void EnemyAIState_BkSoldierAI_Caution::Exit() {}

void EnemyAIState_BkSoldierAI_ChaseTarget::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
}

void EnemyAIState_BkSoldierAI_ChaseTarget::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        return;
    }
    if (m_ai->m_targetInfo.GetDistanceXZ() < 30.0f) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_NearAttack::Instance());
        return;
    }
}

void EnemyAIState_BkSoldierAI_ChaseTarget::Exit() {}

void EnemyAIState_BkSoldierAI_NearAttack::Enter() {
    m_ai->m_bkSoldier->m_grapple =
        static_cast<BkSoldierBase::Grapple>(g_gameState.clock.frameCount & 1);
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
}

void EnemyAIState_BkSoldierAI_NearAttack::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        return;
    }
    if (m_ai->m_nearAttackRestarted) {
        m_ai->m_nearAttackRestarted = false;
    }
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        if (m_ai->m_targetInfo.GetDistanceXZ() > 30.0f) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_ChaseTarget::Instance());
            return;
        }
        m_ai->m_nearAttackRestarted = true;
        m_ai->m_bkSoldier->m_grapple =
            static_cast<BkSoldierBase::Grapple>(g_gameState.clock.frameCount & 1);
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
    }
}

void EnemyAIState_BkSoldierAI_NearAttack::Exit() {
    m_ai->m_nearAttackRestarted = false;
}

void EnemyAIState_BkSoldierAI_Attack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
    m_ai->m_bkSoldier->m_aimArm = 0;
    m_ai->m_timer.Set(1.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_BkSoldierAI_Attack::Update() {
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
        if (m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection()) ||
            m_ai->m_timer.IsExpired()) {
            m_ai->m_bkSoldier->m_grapple =
                static_cast<BkSoldierBase::Grapple>(g_gameState.clock.frameCount & 1);
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
            m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
            m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
            m_ai->m_bkSoldier->m_aimArm = 1;
            m_ai->m_timer.Set(3.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
        if (m_ai->m_timer.IsExpired() ||
            (m_ai->m_enemy->m_status->IsMotionEnd() &&
             std::fabs(m_ai->m_targetInfo.GetYawError()) > DegreesToRadians(30.0f))) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
            m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
            m_ai->m_bkSoldier->m_aimArm = 0;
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
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_GoHome::Instance());
        return;
    }
}

void EnemyAIState_BkSoldierAI_Attack::Exit() {
    m_ai->m_bkSoldier->m_aimArm = 0;
    m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
}

void EnemyAIState_BkSoldierAI_AttackVacuum::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
    m_ai->m_timer.Set(1.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_BkSoldierAI_AttackVacuum::Update() {
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
        if (m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection()) ||
            m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->SetMotion(BkSoldierBase::MOTION_VACUUM_ATTACK, true);
            m_ai->m_bkSoldier->StartWeaponAttack();
            m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
            m_ai->m_bkSoldier->m_aimArm = 1;
            m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
            m_ai->m_timer.Set(3.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
        if (m_ai->m_timer.IsExpired() ||
            std::fabs(m_ai->m_targetInfo.GetYawError()) > DegreesToRadians(30.0f)) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
            m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
            m_ai->m_bkSoldier->m_aimArm = 0;
            m_ai->m_timer.Set(1.0f);
            m_ai->m_bkSoldier->EndWeaponAttack();
            m_ai->m_step--;
            return;
        }
        break;
    }
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_GoHome::Instance());
        return;
    }
}

void EnemyAIState_BkSoldierAI_AttackVacuum::Exit() {
    m_ai->m_bkSoldier->EndWeaponAttack();
    m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
}

void EnemyAIState_BkSoldierAI_GoHome::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

void EnemyAIState_BkSoldierAI_GoHome::Update() {
    Vector3 direction = m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition();
    m_ai->m_turnControl.TurnYawToDirection(direction);
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkSoldierAI_Caution::Instance());
        return;
    }
    direction.y = 0.0f;
    if (direction.Length() < 10.0f) {
        m_ai->OnWait();
        return;
    }
}

void EnemyAIState_BkSoldierAI_GoHome::Exit() {}

void EnemyAIState_BkSoldierAI_AppearHome::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

void EnemyAIState_BkSoldierAI_AppearHome::Update() {
    Vector3 direction = m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition();
    m_ai->m_turnControl.TurnYawToDirection(direction);
    direction.y = 0.0f;
    if (direction.Length() < 10.0f) {
        m_ai->SelectAttackState();
        return;
    }
}

void EnemyAIState_BkSoldierAI_AppearHome::Exit() {}

/* Matching workaround: stands in for a function that the linker removed. The copy of
 * EnemyParaFunc::GetMoveMotion (slot 0x4C, USA (GUPE8P) 0x8017EE98) stands ahead of AppearHome's
 * Exit, which does not call it, and its first remaining caller, AppearHome's Enter, comes later.
 * The compiler puts the copy of an inline virtual function behind the first function that calls it,
 * and it generates a file's last function first, so a function defined here called it. The PS2
 * release (SLUS-21261) has the copy at the same place (0x373A20) and one of
 * EnemyStatFunc::SetMotion (slot 0x20, 0x373A10) in front of it, the two calls that AppearHome's
 * Enter makes as well. The E3 2005 prototype (G9SJ8P) has the copy, too (0x801DA14C), and lacks the
 * function. What else it did is not known. Revisit if a build that keeps it turns up. */
void UnkDeadStripped_8017EE98(Enemy *enemy) {
    enemy->m_status->SetMotion(enemy->m_parameter->GetMoveMotion(), true);
}
