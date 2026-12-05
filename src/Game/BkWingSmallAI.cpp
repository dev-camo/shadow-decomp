/* BkWingSmallAI, the AI of the BK_WINGSMALL enemy, and its Caution, Attack and MoveOnPath states
 * (class names from RTTI); original filename unknown. */
#include "Game/BkWingSmallAI.h"
#include "Game/BkWingSmall.h"
#include "Game/Enemy.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/FlyerCommonBase.h"
#include "Game/TEnemyAIState.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

class EnemyAIState_BkWingSmallAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_BkWingSmallAI_Caution();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingSmallAI_Caution *Instance();

    /* 0x4 */ BkWingSmallAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingSmallAI_Caution, 0x8);

EnemyAIState_BkWingSmallAI_Caution::EnemyAIState_BkWingSmallAI_Caution() : m_ai(0) {}

void EnemyAIState_BkWingSmallAI_Caution::SetOwner(EnemyBaseAI *ai) {
    BkWingSmallAI *owner = dynamic_cast<BkWingSmallAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWingSmallAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_BkWingSmallAI_Attack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingSmallAI_Attack *Instance();

    /* 0x4 */ BkWingSmallAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingSmallAI_Attack, 0x8);

EnemyAIState_BkWingSmallAI_Attack::EnemyAIState_BkWingSmallAI_Attack() : m_ai(0) {}

void EnemyAIState_BkWingSmallAI_Attack::SetOwner(EnemyBaseAI *ai) {
    BkWingSmallAI *owner = dynamic_cast<BkWingSmallAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWingSmallAI_MoveOnPath : public TEnemyAIState {
  public:
    EnemyAIState_BkWingSmallAI_MoveOnPath();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingSmallAI_MoveOnPath *Instance();

    /* 0x4 */ BkWingSmallAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingSmallAI_MoveOnPath, 0x8);

EnemyAIState_BkWingSmallAI_MoveOnPath::EnemyAIState_BkWingSmallAI_MoveOnPath() : m_ai(0) {}

void EnemyAIState_BkWingSmallAI_MoveOnPath::SetOwner(EnemyBaseAI *ai) {
    BkWingSmallAI *owner = dynamic_cast<BkWingSmallAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

BkWingSmallAI::BkWingSmallAI() {
    field_0x8C = dynamic_cast<BkWingSmallBase *>(m_enemy->m_display);
}

EnemyAIState_BkWingSmallAI_MoveOnPath *EnemyAIState_BkWingSmallAI_MoveOnPath::Instance() {
    static EnemyAIState_BkWingSmallAI_MoveOnPath instance;
    return &instance;
}

void BkWingSmallAI::fn_8019D428() {
    if (field_0x8C->fn_80183ACC()) {
        field_0x28.fn_8019F944(EnemyAIState_BkWingSmallAI_MoveOnPath::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_FlyerCommonAI_WaitFloating::Instance());
    }
}

void BkWingSmallAI::fn_8019D278() {
    field_0x28.fn_8019F944(EnemyAIState_BkWingSmallAI_Caution::Instance());
}

void EnemyAIState_BkWingSmallAI_Caution::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x8C->fn_8018019C(), true);
    fn_8019A954(m_ai->m_enemy, 0x603F, true);
}

EnemyAIState_BkWingSmallAI_Attack *EnemyAIState_BkWingSmallAI_Attack::Instance() {
    static EnemyAIState_BkWingSmallAI_Attack instance;
    return &instance;
}

void EnemyAIState_BkWingSmallAI_Caution::Update() {
    m_ai->field_0x60.fn_8019F2E0(m_ai->field_0x38.fn_8019F65C());
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWingSmallAI_Attack::Instance());
    }
}

void EnemyAIState_BkWingSmallAI_Caution::Exit() {}

void EnemyAIState_BkWingSmallAI_Attack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x8C->fn_8017FA78(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->fn_80196628(-1.0f) + Fn8040Vector3(0.0f, 5.0f, 0.0f));
    fn_8019AA40(m_ai->m_enemy, 0x603D, true);
    m_ai->field_0x6C = 3.0f;
    m_ai->field_0x70 = 3.0f;
    m_ai->field_0x24 = 0;
}

void EnemyAIState_BkWingSmallAI_Attack::Update() {
    float distance = fn_8019B24C(m_ai->m_enemy, &m_ai->m_enemy->field_0x6C);
    m_ai->field_0x90 = m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy);
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->field_0x60.fn_8019F2E0(&m_ai->field_0x90);
        if (distance < 2.0f || m_ai->field_0x6C < 0.0f) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x8C->fn_8017E14C(), true);
            if (m_ai->field_0x8C->fn_80183ACC()) {
                Fn8040Vector3 position;
                m_ai->field_0x8C->fn_80193434(&position);
                m_ai->m_enemy->fn_8017DE10(position);
            } else {
                m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
            }
            m_ai->field_0x24++;
        }
        AddVector(
            fn_80181F0C(m_ai->m_enemy),
            fn_8040CEE8(m_ai->field_0x90) *
                fn_80181F18(m_ai->field_0x8C->fn_8019166C() * m_ai->GetField0x20(), distance));
        break;
    case 1:
        if (m_ai->field_0x60.fn_8019F2E0(&m_ai->field_0x90)) {
            m_ai->field_0x6C = 3.0f;
            m_ai->field_0x70 = 3.0f;
            if (m_ai->field_0x8C->fn_80183ACC()) {
                m_ai->field_0x24 = 2;
            } else {
                m_ai->field_0x24 = 3;
            }
        }
        break;
    case 2:
        AddVector(fn_80181F0C(m_ai->m_enemy), fn_8040CEE8(m_ai->field_0x90) *
                                                  m_ai->m_enemy->m_parameter->fn_80181F04() *
                                                  m_ai->GetField0x20());
        break;
    case 3:
        if (distance < 2.0f || m_ai->field_0x6C < 0.0f) {
            m_ai->fn_8019D428();
        }
        AddVector(fn_80181F0C(m_ai->m_enemy),
                  fn_8040CEE8(m_ai->field_0x90) *
                      fn_80181F18(m_ai->m_enemy->m_parameter->fn_80181F04() * m_ai->GetField0x20(),
                                  distance));
        break;
    }
}

void EnemyAIState_BkWingSmallAI_Attack::Exit() {}

void EnemyAIState_BkWingSmallAI_MoveOnPath::Enter() {
    m_ai->field_0x24 = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    FlyerCommonBase *base = m_ai->field_0x74;
    base->field_0x2F8 = 1.0f;
    base->field_0x2FC = 1.0f;
}

EnemyAIState_BkWingSmallAI_Caution *EnemyAIState_BkWingSmallAI_Caution::Instance() {
    static EnemyAIState_BkWingSmallAI_Caution instance;
    return &instance;
}

void EnemyAIState_BkWingSmallAI_MoveOnPath::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->field_0x74->fn_80193720()) {
            m_ai->field_0x24++;
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWingSmallAI_Caution::Instance());
        }
        break;
    }
    m_ai->field_0x74->fn_80193460(m_ai->GetField0x20());
}

void EnemyAIState_BkWingSmallAI_MoveOnPath::Exit() {}
