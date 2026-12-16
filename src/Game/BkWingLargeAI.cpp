/* BkWingLargeAI, the AI of the BK_WINGLARGE enemy, and its ResistVacuum, Caution, Attack and
 * DeadToAirWing states (class names from RTTI); original filename unknown. */
#include "Game/BkWingLargeAI.h"
#include "Game/BkWingLarge.h"
#include "Game/CharCommand.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/Gadget.h"
#include "Game/TEnemyAIState.h"
#include "Game/Unk802CD448.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/VehicleTask.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

class EnemyAIState_BkWingLargeAI_ResistVacuum : public TEnemyAIState {
  public:
    EnemyAIState_BkWingLargeAI_ResistVacuum();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingLargeAI_ResistVacuum *Instance() {
        static EnemyAIState_BkWingLargeAI_ResistVacuum instance;
        return &instance;
    }

    /* 0x4 */ BkWingLargeAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingLargeAI_ResistVacuum, 0x8);

EnemyAIState_BkWingLargeAI_ResistVacuum::EnemyAIState_BkWingLargeAI_ResistVacuum() : m_ai(0) {}

void EnemyAIState_BkWingLargeAI_ResistVacuum::SetOwner(EnemyBaseAI *ai) {
    BkWingLargeAI *owner = dynamic_cast<BkWingLargeAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWingLargeAI_Caution : public TEnemyAIState {
  public:
    EnemyAIState_BkWingLargeAI_Caution();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingLargeAI_Caution *Instance() {
        static EnemyAIState_BkWingLargeAI_Caution instance;
        return &instance;
    }

    /* 0x4 */ BkWingLargeAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingLargeAI_Caution, 0x8);

EnemyAIState_BkWingLargeAI_Caution::EnemyAIState_BkWingLargeAI_Caution() : m_ai(0) {}

void EnemyAIState_BkWingLargeAI_Caution::SetOwner(EnemyBaseAI *ai) {
    BkWingLargeAI *owner = dynamic_cast<BkWingLargeAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWingLargeAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_BkWingLargeAI_Attack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingLargeAI_Attack *Instance() {
        static EnemyAIState_BkWingLargeAI_Attack instance;
        return &instance;
    }

    /* 0x4 */ BkWingLargeAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingLargeAI_Attack, 0x8);

EnemyAIState_BkWingLargeAI_Attack::EnemyAIState_BkWingLargeAI_Attack() : m_ai(0) {}

void EnemyAIState_BkWingLargeAI_Attack::SetOwner(EnemyBaseAI *ai) {
    BkWingLargeAI *owner = dynamic_cast<BkWingLargeAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWingLargeAI_DeadToAirWing : public TEnemyAIState {
  public:
    EnemyAIState_BkWingLargeAI_DeadToAirWing();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWingLargeAI_DeadToAirWing *Instance() {
        static EnemyAIState_BkWingLargeAI_DeadToAirWing instance;
        return &instance;
    }

    /* 0x4 */ BkWingLargeAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWingLargeAI_DeadToAirWing, 0x8);

EnemyAIState_BkWingLargeAI_DeadToAirWing::EnemyAIState_BkWingLargeAI_DeadToAirWing() : m_ai(0) {}

void EnemyAIState_BkWingLargeAI_DeadToAirWing::SetOwner(EnemyBaseAI *ai) {
    BkWingLargeAI *owner = dynamic_cast<BkWingLargeAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

BkWingLargeAI::BkWingLargeAI() {
    field_0x8C = dynamic_cast<BkWingLargeBase *>(m_enemy->m_display);
}

void BkWingLargeAI::fn_8019DC9C(CharCommand &command) {
    switch (command.m_type) {
    case 0x14:
        if (!field_0x8C->fn_80183ACC()) {
            field_0x28.fn_8019F944(EnemyAIState_BkWingLargeAI_ResistVacuum::Instance());
            command.m_flags |= 2;
            return;
        }
        break;
    }
    FlyerCommonAI::fn_8019DC9C(command);
}

void BkWingLargeAI::fn_8019D428() {
    if (field_0x8C->fn_80183ACC()) {
        field_0x28.fn_8019F944(EnemyAIState_FlyerCommonAI_MoveOnPath::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_FlyerCommonAI_WaitFloating::Instance());
    }
}

void BkWingLargeAI::fn_8019D278() {
    if (field_0x8C->fn_80183AC4()) {
        field_0x28.fn_8019F944(EnemyAIState_BkWingLargeAI_Caution::Instance());
    }
}

void BkWingLargeAI::fn_8019CCB4() {
    if (field_0x8C->m_setData.field_0x38 & 0xF) {
        field_0x28.fn_8019F944(EnemyAIState_BkWingLargeAI_DeadToAirWing::Instance());
    } else {
        FlyerCommonAI::fn_8019CCB4();
    }
}

/* Matching workaround: DeadToAirWing::Update calls this function at 0x80180BA4 (USA,
 * GUPE8P). Level 1 alone expands the call and grows Update from 248 to 464 bytes. Disabling
 * automatic inlining for the whole file changes nine functions. Limiting it to this function
 * preserves all 46 bodies. Revisit if the original settings or a form that keeps the call
 * with the file defaults are found. */
#pragma auto_inline off
void BkWingLargeAI::fn_801811C4() {
    int type = 8;
    if ((field_0x8C->m_setData.field_0x38 >> 4) & 0xF) {
        type = 9;
    }
    Vehicle::VehicleTask *task = fn_801B48D4(type);
    if (task != 0) {
        task->fn_801B5D24(fn_8017C690(m_enemy), fn_8017C684(m_enemy));
        task->fn_801B5CE8();
        UnkGadgetOwner_800C9CD0 *owner = m_enemy->m_set->fn_8017D788();
        if (owner != 0) {
            task->fn_801B5D1C(fn_800C9938(owner));
        } else {
            task->fn_801B5D1C(500.0f);
        }
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6045, fn_8017C690(m_enemy), 0,
                    1);
        m_enemy->m_display->fn_801812C8();
    }
}
#pragma auto_inline reset

void EnemyAIState_BkWingLargeAI_ResistVacuum::Enter() {
    m_ai->m_enemy->m_display->fn_80181038()->fn_802CD21C(3.0f);
    if (m_ai->m_enemy->m_status->fn_8017B6F8() != 3) {
        m_ai->m_enemy->m_status->fn_8017B61C(3, true);
    }
    m_ai->SetTimer(1.0f);
}

void EnemyAIState_BkWingLargeAI_ResistVacuum::Update() {
    Fn8040Vector3 direction(fn_80016284(*m_ai->field_0x38.fn_8019F65C()));
    m_ai->field_0x60.fn_8019F2E0(&direction);
    if (m_ai->IsTimeUp()) {
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_BkWingLargeAI_ResistVacuum::Exit() {
    m_ai->m_enemy->m_display->fn_80181038()->fn_802CD21C(1.0f);
}

void EnemyAIState_BkWingLargeAI_Caution::Enter() {
    m_ai->SetTimer(1.0f);
}

void EnemyAIState_BkWingLargeAI_Caution::Update() {
    Fn8040Vector3 direction(*m_ai->field_0x38.fn_8019F65C());
    direction.y += 10.0f;
    m_ai->field_0x60.fn_8019F2E0(&direction);
    if (m_ai->IsTimeUp()) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWingLargeAI_Attack::Instance());
    }
}

void EnemyAIState_BkWingLargeAI_Caution::Exit() {}

void EnemyAIState_BkWingLargeAI_Attack::Enter() {
    m_ai->field_0x8C->fn_80183AD4();
    fn_8019AA40(m_ai->m_enemy, 0x6044, true);
}

void EnemyAIState_BkWingLargeAI_Attack::Update() {
    Fn8040Vector3 direction(*m_ai->field_0x38.fn_8019F65C());
    direction.y += 5.0f;
    m_ai->field_0x60.fn_8019F2E0(&direction);
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->fn_8019D428();
        } else {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWingLargeAI_Caution::Instance());
        }
    }
}

void EnemyAIState_BkWingLargeAI_Attack::Exit() {
    m_ai->field_0x8C->fn_80183A58();
}

void EnemyAIState_BkWingLargeAI_DeadToAirWing::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_80180C58(), true);
}

void EnemyAIState_BkWingLargeAI_DeadToAirWing::Update() {
    fn_8017C684(m_ai->m_enemy)->x = fn_8040F314(fn_8017C684(m_ai->m_enemy)->x, 0.0f, 0.5f);
    fn_8017C684(m_ai->m_enemy)->z = fn_8040F314(fn_8017C684(m_ai->m_enemy)->z, 0.0f, 0.5f);
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->fn_801811C4();
        m_ai->m_enemy->m_set->fn_80180BE4();
    }
}

void EnemyAIState_BkWingLargeAI_DeadToAirWing::Exit() {}
