/* GunSoldier::GunSoldierAI and its states (class names from RTTI); original filename unknown. Each
 * state has one instance, constructed on first use by its accessor Instance (name inferred). */
#include "Game/GunSoldierAI.h"
#include "Game/AngleConversion.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/GunSoldier.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace GunSoldier {

class EnemyAIState_GunSoldierAI_ToHinshi : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_ToHinshi();
    virtual ~EnemyAIState_GunSoldierAI_ToHinshi() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_ToHinshi *Instance() {
        static EnemyAIState_GunSoldierAI_ToHinshi instance;
        return &instance;
    }

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_ToHinshi, 0x8);

EnemyAIState_GunSoldierAI_ToHinshi::EnemyAIState_GunSoldierAI_ToHinshi() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_ToHinshi::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunSoldierAI_Hinshi : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_Hinshi();
    virtual ~EnemyAIState_GunSoldierAI_Hinshi() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_Hinshi *Instance() {
        static EnemyAIState_GunSoldierAI_Hinshi instance;
        return &instance;
    }

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_Hinshi, 0x8);

EnemyAIState_GunSoldierAI_Hinshi::EnemyAIState_GunSoldierAI_Hinshi() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_Hinshi::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunSoldierAI_Thanks : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_Thanks();
    virtual ~EnemyAIState_GunSoldierAI_Thanks() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_Thanks *Instance() {
        static EnemyAIState_GunSoldierAI_Thanks instance;
        return &instance;
    }

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_Thanks, 0x8);

EnemyAIState_GunSoldierAI_Thanks::EnemyAIState_GunSoldierAI_Thanks() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_Thanks::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunSoldierAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_Caution();
    virtual ~EnemyAIState_GunSoldierAI_Caution() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_Caution *Instance() {
        static EnemyAIState_GunSoldierAI_Caution instance;
        return &instance;
    }

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_Caution, 0x8);

EnemyAIState_GunSoldierAI_Caution::EnemyAIState_GunSoldierAI_Caution() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_Caution::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunSoldierAI_ChaseTarget : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_ChaseTarget();
    virtual ~EnemyAIState_GunSoldierAI_ChaseTarget() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_ChaseTarget *Instance() {
        static EnemyAIState_GunSoldierAI_ChaseTarget instance;
        return &instance;
    }

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_ChaseTarget, 0x8);

EnemyAIState_GunSoldierAI_ChaseTarget::EnemyAIState_GunSoldierAI_ChaseTarget() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_ChaseTarget::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunSoldierAI_NearAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_NearAttack();
    virtual ~EnemyAIState_GunSoldierAI_NearAttack() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_NearAttack *Instance() {
        static EnemyAIState_GunSoldierAI_NearAttack instance;
        return &instance;
    }

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_NearAttack, 0x8);

EnemyAIState_GunSoldierAI_NearAttack::EnemyAIState_GunSoldierAI_NearAttack() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_NearAttack::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunSoldierAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_Attack();
    virtual ~EnemyAIState_GunSoldierAI_Attack() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_Attack *Instance() {
        static EnemyAIState_GunSoldierAI_Attack instance;
        return &instance;
    }

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_Attack, 0x8);

EnemyAIState_GunSoldierAI_Attack::EnemyAIState_GunSoldierAI_Attack() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_Attack::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunSoldierAI_GoHome : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_GoHome();
    virtual ~EnemyAIState_GunSoldierAI_GoHome() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_GoHome *Instance() {
        static EnemyAIState_GunSoldierAI_GoHome instance;
        return &instance;
    }

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_GoHome, 0x8);

EnemyAIState_GunSoldierAI_GoHome::EnemyAIState_GunSoldierAI_GoHome() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_GoHome::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunSoldierAI_AppearHome : public TEnemyAIState {
  public:
    EnemyAIState_GunSoldierAI_AppearHome();
    virtual ~EnemyAIState_GunSoldierAI_AppearHome() {}
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunSoldierAI_AppearHome *Instance();

    /* 0x4 */ GunSoldierAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunSoldierAI_AppearHome, 0x8);

EnemyAIState_GunSoldierAI_AppearHome::EnemyAIState_GunSoldierAI_AppearHome() : m_ai(0) {}

void EnemyAIState_GunSoldierAI_AppearHome::SetOwner(EnemyBaseAI *ai) {
    GunSoldierAI *owner = dynamic_cast<GunSoldierAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

GunSoldierAI::GunSoldierAI() {
    field_0x7C = dynamic_cast<GunSoldierBase *>(m_enemy->m_display);
}

void GunSoldierAI::fn_8019D4D8() {
    if (field_0x7C->field_0x356) {
        field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Thanks::Instance());
        return;
    }
    switch (field_0x7C->field_0x274) {
    case 0:
        field_0x28.fn_8019F944(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        break;
    case 1:
    case 2:
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_SoldierCommonAI_WaitAction_Moving::Instance());
        break;
    case 4:
        field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_AppearHome::Instance());
        break;
    case 5:
        field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Hinshi::Instance());
        break;
    }
}

void GunSoldierAI::fn_8019CCB4() {
    field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_ToHinshi::Instance());
}

void GunSoldierAI::fn_8019D428() {
    if (field_0x7C->field_0x356) {
        field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Thanks::Instance());
        return;
    }
    switch (field_0x7C->field_0x274) {
    case 0:
    case 4:
        field_0x28.fn_8019F944(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        break;
    case 1:
    case 2:
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_SoldierCommonAI_WaitAction_Moving::Instance());
        break;
    case 5:
        field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Hinshi::Instance());
        break;
    }
}

void GunSoldierAI::fn_8019CB4C() {
    field_0x7C->field_0x356 = 1;
    field_0x28.fn_8019F9F0();
    field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Thanks::Instance());
}

void GunSoldierAI::fn_8019D278() {
    field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Caution::Instance());
}

void GunSoldierAI::fn_80187DEC() {
    if (field_0x7C->field_0x278 == 0 || field_0x7C->field_0x278 == 1) {
        field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_ChaseTarget::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Attack::Instance());
    }
}

/* Unlike the other states' accessors, this one is defined out of the class. The original emits it
 * (0x80187D40, USA) and its destructor's copy between ToHinshi's Enter and fn_80187DEC, where a
 * definition at this place lands (the file's out-of-line functions are emitted in reverse
 * definition order); an accessor defined in the class is emitted after its first caller instead,
 * here its only caller fn_8019D4D8 (0x80188218). */
EnemyAIState_GunSoldierAI_AppearHome *EnemyAIState_GunSoldierAI_AppearHome::Instance() {
    static EnemyAIState_GunSoldierAI_AppearHome instance;
    return &instance;
}

void EnemyAIState_GunSoldierAI_ToHinshi::Enter() {
    m_ai->field_0x28.fn_8019F9FC();
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_80180C58(), true);
}

void EnemyAIState_GunSoldierAI_ToHinshi::Update() {
    if (m_ai->m_enemy->m_movement->fn_80187CBC()) {
        m_ai->m_enemy->m_set->fn_80187CB8();
        m_ai->m_enemy->m_set->fn_80180BE4();
    } else if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Hinshi::Instance());
    }
}

void EnemyAIState_GunSoldierAI_ToHinshi::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
}

void EnemyAIState_GunSoldierAI_Hinshi::Enter() {
    m_ai->field_0x28.fn_8019F9FC();
    m_ai->field_0x7C->fn_801972A8();
    m_ai->m_enemy->m_status->fn_8017B788(0);
    m_ai->m_enemy->m_status->fn_8017B7D8(0, 1);
    if (m_ai->field_0x7C->field_0x357) {
        m_ai->m_enemy->m_status->fn_8017B61C(9, true);
    } else {
        m_ai->m_enemy->m_status->fn_8017B61C(10, true);
    }
    float time = fn_8040EC80(30.0f, 60.0f);
    m_ai->field_0x6C = time;
    m_ai->field_0x70 = time;
}

void EnemyAIState_GunSoldierAI_Hinshi::Update() {
    m_ai->m_enemy->m_status->fn_8017B7D8(0, 1);
    if (m_ai->field_0x6C < 0.0f) {
        float time = fn_8040EC80(30.0f, 60.0f);
        m_ai->field_0x6C = time;
        m_ai->field_0x70 = time;
        fn_8019AA40(m_ai->m_enemy, 0x600F, true);
    }
}

void EnemyAIState_GunSoldierAI_Hinshi::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
    m_ai->m_enemy->m_status->fn_8017B7D8(1, 1);
    m_ai->m_enemy->m_status->fn_8017B788(1);
    m_ai->field_0x7C->fn_80197280();
}

void EnemyAIState_GunSoldierAI_Thanks::Enter() {
    m_ai->m_enemy->m_status->fn_8017B83C()->Set(13);
    m_ai->m_enemy->m_status->fn_8017B7D8(0, 1);
    m_ai->field_0x28.fn_8019F9FC();
    m_ai->m_enemy->m_status->fn_8017B61C(13, true);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_GunSoldierAI_Thanks::Update() {
    m_ai->m_enemy->m_status->fn_8017B7D8(0, 1);
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(14, true);
            m_ai->field_0x24 = 1;
        }
        break;
    case 1: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            float time = fn_8040EC80(5.0f, 15.0f);
            m_ai->field_0x6C = time;
            m_ai->field_0x70 = time;
            m_ai->field_0x24 = 2;
        }
        break;
    }
    case 2: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position) || m_ai->field_0x6C < 0.0f) {
            m_ai->m_enemy->m_status->fn_8017B61C(13, true);
            m_ai->field_0x24 = 0;
        }
        break;
    }
    }
    if (m_ai->m_enemy->m_status->fn_8017B738()) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_ChaseTarget::Instance());
    }
}

void EnemyAIState_GunSoldierAI_Thanks::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
    m_ai->m_enemy->m_status->fn_8017B83C()->Reset(13);
    m_ai->m_enemy->m_status->fn_8017B7D8(1, 1);
}

void EnemyAIState_GunSoldierAI_Caution::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8018019C(), true);
}

void EnemyAIState_GunSoldierAI_Caution::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    if (m_ai->field_0x7C->field_0x278 == 0 || m_ai->field_0x7C->field_0x278 == 1) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_ChaseTarget::Instance());
    } else if (m_ai->m_enemy->m_status->fn_8017B708()) {
        m_ai->fn_80187DEC();
    }
}

void EnemyAIState_GunSoldierAI_Caution::Exit() {}

void EnemyAIState_GunSoldierAI_ChaseTarget::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
}

void EnemyAIState_GunSoldierAI_ChaseTarget::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_GoHome::Instance());
    } else if (m_ai->field_0x38.fn_8019F710() < 15.0f) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_NearAttack::Instance());
    }
}

void EnemyAIState_GunSoldierAI_ChaseTarget::Exit() {}

void EnemyAIState_GunSoldierAI_NearAttack::Enter() {
    m_ai->field_0x7C->field_0x344 = lbl_8057D6A0.field_0x88.field_0x0 & 1;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
}

void EnemyAIState_GunSoldierAI_NearAttack::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_GoHome::Instance());
        return;
    }
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        if (m_ai->field_0x38.fn_8019F710() > 20.0f) {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_ChaseTarget::Instance());
        } else {
            m_ai->field_0x7C->field_0x344 = lbl_8057D6A0.field_0x88.field_0x0 & 1;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
        }
    }
}

void EnemyAIState_GunSoldierAI_NearAttack::Exit() {}

void EnemyAIState_GunSoldierAI_Attack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->m_display->fn_8017F234(false);
    m_ai->field_0x7C->field_0x358 = 0;
    m_ai->field_0x6C = 1.0f;
    m_ai->field_0x70 = 1.0f;
    m_ai->field_0x24 = 0;
}

void EnemyAIState_GunSoldierAI_Attack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->m_enemy->m_display->fn_8017F234(false);
        if (m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C()) ||
            m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x7C->field_0x344 = lbl_8057D6A0.field_0x88.field_0x0 & 1;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
            m_ai->m_enemy->m_display->fn_8017F234(true);
            m_ai->field_0x6C = 3.0f;
            m_ai->field_0x70 = 3.0f;
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->field_0x6C < 0.0f ||
            (m_ai->m_enemy->m_status->fn_8017B708() &&
             fn_8000A980(m_ai->field_0x38.fn_8019F698()) > DegreesToRadians(30.0f))) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
            m_ai->m_enemy->m_display->fn_8017F234(false);
            m_ai->field_0x7C->field_0x358 = 0;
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
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_GoHome::Instance());
    }
}

void EnemyAIState_GunSoldierAI_Attack::Exit() {
    m_ai->field_0x7C->field_0x358 = 0;
    m_ai->m_enemy->m_display->fn_8017F234(true);
}

void EnemyAIState_GunSoldierAI_GoHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

void EnemyAIState_GunSoldierAI_GoHome::Update() {
    Fn8040Vector3 direction = m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy);
    m_ai->field_0x60.fn_8019F53C(&direction);
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunSoldierAI_Caution::Instance());
    } else {
        direction.y = 0.0f;
        if (fn_8040CF50(direction) < 10.0f) {
            m_ai->fn_8019D428();
        }
    }
}

void EnemyAIState_GunSoldierAI_GoHome::Exit() {}

void EnemyAIState_GunSoldierAI_AppearHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

void EnemyAIState_GunSoldierAI_AppearHome::Update() {
    Fn8040Vector3 direction = m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy);
    m_ai->field_0x60.fn_8019F53C(&direction);
    direction.y = 0.0f;
    if (fn_8040CF50(direction) < 10.0f) {
        m_ai->fn_80187DEC();
    }
}

void EnemyAIState_GunSoldierAI_AppearHome::Exit() {}

} // namespace GunSoldier
