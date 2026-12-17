/* BkGiant::BkGiantAI and its states (class names from RTTI); original filename unknown. */
#include "Game/BkGiantAI.h"
#include "Game/AngleConversion.h"
#include "Game/BkGiant.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/EnemyWeapon.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace BkGiant {

class EnemyAIState_BkGiantAI_ChaseTarget : public TEnemyAIState {
  public:
    EnemyAIState_BkGiantAI_ChaseTarget();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkGiantAI_ChaseTarget *Instance() {
        static EnemyAIState_BkGiantAI_ChaseTarget instance;
        return &instance;
    }

    /* 0x4 */ BkGiantAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkGiantAI_ChaseTarget, 0x8);

EnemyAIState_BkGiantAI_ChaseTarget::EnemyAIState_BkGiantAI_ChaseTarget() : m_ai(0) {}

void EnemyAIState_BkGiantAI_ChaseTarget::SetOwner(EnemyBaseAI *ai) {
    BkGiantAI *owner = dynamic_cast<BkGiantAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkGiantAI_StickAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkGiantAI_StickAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkGiantAI_StickAttack *Instance() {
        static EnemyAIState_BkGiantAI_StickAttack instance;
        return &instance;
    }

    /* 0x4 */ BkGiantAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkGiantAI_StickAttack, 0x8);

EnemyAIState_BkGiantAI_StickAttack::EnemyAIState_BkGiantAI_StickAttack() : m_ai(0) {}

void EnemyAIState_BkGiantAI_StickAttack::SetOwner(EnemyBaseAI *ai) {
    BkGiantAI *owner = dynamic_cast<BkGiantAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkGiantAI_GunAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkGiantAI_GunAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkGiantAI_GunAttack *Instance() {
        static EnemyAIState_BkGiantAI_GunAttack instance;
        return &instance;
    }

    /* 0x4 */ BkGiantAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkGiantAI_GunAttack, 0x8);

EnemyAIState_BkGiantAI_GunAttack::EnemyAIState_BkGiantAI_GunAttack() : m_ai(0) {}

void EnemyAIState_BkGiantAI_GunAttack::SetOwner(EnemyBaseAI *ai) {
    BkGiantAI *owner = dynamic_cast<BkGiantAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkGiantAI_RejectAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkGiantAI_RejectAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkGiantAI_RejectAttack *Instance() {
        static EnemyAIState_BkGiantAI_RejectAttack instance;
        return &instance;
    }

    /* 0x4 */ BkGiantAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkGiantAI_RejectAttack, 0x8);

EnemyAIState_BkGiantAI_RejectAttack::EnemyAIState_BkGiantAI_RejectAttack() : m_ai(0) {}

void EnemyAIState_BkGiantAI_RejectAttack::SetOwner(EnemyBaseAI *ai) {
    BkGiantAI *owner = dynamic_cast<BkGiantAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

BkGiantAI::BkGiantAI() {
    field_0x74 = dynamic_cast<BkGiant *>(m_enemy->m_display);
}

BkGiantAI::~BkGiantAI() {}

/* After EnemyBaseAI's version: three counted hits (field_0x2A0) start the RejectAttack state. */
void BkGiantAI::fn_8019E798() {
    EnemyBaseAI::fn_8019E798();
    if (field_0x74->field_0x2A0 >= 3) {
        field_0x74->field_0x2A0 = 0;
        field_0x28.fn_8019F944(EnemyAIState_BkGiantAI_RejectAttack::Instance());
    }
}

void BkGiantAI::fn_8019D4D8() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
}

void BkGiantAI::fn_8019D428() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

/* The BIG_BARREL weapon (2) shoots; the others close in first. */
void BkGiantAI::fn_8019D1C8() {
    if (field_0x74->m_setData.weaponType == 2) {
        field_0x28.fn_8019F944(EnemyAIState_BkGiantAI_GunAttack::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_BkGiantAI_ChaseTarget::Instance());
    }
}

void BkGiantAI::fn_8019CF6C() {
    if (m_enemy->m_status->fn_8017B83C()->Test(2)) {
        field_0x28.fn_8019F9F0();
    }
    EnemyBaseAI::fn_8019CF6C();
}

void EnemyAIState_BkGiantAI_ChaseTarget::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(*m_ai->fn_8017C3C8());
    m_ai->SetTimer(3.0f);
}

void EnemyAIState_BkGiantAI_ChaseTarget::Update() {
    m_ai->m_enemy->fn_8017DE10(*m_ai->fn_8017C3C8());
    m_ai->m_enemy->fn_8019AD0C();
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
    } else if (m_ai->field_0x38.fn_8019F710() < 30.0f) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkGiantAI_StickAttack::Instance());
    } else if (m_ai->IsTimeUp()) {
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_BkGiantAI_ChaseTarget::Exit() {}

void EnemyAIState_BkGiantAI_StickAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
    if (m_ai->field_0x74->m_weapon != 0) {
        m_ai->field_0x74->m_weapon->fn_801AABD4();
    }
}

void EnemyAIState_BkGiantAI_StickAttack::Update() {
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->fn_8019D428();
    } else if (m_ai->m_enemy->m_status->fn_8017B700()) {
        if (m_ai->field_0x38.fn_8019F710() > 30.0f) {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkGiantAI_ChaseTarget::Instance());
        } else {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
        }
    }
}

void EnemyAIState_BkGiantAI_StickAttack::Exit() {
    if (m_ai->field_0x74->m_weapon != 0) {
        m_ai->field_0x74->m_weapon->fn_801AAB68();
    }
}

void EnemyAIState_BkGiantAI_GunAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->SetTimer(1.0f);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_BkGiantAI_GunAttack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->m_enemy->m_display->fn_8017F234(false);
        if (m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C()) || m_ai->IsTimeUp()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
            m_ai->m_enemy->m_display->fn_8017F234(true);
            m_ai->SetTimer(3.0f);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->IsTimeUp() ||
            (m_ai->m_enemy->m_status->fn_8017B708() &&
             fn_8000A980(m_ai->field_0x38.fn_8019F698()) > DegreesToRadians(30.0f))) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
            m_ai->m_enemy->m_display->fn_8017F234(false);
            m_ai->SetTimer(1.0f);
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
        m_ai->field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
    }
}

void EnemyAIState_BkGiantAI_GunAttack::Exit() {
    m_ai->m_enemy->m_display->fn_8017F234(true);
}

void EnemyAIState_BkGiantAI_RejectAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(7, true);
    m_ai->field_0x24 = 0;
    if (m_ai->field_0x74->m_weapon != 0) {
        m_ai->field_0x74->m_weapon->fn_801AABD4();
    }
}

void EnemyAIState_BkGiantAI_RejectAttack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->SetTimer(1.0f);
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->IsTimeUp()) {
            m_ai->field_0x28.fn_8019F898();
        }
        break;
    }
}

void EnemyAIState_BkGiantAI_RejectAttack::Exit() {
    if (m_ai->field_0x74->m_weapon != 0) {
        m_ai->field_0x74->m_weapon->fn_801AAB68();
    }
}

} // namespace BkGiant
