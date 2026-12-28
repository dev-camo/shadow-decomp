/* BkChaos::BkChaosAI, the AI of the BK_CHAOS enemy, and its WaitChibi, Wait, Caution, AttackStrech
 * and AttackRolling states (class names from RTTI); original filename unknown. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first).
 *
 * The states' Instance functions are defined in their classes, which are declared in the order
 * of the original's guard and instance statics (WaitChibi, Wait, Caution, AttackStrech,
 * AttackRolling). */
#include "Game/BkChaosAI.h"
#include "Game/BkChaos.h"
#include "Game/CharCommand.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/TEnemyAIState.h"
#include "Game/Geometry.h"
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
        m_ai = owner;
    }
}

BkChaosAI::BkChaosAI() {
    /* EnemyTemplate<BkChaos, BkChaosAI> creates the display as a BkChaos, so the cast does not
     * fail for this AI; the states use m_chaos without a null check. */
    m_chaos = dynamic_cast<BkChaos *>(m_enemy->m_display);
}

BkChaosAI::~BkChaosAI() {}

/* Command 0x14 (the same command BkWingLargeAI answers with ResistVacuum) goes to the enemy's
 * StartCombine and ReleaseChibis and is marked as received; other commands go to EnemyBaseAI. */
void BkChaosAI::fn_8019DC9C(CharCommand &command) {
    switch (command.m_type) {
    case 0x14:
        m_chaos->StartCombine();
        m_chaos->ReleaseChibis();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        EnemyBaseAI::fn_8019DC9C(command);
    }
}

/* Waits in Wait when m_combineState is COMBINE_ON, in WaitChibi otherwise. */
void BkChaosAI::fn_8019D4D8() {
    if (m_chaos->m_combineState == BkChaos::COMBINE_ON) {
        m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Wait::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_WaitChibi::Instance());
    }
}

void BkChaosAI::fn_8019D428() {
    fn_8019D4D8();
}

void BkChaosAI::fn_8019D1C8() {
    if (m_chaos->IsTargetInRollingRange()) {
        m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_AttackRolling::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_AttackStrech::Instance());
    }
}

void BkChaosAI::fn_8019D278() {
    m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Caution::Instance());
}

void BkChaosAI::fn_8019CCB4() {
    m_enemy->m_display->fn_801834D4();
    m_enemy->m_set->fn_80180BE4();
}

void EnemyAIState_BkChaosAI_WaitChibi::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
}

/* Returns to Wait once m_combineState is COMBINE_ON; otherwise faces the target while it is inside
 * the boundary and the home rotation while it is not. */
void EnemyAIState_BkChaosAI_WaitChibi::Update() {
    if (m_ai->m_chaos->m_combineState == BkChaos::COMBINE_ON) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Wait::Instance());
        return;
    }
    if (m_ai->m_enemy->IsInBoundary(*m_ai->fn_8017C3C8())) {
        fn_8019B0B0(m_ai->m_enemy, &m_ai->m_targetInfo.GetDirection());
    } else {
        fn_8019B0F8(m_ai->m_enemy, &m_ai->m_enemy->GetHomeRotation());
    }
    m_ai->m_enemy->fn_8019ABF4();
}

void EnemyAIState_BkChaosAI_WaitChibi::Exit() {}

void EnemyAIState_BkChaosAI_Wait::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->GetHomePosition());
    m_ai->m_step = 0;
}

/* Steps: 0 waits for fn_8019AD0C and turns to the home rotation; 1 waits for fn_8019ABF4 and
 * plays the fn_8017E14C motion; 2 idles until fn_8019AF04, which switches to Caution at any
 * step. */
void EnemyAIState_BkChaosAI_Wait::Update() {
    if (fn_8019AF04(m_ai->m_enemy)) {
        m_ai->fn_8019D278();
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->fn_8019AD0C()) {
            fn_8019B0F8(m_ai->m_enemy, &m_ai->m_enemy->GetHomeRotation());
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->fn_8019ABF4()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
            m_ai->m_step++;
        }
        break;
    case 2:
        break;
    }
}

void EnemyAIState_BkChaosAI_Wait::Exit() {}

void EnemyAIState_BkChaosAI_Caution::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    fn_8019B0B0(m_ai->m_enemy, &m_ai->m_targetInfo.GetDirection());
    m_ai->m_step = 0;
}

/* Steps: 0 waits for fn_8019ABF4, plays the fn_8018019C motion and starts a 1 second timer; 1
 * attacks when the motion ends or the timer runs out, while m_combinedCount is positive. Except
 * after step 1 has finished, leaving the boundary returns to Wait. */
void EnemyAIState_BkChaosAI_Caution::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->fn_8019ABF4()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8018019C(), true);
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700() || m_ai->m_timer.IsExpired()) {
            if (m_ai->m_chaos->m_combinedCount > 0) {
                m_ai->fn_8019D1C8();
            }
            return;
        }
        break;
    }
    if (!m_ai->m_enemy->IsInBoundary(*m_ai->fn_8017C3C8())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Wait::Instance());
    }
}

void EnemyAIState_BkChaosAI_Caution::Exit() {}

void EnemyAIState_BkChaosAI_AttackStrech::Enter() {
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
}

/* Steps: 0 moves towards the target (fn_80196628) until fn_8019ABF4 or the 3 second timer, then
 * plays MOTION_ATTACK_STRECH; 1 waits for the motion to end and returns to Wait. With no
 * m_combinedCount left it goes to Caution. */
void EnemyAIState_BkChaosAI_AttackStrech::Update() {
    if (m_ai->m_chaos->m_combinedCount <= 0) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Caution::Instance());
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
        if (m_ai->m_enemy->fn_8019ABF4() || m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->fn_8017B61C(BkChaos::MOTION_ATTACK_STRECH, true);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Wait::Instance());
        }
        break;
    }
}

void EnemyAIState_BkChaosAI_AttackStrech::Exit() {}

void EnemyAIState_BkChaosAI_AttackRolling::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(BkChaos::MOTION_ATTACK_ROLLING, true);
}

/* Goes to Caution when MOTION_ATTACK_ROLLING ends or no m_combinedCount is left. */
void EnemyAIState_BkChaosAI_AttackRolling::Update() {
    if (m_ai->m_enemy->m_status->fn_8017B700() || m_ai->m_chaos->m_combinedCount <= 0) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkChaosAI_Caution::Instance());
    }
}

void EnemyAIState_BkChaosAI_AttackRolling::Exit() {}

} // namespace BkChaos
