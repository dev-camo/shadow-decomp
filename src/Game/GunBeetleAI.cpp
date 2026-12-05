/* GunBeetleAI, the AI of the GUN_BEETLE enemy, and its Attack and Caution states (class names
 * from RTTI); original filename unknown. */
#include "Game/GunBeetleAI.h"
#include "Game/GunBeetle.h"
#include "Game/Enemy.h"
#include "Game/TEnemyAIState.h"
#include "layout_check.h"

class EnemyAIState_GunBeetleAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_GunBeetleAI_Attack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBeetleAI_Attack *Instance();

    /* 0x4 */ GunBeetleAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBeetleAI_Attack, 0x8);

class EnemyAIState_GunBeetleAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_GunBeetleAI_Caution();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBeetleAI_Caution *Instance();

    /* 0x4 */ GunBeetleAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBeetleAI_Caution, 0x8);

EnemyAIState_GunBeetleAI_Caution::EnemyAIState_GunBeetleAI_Caution() : m_ai(0) {}

void EnemyAIState_GunBeetleAI_Caution::SetOwner(EnemyBaseAI *ai) {
    GunBeetleAI *owner = dynamic_cast<GunBeetleAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EnemyAIState_GunBeetleAI_Attack::EnemyAIState_GunBeetleAI_Attack() : m_ai(0) {}

void EnemyAIState_GunBeetleAI_Attack::SetOwner(EnemyBaseAI *ai) {
    GunBeetleAI *owner = dynamic_cast<GunBeetleAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

GunBeetleAI::GunBeetleAI() {
    field_0x8C = dynamic_cast<GunBeetleBase *>(m_enemy->m_display);
}

void GunBeetleAI::fn_8019D428() {
    if (field_0x8C->fn_80183ACC()) {
        field_0x28.fn_8019F944(EnemyAIState_FlyerCommonAI_MoveOnPath::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_FlyerCommonAI_WaitFloating::Instance());
    }
}

void GunBeetleAI::fn_8019D278() {
    field_0x28.fn_8019F944(EnemyAIState_GunBeetleAI_Caution::Instance());
}

void EnemyAIState_GunBeetleAI_Caution::Enter() {
    m_ai->field_0x6C = 1.0f;
    m_ai->field_0x70 = 1.0f;
}

EnemyAIState_GunBeetleAI_Attack *EnemyAIState_GunBeetleAI_Attack::Instance() {
    static EnemyAIState_GunBeetleAI_Attack instance;
    return &instance;
}

void EnemyAIState_GunBeetleAI_Caution::Update() {
    Fn8040Vector3 direction(*m_ai->field_0x38.fn_8019F65C());
    direction.y += 10.0f;
    m_ai->field_0x60.fn_8019F2E0(&direction);
    if (m_ai->field_0x6C < 0.0f) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_GunBeetleAI_Attack::Instance());
    }
}

void EnemyAIState_GunBeetleAI_Caution::Exit() {}

void EnemyAIState_GunBeetleAI_Attack::Enter() {
    m_ai->field_0x6C = 3.0f;
    m_ai->field_0x70 = 3.0f;
    m_ai->field_0x24 = 0;
    m_ai->field_0x8C->fn_80183AD4();
}

EnemyAIState_GunBeetleAI_Caution *EnemyAIState_GunBeetleAI_Caution::Instance() {
    static EnemyAIState_GunBeetleAI_Caution instance;
    return &instance;
}

void EnemyAIState_GunBeetleAI_Attack::Update() {
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_FlyerCommonAI_WaitFloating::Instance());
    } else {
        Fn8040Vector3 direction(*m_ai->field_0x38.fn_8019F65C());
        direction.y += 10.0f;
        m_ai->field_0x60.fn_8019F2E0(&direction);
        if (m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_GunBeetleAI_Caution::Instance());
        }
    }
}

void EnemyAIState_GunBeetleAI_Attack::Exit() {
    m_ai->field_0x8C->fn_80183A58();
}
