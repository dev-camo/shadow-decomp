/* EggPawnAI, the AI of the EGG_PAWN enemy, and its three attack states (class names from RTTI);
 * original filename unknown. */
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
    field_0x7C = dynamic_cast<EggPawnBase *>(m_enemy->m_display);
}

EggPawnAI::~EggPawnAI() {}

void EggPawnAI::fn_8019D4D8() {
    switch (field_0x7C->fn_8017C8C4()) {
    case 0:
        if (field_0x7C->fn_8017C3CC() == 0) {
            field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
        } else {
            field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Instance());
        }
        break;
    case 1:
    case 2:
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_ReturnHome::Instance());
        break;
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_ReturnHomeDash::Instance());
        break;
    default:
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
        break;
    }
}

void EggPawnAI::fn_8019D428() {
    if (field_0x7C->fn_8017C3CC() == 0) {
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Standing::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_EnemyWalkerAI_WaitAction_Moving::Instance());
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

void EggPawnAI::fn_8019D1C8() {
    switch (field_0x7C->fn_8017C8BC()) {
    case 0:
        field_0x28.fn_8019F944(EnemyAIState_EggPawnAI_DashAttack::Instance());
        break;
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_EggPawnAI_TukiAttack::Instance());
        break;
    default:
        field_0x28.fn_8019F944(EnemyAIState_EggPawnAI_WeaponAttack::Instance());
        break;
    }
}

void EnemyAIState_EggPawnAI_DashAttack::Enter() {
    if (m_ai->field_0x7C->fn_8017C8B4()) {
        m_ai->m_enemy->m_status->fn_8017B61C(13, true);
    } else {
        m_ai->m_enemy->m_status->fn_8017B61C(12, true);
    }
    m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
    m_ai->field_0x6C = 3.0f;
    m_ai->field_0x70 = 3.0f;
    m_ai->field_0x24 = 0;
}

void EnemyAIState_EggPawnAI_DashAttack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->field_0x6C < 0.0f || m_ai->field_0x7C->fn_8019AD0C()) {
            m_ai->field_0x6C = 1.0f;
            m_ai->field_0x70 = 1.0f;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
            m_ai->field_0x24++;
        }
        break;
    case 1: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->fn_8019D428();
        } else if (m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x6C = 3.0f;
            m_ai->field_0x70 = 3.0f;
            m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
            if (m_ai->field_0x7C->fn_8017C8B4()) {
                m_ai->m_enemy->m_status->fn_8017B61C(13, true);
            } else {
                m_ai->m_enemy->m_status->fn_8017B61C(12, true);
            }
            m_ai->field_0x24--;
        }
        break;
    }
    }
}

void EnemyAIState_EggPawnAI_DashAttack::Exit() {}

void EnemyAIState_EggPawnAI_TukiAttack::Enter() {
    if (m_ai->field_0x7C->fn_8017C8B4()) {
        m_ai->m_enemy->m_status->fn_8017B61C(13, true);
    } else {
        m_ai->m_enemy->m_status->fn_8017B61C(12, true);
    }
    m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
    m_ai->field_0x6C = 3.0f;
    m_ai->field_0x70 = 3.0f;
    m_ai->field_0x24 = 0;
}

void EnemyAIState_EggPawnAI_TukiAttack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->field_0x6C < 0.0f || m_ai->field_0x38.fn_8019F710() < 15.0f ||
            m_ai->field_0x7C->fn_8019AD0C()) {
            m_ai->m_enemy->m_status->fn_8017B61C(14, true);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->field_0x6C = 1.0f;
            m_ai->field_0x70 = 1.0f;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
            m_ai->field_0x24++;
        }
        break;
    case 2: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->fn_8019D428();
        } else if (m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x6C = 3.0f;
            m_ai->field_0x70 = 3.0f;
            m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f));
            if (m_ai->field_0x7C->fn_8017C8B4()) {
                m_ai->m_enemy->m_status->fn_8017B61C(13, true);
            } else {
                m_ai->m_enemy->m_status->fn_8017B61C(12, true);
            }
            m_ai->field_0x24 = 0;
        }
        break;
    }
    }
}

void EnemyAIState_EggPawnAI_TukiAttack::Exit() {}

void EnemyAIState_EggPawnAI_WeaponAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x7C->fn_8017FA78(), true);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_EggPawnAI_WeaponAttack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x7C->fn_8017EE98(), true);
            m_ai->m_enemy->fn_8017DE10(
                fn_8019AADC(m_ai->field_0x7C, fn_8017C690(m_ai->m_enemy), 30.0f));
            m_ai->field_0x6C = 2.0f;
            m_ai->field_0x70 = 2.0f;
            m_ai->field_0x24++;
        }
        break;
    case 1: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->fn_8019D428();
        } else if (m_ai->field_0x7C->fn_8019AD0C() || m_ai->field_0x6C < 0.0f) {
            fn_8019B0B0(m_ai->m_enemy, m_ai->field_0x38.fn_8019F65C());
            m_ai->field_0x24++;
        }
        break;
    }
    case 2:
        if (m_ai->field_0x7C->fn_8019ABF4()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x7C->fn_8017FA78(), true);
            m_ai->field_0x24 = 0;
        }
        break;
    }
}

void EnemyAIState_EggPawnAI_WeaponAttack::Exit() {}

/* Matching workaround: placeholder storage for the last 12 twelve-byte slots of this file's .bss
 * (USA (GUPE8P) 0x80580530-0x805805C0). The .bss holds the destructor records of the state
 * accessors' instance statics, and the linker keeps it whole because fn_8019D4D8 forms the address
 * of its start (0x805803F8) as a base. The three attack states' records, which their accessors
 * register, are the last identified ones (DashAttack's at 0x8058050C, then TukiAttack's and
 * WeaponAttack's), and the .bss ends 12 slots after them; nothing in the DOL reads or writes those
 * slots or identifies what they hold. Revisit when the objects they belong to are identified. */
static UnkEnemyAIRecord s_unkRecordsTail[12];
