/* BkSoldierAI and its states (class names from RTTI); original filename unknown. Each state has one
 * instance, constructed on first use by its accessor Instance (name inferred). */
#include "Game/BkSoldierAI.h"
#include "Game/AngleConversion.h"
#include "Game/BkSoldier.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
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
    if (owner != 0) {
        m_ai = owner;
    }
}

BkSoldierAI::BkSoldierAI() : field_0x7C(false), field_0x7D(false) {
    field_0x80 = dynamic_cast<BkSoldierBase *>(m_enemy->m_display);
}

void BkSoldierAI::fn_8019D428() {
    switch (field_0x80->field_0x274) {
    case 0:
        field_0x28.fn_8019F944(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        break;
    case 1:
    case 2:
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_SoldierCommonAI_WaitAction_Moving::Instance());
        break;
    case 4:
    case 5:
        if (field_0x7C) {
            field_0x28.fn_8019F944(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        } else {
            field_0x7C = true;
            field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_AppearHome::Instance());
        }
        break;
    default:
        field_0x28.fn_8019F944(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        break;
    }
}

void BkSoldierAI::fn_8019D278() {
    field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_Caution::Instance());
}

void BkSoldierAI::fn_801801AC() {
    if (field_0x80->field_0x278 == 0 || field_0x80->field_0x278 == 1) {
        field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_ChaseTarget::Instance());
    } else if (field_0x80->field_0x278 == 6) {
        field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_AttackVacuum::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_Attack::Instance());
    }
}

void EnemyAIState_BkSoldierAI_Caution::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8018019C(), true);
}

void EnemyAIState_BkSoldierAI_Caution::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    if (m_ai->field_0x80->field_0x278 == 0 || m_ai->field_0x80->field_0x278 == 1) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_ChaseTarget::Instance());
    } else if (m_ai->m_enemy->m_status->fn_8017B708()) {
        m_ai->fn_801801AC();
    }
}

void EnemyAIState_BkSoldierAI_Caution::Exit() {}

void EnemyAIState_BkSoldierAI_ChaseTarget::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
}

void EnemyAIState_BkSoldierAI_ChaseTarget::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
    } else if (m_ai->field_0x38.fn_8019F710() < 30.0f) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_NearAttack::Instance());
    }
}

void EnemyAIState_BkSoldierAI_ChaseTarget::Exit() {}

void EnemyAIState_BkSoldierAI_NearAttack::Enter() {
    m_ai->field_0x80->field_0x348 = lbl_8057D6A0.field_0x88.field_0x0 & 1;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
}

void EnemyAIState_BkSoldierAI_NearAttack::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        return;
    }
    if (m_ai->field_0x7D) {
        m_ai->field_0x7D = false;
    }
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        if (m_ai->field_0x38.fn_8019F710() > 30.0f) {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_ChaseTarget::Instance());
        } else {
            m_ai->field_0x7D = true;
            m_ai->field_0x80->field_0x348 = lbl_8057D6A0.field_0x88.field_0x0 & 1;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
        }
    }
}

void EnemyAIState_BkSoldierAI_NearAttack::Exit() {
    m_ai->field_0x7D = false;
}

void EnemyAIState_BkSoldierAI_Attack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->m_display->fn_8017F234(false);
    m_ai->field_0x80->field_0x359 = 0;
    m_ai->field_0x6C = 1.0f;
    m_ai->field_0x70 = 1.0f;
    m_ai->field_0x24 = 0;
}

void EnemyAIState_BkSoldierAI_Attack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->m_enemy->m_display->fn_8017F234(false);
        if (m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C()) ||
            m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x80->field_0x348 = lbl_8057D6A0.field_0x88.field_0x0 & 1;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
            m_ai->m_enemy->m_display->fn_8017F234(true);
            m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
            m_ai->field_0x80->field_0x359 = 1;
            m_ai->field_0x6C = 3.0f;
            m_ai->field_0x70 = 3.0f;
            m_ai->field_0x24++;
        }
        break;
    case 1:
        m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
        if (m_ai->field_0x6C < 0.0f ||
            (m_ai->m_enemy->m_status->fn_8017B708() &&
             fn_8000A980(m_ai->field_0x38.fn_8019F698()) > DegreesToRadians(30.0f))) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
            m_ai->m_enemy->m_display->fn_8017F234(false);
            m_ai->field_0x80->field_0x359 = 0;
            m_ai->field_0x6C = 1.0f;
            m_ai->field_0x70 = 1.0f;
            m_ai->field_0x24--;
            return;
        }
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
        }
        break;
    }
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_GoHome::Instance());
    }
}

void EnemyAIState_BkSoldierAI_Attack::Exit() {
    m_ai->field_0x80->field_0x359 = 0;
    m_ai->m_enemy->m_display->fn_8017F234(true);
}

void EnemyAIState_BkSoldierAI_AttackVacuum::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->m_display->fn_8017F234(false);
    m_ai->field_0x6C = 1.0f;
    m_ai->field_0x70 = 1.0f;
    m_ai->field_0x24 = 0;
}

void EnemyAIState_BkSoldierAI_AttackVacuum::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->m_enemy->m_display->fn_8017F234(false);
        if (m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C()) ||
            m_ai->field_0x6C < 0.0f) {
            m_ai->m_enemy->m_status->fn_8017B61C(13, true);
            m_ai->field_0x80->fn_8018D3B0();
            m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
            m_ai->field_0x80->field_0x359 = 1;
            m_ai->m_enemy->m_display->fn_8017F234(true);
            m_ai->field_0x6C = 3.0f;
            m_ai->field_0x70 = 3.0f;
            m_ai->field_0x24++;
        }
        break;
    case 1:
        m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
        if (m_ai->field_0x6C < 0.0f ||
            fn_8000A980(m_ai->field_0x38.fn_8019F698()) > DegreesToRadians(30.0f)) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
            m_ai->m_enemy->m_display->fn_8017F234(false);
            m_ai->field_0x80->field_0x359 = 0;
            m_ai->field_0x6C = 1.0f;
            m_ai->field_0x70 = 1.0f;
            m_ai->field_0x80->fn_8018D34C();
            m_ai->field_0x24--;
            return;
        }
        break;
    }
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_GoHome::Instance());
    }
}

void EnemyAIState_BkSoldierAI_AttackVacuum::Exit() {
    m_ai->field_0x80->fn_8018D34C();
    m_ai->m_enemy->m_display->fn_8017F234(true);
}

void EnemyAIState_BkSoldierAI_GoHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

void EnemyAIState_BkSoldierAI_GoHome::Update() {
    Fn8040Vector3 direction = m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy);
    m_ai->field_0x60.fn_8019F53C(&direction);
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkSoldierAI_Caution::Instance());
    } else {
        direction.y = 0.0f;
        if (fn_8040CF50(direction) < 10.0f) {
            m_ai->fn_8019D428();
        }
    }
}

void EnemyAIState_BkSoldierAI_GoHome::Exit() {}

void EnemyAIState_BkSoldierAI_AppearHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

void EnemyAIState_BkSoldierAI_AppearHome::Update() {
    Fn8040Vector3 direction = m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy);
    m_ai->field_0x60.fn_8019F53C(&direction);
    direction.y = 0.0f;
    if (fn_8040CF50(direction) < 10.0f) {
        m_ai->fn_801801AC();
    }
}

void EnemyAIState_BkSoldierAI_AppearHome::Exit() {}
