/* BkChaos::BkChaosAI, the AI of the BK_CHAOS enemy, and its WaitChibi, Wait, Caution, AttackStrech
 * and AttackRolling states (class names from RTTI); original filename unknown. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first).
 *
 * The states' Instance functions are defined in their classes, which are declared in the order
 * of the original's guard and instance statics (WaitChibi, Wait, Caution, AttackStrech,
 * AttackRolling). */
#include "Game/Enemy/AI/BkChaosAI.h"
#include "Game/Enemy/BkChaos.h"
#include "Game/Common/CharCommand.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Enemy/AI/EnemyAIState.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace BkChaos {

class EnemyAIState_BkChaosAI_WaitChibi : public TEnemyAIState {
  public:
    EnemyAIState_BkChaosAI_WaitChibi();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkChaosAI_WaitChibi *Instance() {
        static EnemyAIState_BkChaosAI_WaitChibi instance;
        return &instance;
    }

    /* 0x4 */ BkChaosAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkChaosAI_WaitChibi, 0x8);

EnemyAIState_BkChaosAI_WaitChibi::EnemyAIState_BkChaosAI_WaitChibi() : m_ai(0) {}

void EnemyAIState_BkChaosAI_WaitChibi::SetOwner(EnemyBaseAI *ai) {
    BkChaosAI *owner = dynamic_cast<BkChaosAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkChaosAI_Wait : public TEnemyAIState {
  public:
    EnemyAIState_BkChaosAI_Wait();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkChaosAI_Wait *Instance() {
        static EnemyAIState_BkChaosAI_Wait instance;
        return &instance;
    }

    /* 0x4 */ BkChaosAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkChaosAI_Wait, 0x8);

EnemyAIState_BkChaosAI_Wait::EnemyAIState_BkChaosAI_Wait() : m_ai(0) {}

void EnemyAIState_BkChaosAI_Wait::SetOwner(EnemyBaseAI *ai) {
    BkChaosAI *owner = dynamic_cast<BkChaosAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkChaosAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_BkChaosAI_Caution();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkChaosAI_Caution *Instance() {
        static EnemyAIState_BkChaosAI_Caution instance;
        return &instance;
    }

    /* 0x4 */ BkChaosAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkChaosAI_Caution, 0x8);

EnemyAIState_BkChaosAI_Caution::EnemyAIState_BkChaosAI_Caution() : m_ai(0) {}

void EnemyAIState_BkChaosAI_Caution::SetOwner(EnemyBaseAI *ai) {
    BkChaosAI *owner = dynamic_cast<BkChaosAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkChaosAI_AttackStrech : public TEnemyAIState {
  public:
    EnemyAIState_BkChaosAI_AttackStrech();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkChaosAI_AttackStrech *Instance() {
        static EnemyAIState_BkChaosAI_AttackStrech instance;
        return &instance;
    }

    /* 0x4 */ BkChaosAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkChaosAI_AttackStrech, 0x8);

EnemyAIState_BkChaosAI_AttackStrech::EnemyAIState_BkChaosAI_AttackStrech() : m_ai(0) {}

void EnemyAIState_BkChaosAI_AttackStrech::SetOwner(EnemyBaseAI *ai) {
    BkChaosAI *owner = dynamic_cast<BkChaosAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

class EnemyAIState_BkChaosAI_AttackRolling : public TEnemyAIState {
  public:
    EnemyAIState_BkChaosAI_AttackRolling();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkChaosAI_AttackRolling *Instance() {
        static EnemyAIState_BkChaosAI_AttackRolling instance;
        return &instance;
    }

    /* 0x4 */ BkChaosAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkChaosAI_AttackRolling, 0x8);

EnemyAIState_BkChaosAI_AttackRolling::EnemyAIState_BkChaosAI_AttackRolling() : m_ai(0) {}

void EnemyAIState_BkChaosAI_AttackRolling::SetOwner(EnemyBaseAI *ai) {
    BkChaosAI *owner = dynamic_cast<BkChaosAI *>(ai);
    if (owner) {
        m_ai = owner;
    }
}

BkChaosAI::BkChaosAI() {
    /* EnemyTemplate<BkChaos, BkChaosAI> creates the display as a BkChaos, so the cast does not
     * fail for this AI; the states use m_chaos without a null check. */
    m_chaos = dynamic_cast<BkChaos *>(m_enemy->m_display);
}

BkChaosAI::~BkChaosAI() {}

/* Vacuum marks the chibis for combination and those still in the body for release.
 * Only commands with FLAG_RECEIVED still clear go on to EnemyBaseAI. */
void BkChaosAI::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM:
        m_chaos->StartCombine();
        m_chaos->ReleaseChibis();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        EnemyBaseAI::OnCommand(command);
    }
}

/* Waits in Wait when m_combineState is COMBINE_ON, in WaitChibi otherwise. */
void BkChaosAI::OnStart() {
    if (m_chaos->m_combineState == BkChaos::COMBINE_ON) {
        m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Wait::Instance());
        return;
    }
    m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_WaitChibi::Instance());
}

void BkChaosAI::OnWait() {
    OnStart();
}

void BkChaosAI::OnAttack() {
    if (m_chaos->IsTargetInRollingRange()) {
        m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_AttackRolling::Instance());
        return;
    }

    m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_AttackStrech::Instance());
}

void BkChaosAI::OnCaution() {
    m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Caution::Instance());
}

void BkChaosAI::OnDefeat() {
    m_enemy->m_display->PlayDeathEffect();
    m_enemy->m_set->RequestFinish();
}

void EnemyAIState_BkChaosAI_WaitChibi::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
}

/* Returns to Wait once m_combineState is COMBINE_ON; otherwise faces the target while it is inside
 * the boundary and the home rotation while it is not. */
void EnemyAIState_BkChaosAI_WaitChibi::Update() {
    if (m_ai->m_chaos->m_combineState == BkChaos::COMBINE_ON) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Wait::Instance());
        return;
    }
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
    } else {
        m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
    }
    m_ai->m_enemy->TurnToDesiredYaw();
}

void EnemyAIState_BkChaosAI_WaitChibi::Exit() {}

void EnemyAIState_BkChaosAI_Wait::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
    m_ai->m_step = 0;
}

/* Return home, face the original direction and idle. Detecting the player can
 * interrupt any step and switch to Caution. */
void EnemyAIState_BkChaosAI_Wait::Update() {
    if (m_ai->m_enemy->CheckNearestPlayer()) {
        m_ai->OnCaution();
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->MoveToDestination()) {
            m_ai->m_enemy->SetDesiredRotation(m_ai->m_enemy->GetHomeRotation());
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->TurnToDesiredYaw()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetWaitMotion(), true);
            m_ai->m_step++;
        }
        break;
    case 2:
        break;
    }
}

void EnemyAIState_BkChaosAI_Wait::Exit() {}

void EnemyAIState_BkChaosAI_Caution::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDesiredDirection(m_ai->m_targetInfo.GetDirection());
    m_ai->m_step = 0;
}

/* Turn and play the caution motion. At motion end or after one second, attack
 * if a chibi is in the body. Until then, leaving the boundary returns to Wait. */
void EnemyAIState_BkChaosAI_Caution::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->TurnToDesiredYaw()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetCautionMotion(),
                                               true);
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->IsSequenceFinished() || m_ai->m_timer.IsExpired()) {
            if (m_ai->m_chaos->m_combinedCount > 0) {
                m_ai->OnAttack();
            }
            return;
        }
        break;
    }
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Wait::Instance());
        return;
    }
}

void EnemyAIState_BkChaosAI_Caution::Exit() {}

void EnemyAIState_BkChaosAI_AttackStrech::Enter() {
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
}

/* Update the aim point until the enemy finishes turning or three seconds pass. Then play
 * MOTION_ATTACK_STRECH and return to Wait. Losing the last chibi returns the enemy to Caution. */
void EnemyAIState_BkChaosAI_AttackStrech::Update() {
    if (m_ai->m_chaos->m_combinedCount <= 0) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Caution::Instance());
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->SetDestination(m_ai->GetAimPosition(-1.0f));
        if (m_ai->m_enemy->TurnToDesiredYaw() || m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->SetMotion(BkChaos::MOTION_ATTACK_STRECH, true);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Wait::Instance());
            return;
        }
        break;
    }
}

void EnemyAIState_BkChaosAI_AttackStrech::Exit() {}

void EnemyAIState_BkChaosAI_AttackRolling::Enter() {
    m_ai->m_enemy->m_status->SetMotion(BkChaos::MOTION_ATTACK_ROLLING, true);
}

/* Goes to Caution when MOTION_ATTACK_ROLLING ends or no m_combinedCount is left. */
void EnemyAIState_BkChaosAI_AttackRolling::Update() {
    if (m_ai->m_enemy->m_status->IsSequenceFinished() || m_ai->m_chaos->m_combinedCount <= 0) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Caution::Instance());
        return;
    }
}

void EnemyAIState_BkChaosAI_AttackRolling::Exit() {}

} // namespace BkChaos
