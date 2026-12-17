/* EggPierrot::EggPierrotAI and its states (class names from RTTI); original filename unknown. */
#include "Game/EggPierrot.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/fn_8040_vector_types.h"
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
        m_ai = owner;
    }
}

EggPierrotAI::EggPierrotAI() {
    field_0x74 = dynamic_cast<EggPierrot *>(m_enemy->m_display);
}

EggPierrotAI::~EggPierrotAI() {}

/* Enters the Ottoto state while fn_80289CA4 holds (the ball exists and its field_0x28 is at most
 * 2) and returns to Wait once it no longer does, then runs EnemyBaseAI's version. */
void EggPierrotAI::fn_8019E798() {
    if (field_0x74->fn_80289CA4()) {
        if (!field_0x28.fn_8019F86C(EnemyAIState_EggPierrotAI_Ottoto::Instance())) {
            field_0x28.fn_8019F944(EnemyAIState_EggPierrotAI_Ottoto::Instance());
        }
    } else if (field_0x28.fn_8019F86C(EnemyAIState_EggPierrotAI_Ottoto::Instance())) {
        fn_8019D428();
    }
    EnemyBaseAI::fn_8019E798();
}

void EggPierrotAI::fn_8019D4D8() {
    switch (field_0x74->m_setData.appearType) {
    case 1:
        field_0x28.fn_8019F944(EnemyAIState_EggPierrotAI_GoHome::Instance());
        break;
    default:
        field_0x28.fn_8019F944(EnemyAIState_EggPierrotAI_Wait::Instance());
        break;
    }
}

void EggPierrotAI::fn_8019D428() {
    field_0x28.fn_8019F944(EnemyAIState_EggPierrotAI_Wait::Instance());
}

void EggPierrotAI::fn_8019D1C8() {
    if (field_0x74->fn_80289CA4()) {
        field_0x28.fn_8019F944(EnemyAIState_EggPierrotAI_Ottoto::Instance());
    } else if (field_0x74->field_0x2A4) {
        field_0x28.fn_8019F944(EnemyAIState_EggPierrotAI_DashAttack::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_EggPierrotAI_BakudanAttack::Instance());
    }
}

void EnemyAIState_EggPierrotAI_Wait::Enter() {
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
    m_ai->field_0x24 = -1;
}

void EnemyAIState_EggPierrotAI_Wait::Update() {
    if (fn_8019AF04(m_ai->m_enemy)) {
        m_ai->fn_8019D278();
        return;
    }
    switch (m_ai->field_0x24) {
    case -1:
        if (m_ai->m_enemy->m_status->fn_8017B708()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), false);
            m_ai->field_0x24++;
        }
        break;
    case 0:
        if (m_ai->m_enemy->fn_8019AD0C()) {
            fn_8019B0F8(m_ai->m_enemy, &m_ai->m_enemy->field_0x60);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->fn_8019ABF4() && m_ai->m_enemy->m_status->fn_8017B708()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), false);
            m_ai->field_0x24++;
        }
        break;
    case 2:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), false);
        }
        break;
    }
}

void EnemyAIState_EggPierrotAI_Wait::Exit() {}

void EnemyAIState_EggPierrotAI_GoHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), false);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

void EnemyAIState_EggPierrotAI_GoHome::Update() {
    if (m_ai->m_enemy->fn_8019AD0C()) {
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_EggPierrotAI_GoHome::Exit() {}

/* Not matching: the original computes &m_enemy->field_0x48 into a saved register before the call
 * to fn_8017C690 for fn_8040F268's other argument; this build computes it after the call (two
 * instructions in another order, here and in Update). */
void EnemyAIState_EggPierrotAI_Ottoto::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(4, true);
    m_ai->field_0x74->fn_80289D08();
    Fn8040Vector3 target(fn_8040F268(fn_8017C690(m_ai->m_enemy), &m_ai->m_enemy->field_0x48, 0.2f));
    m_ai->m_enemy->fn_8017DE10(fn_8019AADC(m_ai->m_enemy, &target, 5.0f));
    m_ai->SetTimer(3.0f);
    fn_8040CE60(fn_8028F324(m_ai->m_enemy));
}

/* Not matching: the order of fn_8040F268's arguments differs as in Enter. */
void EnemyAIState_EggPierrotAI_Ottoto::Update() {
    fn_8019B0B0(m_ai->m_enemy, m_ai->field_0x38.fn_8019F65C());
    m_ai->m_enemy->fn_8019ABF4();
    Fn8040Vector3 direction(fn_8040CD74(&m_ai->m_enemy->field_0x6C, fn_8017C690(m_ai->m_enemy)));
    float speed = m_ai->m_enemy->m_parameter->fn_80181F04() * fn_8017C3B0(m_ai->m_enemy);
    float distance = fn_8040CF50(direction);
    if (speed > distance) {
        speed = distance;
    }
    fn_8040CE74(&direction);
    fn_8040CE38(&direction, speed);
    fn_8040CFF8(fn_8028F324(m_ai->m_enemy), &direction);
    *fn_80181F0C(m_ai->m_enemy) += *fn_8028F324(m_ai->m_enemy) * fn_8017C3B0(m_ai->m_enemy);
    if (m_ai->IsTimeUp() || fn_8019B298(m_ai->m_enemy, &m_ai->m_enemy->field_0x6C) < 2.0f) {
        m_ai->SetTimer(3.0f);
        Fn8040Vector3 target(
            fn_8040F268(fn_8017C690(m_ai->m_enemy), &m_ai->m_enemy->field_0x48, 0.01f));
        m_ai->m_enemy->fn_8017DE10(fn_8019AADC(m_ai->m_enemy, &target, 5.0f));
    }
}

void EnemyAIState_EggPierrotAI_Ottoto::Exit() {
    m_ai->field_0x74->fn_80289CD4();
    fn_8040CE60(fn_8028F324(m_ai->m_enemy));
}

void EnemyAIState_EggPierrotAI_DashAttack::Enter() {
    m_ai->field_0x74->fn_80289D08();
    m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
    m_ai->m_enemy->m_status->fn_8017B61C(2, true);
    m_ai->SetTimer(3.0f);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_EggPierrotAI_DashAttack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->IsTimeUp() || m_ai->field_0x74->fn_8019AD0C()) {
            m_ai->SetTimer(1.0f);
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), false);
            m_ai->field_0x24++;
        }
        break;
    case 1: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->fn_8019D428();
        } else if (!m_ai->field_0x74->field_0x2A4) {
            m_ai->fn_8019D1C8();
        } else if (m_ai->IsTimeUp()) {
            m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
            m_ai->m_enemy->m_status->fn_8017B61C(2, true);
            m_ai->SetTimer(3.0f);
            m_ai->field_0x24--;
        }
        break;
    }
    }
}

void EnemyAIState_EggPierrotAI_DashAttack::Exit() {
    m_ai->field_0x74->fn_80289CD4();
}

void EnemyAIState_EggPierrotAI_BakudanAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(0, false);
    m_ai->field_0x74->field_0x2A5 = true;
}

void EnemyAIState_EggPierrotAI_BakudanAttack::Update() {
    fn_8019B0B0(m_ai->m_enemy, m_ai->field_0x38.fn_8019F65C());
    m_ai->m_enemy->fn_8019ABF4();
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->fn_8019D428();
    } else if (m_ai->field_0x74->field_0x2A4) {
        m_ai->fn_8019D1C8();
    }
}

void EnemyAIState_EggPierrotAI_BakudanAttack::Exit() {
    m_ai->field_0x74->field_0x2A5 = false;
}

} // namespace EggPierrot
