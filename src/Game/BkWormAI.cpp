/* BkWormAI, the AI of the BK_WORM enemy, and its WaitAppear, Appear, WaitStanding, Attack,
 * AfterAttack and Move states (class names from RTTI); original filename unknown. */
#include "Game/BkWormAI.h"
#include "Game/AngleConversion.h"
#include "Game/BkWorm.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/TEnemyAIState.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

class EnemyAIState_BkWormAI_WaitAppear : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_WaitAppear();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_WaitAppear *Instance() {
        static EnemyAIState_BkWormAI_WaitAppear instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_WaitAppear, 0x8);

EnemyAIState_BkWormAI_WaitAppear::EnemyAIState_BkWormAI_WaitAppear() : m_ai(0) {}

void EnemyAIState_BkWormAI_WaitAppear::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_Appear : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_Appear();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_Appear *Instance() {
        static EnemyAIState_BkWormAI_Appear instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_Appear, 0x8);

EnemyAIState_BkWormAI_Appear::EnemyAIState_BkWormAI_Appear() : m_ai(0) {}

void EnemyAIState_BkWormAI_Appear::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_WaitStanding : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_WaitStanding();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_WaitStanding *Instance() {
        static EnemyAIState_BkWormAI_WaitStanding instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_WaitStanding, 0x8);

EnemyAIState_BkWormAI_WaitStanding::EnemyAIState_BkWormAI_WaitStanding() : m_ai(0) {}

void EnemyAIState_BkWormAI_WaitStanding::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_Attack : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_Attack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_Attack *Instance() {
        static EnemyAIState_BkWormAI_Attack instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_Attack, 0x8);

EnemyAIState_BkWormAI_Attack::EnemyAIState_BkWormAI_Attack() : m_ai(0) {}

void EnemyAIState_BkWormAI_Attack::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_AfterAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_AfterAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_AfterAttack *Instance() {
        static EnemyAIState_BkWormAI_AfterAttack instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_AfterAttack, 0x8);

EnemyAIState_BkWormAI_AfterAttack::EnemyAIState_BkWormAI_AfterAttack() : m_ai(0) {}

void EnemyAIState_BkWormAI_AfterAttack::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkWormAI_Move : public TEnemyAIState {
  public:
    EnemyAIState_BkWormAI_Move();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkWormAI_Move *Instance() {
        static EnemyAIState_BkWormAI_Move instance;
        return &instance;
    }

    /* 0x4 */ BkWormAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkWormAI_Move, 0x8);

EnemyAIState_BkWormAI_Move::EnemyAIState_BkWormAI_Move() : m_ai(0) {}

void EnemyAIState_BkWormAI_Move::SetOwner(EnemyBaseAI *ai) {
    BkWormAI *owner = dynamic_cast<BkWormAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

BkWormAI::BkWormAI() {
    field_0x74 = dynamic_cast<BkWormBase *>(m_enemy->m_display);
    field_0x7C = 1;
}

void BkWormAI::fn_8019D4D8() {
    m_enemy->m_status->fn_8017B61C(2, true);
    field_0x28.fn_8019F944(EnemyAIState_BkWormAI_WaitAppear::Instance());
}

void BkWormAI::fn_8019D428() {
    if (field_0x7C) {
        field_0x28.fn_8019F944(EnemyAIState_BkWormAI_WaitAppear::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_BkWormAI_WaitStanding::Instance());
    }
}

void BkWormAI::fn_8019CCB4() {
    m_enemy->m_display->fn_801834D4();
    m_enemy->m_set->fn_80180BE4();
}

/* Matching workaround: as in BkWingLargeAI (#2570), keep the call to this accessor.
 * Level one alone shortens fn_80183300 from 364 to 360 bytes. Disabling automatic inlining
 * throughout the file changes nine functions. Revisit if the original settings are found or
 * the default compiler options retain this call. */
#pragma auto_inline off
float fn_8018346C(const Enemy *enemy) {
    return enemy->m_boundary.field_0x0.field_0x18;
}
#pragma auto_inline reset

void BkWormAI::fn_80183300(Fn8040Vector3 *out) {
    Fn8040Vector3 offset(m_enemy->field_0x48 - *fn_8017C690(m_enemy));
    offset.y = 0.0f;
    if (fn_8040CF50(offset) < fn_8018346C(m_enemy) - 50.0f) {
        *out = *fn_8017C690(m_enemy) + fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, 50.0f),
                                                   fn_8040EC80(0.0f, DegreesToRadians(360.0f)));
    } else {
        fn_8040CE74(&offset);
        fn_8040CE38(&offset, 50.0f);
        *out = *fn_8017C690(m_enemy) +
               fn_8040D0AC(offset,
                           fn_8040EC80(0.0f, DegreesToRadians(90.0f)) - DegreesToRadians(45.0f));
    }
}

/* Matching workaround: level one expands this load and shortens WaitAppear::Enter from
 * 192 to 188 bytes. As in BkWingLargeAI (#2570), limit the setting to the callee. Revisit
 * if the original settings are found or the default compiler options retain the call. */
#pragma auto_inline off
float BkWormBase::fn_801832F8() {
    return m_setData.intervalSec;
}
#pragma auto_inline reset

void EnemyAIState_BkWormAI_WaitAppear::Enter() {
    BkWormAI *ai = m_ai;
    ai->m_enemy->m_status->fn_8017B718(1);
    ai->m_enemy->m_status->fn_8017B7D8(0, 0);
    ai->m_enemy->m_status->fn_801A7F64(false);
    m_ai->field_0x7C = 1;
    float time = m_ai->field_0x74->fn_801832F8();
    m_ai->SetTimer(time);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_BkWormAI_WaitAppear::Update() {
    switch (m_ai->field_0x24) {
    case 0: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position) && m_ai->IsTimeUp()) {
            m_ai->field_0x74->fn_801927CC(fn_8017C690(m_ai->m_enemy), 1);
            m_ai->SetTimer(1.0f);
            m_ai->field_0x24++;
        }
        break;
    }
    case 1:
        if (m_ai->IsTimeUp()) {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWormAI_Appear::Instance());
        }
        break;
    }
}

void EnemyAIState_BkWormAI_WaitAppear::Exit() {}

void EnemyAIState_BkWormAI_Appear::Enter() {
    BkWormAI *ai = m_ai;
    ai->m_enemy->m_status->fn_8017B718(0);
    ai->m_enemy->m_status->fn_8017B7D8(1, 1);
    ai->m_enemy->m_status->fn_801A7F64(true);
    Unk801A4430 *display = m_ai->m_enemy->m_display->fn_8017CC74();
    display->m_enabled = true;
    m_ai->field_0x7C = 0;
    m_ai->m_enemy->m_status->fn_8017B61C(1, true);
    fn_8017C684(m_ai->m_enemy)->y = -fn_8019B1D8(m_ai->m_enemy, m_ai->field_0x38.fn_8019F65C());
}

void EnemyAIState_BkWormAI_Appear::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWormAI_WaitStanding::Instance());
    }
}

void EnemyAIState_BkWormAI_Appear::Exit() {}

void EnemyAIState_BkWormAI_WaitStanding::Enter() {
    float time = fn_8040EC80(1.0f, 3.0f);
    m_ai->SetTimer(time);
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
}

void EnemyAIState_BkWormAI_WaitStanding::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    if (m_ai->IsTimeUp()) {
        m_ai->field_0x78 = m_ai->field_0x74->m_setData.attackTimes;
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWormAI_Attack::Instance());
    }
}

void EnemyAIState_BkWormAI_WaitStanding::Exit() {}

void EnemyAIState_BkWormAI_Attack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(3, true);
}

void EnemyAIState_BkWormAI_Attack::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWormAI_AfterAttack::Instance());
    }
}

void EnemyAIState_BkWormAI_Attack::Exit() {}

void EnemyAIState_BkWormAI_AfterAttack::Enter() {
    float time = fn_8040EC80(0.8f, 1.2f);
    m_ai->SetTimer(time);
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
}

void EnemyAIState_BkWormAI_AfterAttack::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    if (m_ai->IsTimeUp()) {
        if (--m_ai->field_0x78 < 1) {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWormAI_Move::Instance());
        } else {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWormAI_Attack::Instance());
        }
    }
}

void EnemyAIState_BkWormAI_AfterAttack::Exit() {}

void EnemyAIState_BkWormAI_Move::Enter() {
    m_ai->field_0x28.fn_8019F9FC();
    float time = fn_8040EC80(0.8f, 1.2f);
    m_ai->SetTimer(time);
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
    Fn8040Vector3 destination;
    m_ai->fn_80183300(&destination);
    m_ai->m_enemy->fn_8017DE10(destination);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_BkWormAI_Move::Update() {
    Fn8040Vector3 direction(m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy));
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->field_0x60.fn_8019F53C(&direction)) {
            m_ai->m_enemy->m_status->fn_8017B61C(5, true);
            m_ai->field_0x74->fn_801927CC(&m_ai->m_enemy->field_0x6C, 0);
            m_ai->m_enemy->m_status->fn_8017B7D8(1, 0);
            m_ai->m_enemy->m_status->fn_801A7F64(false);
            m_ai->field_0x7C = 1;
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            Fn8040Vector3 position;
            fn_8019B000(m_ai->m_enemy, &position, -1.0f);
            m_ai->m_enemy->fn_8017DE10(position);
            /* The destination address is taken before the position lookup. */
            const Fn8040Vector3 &target = m_ai->m_enemy->field_0x6C;
            Fn8040Vector3 &current = *fn_8017C690(m_ai->m_enemy);
            current = target;
            m_ai->field_0x74->fn_80192744(0);
            m_ai->field_0x28.fn_8019F9F0();
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkWormAI_WaitAppear::Instance());
        }
        break;
    }
}

void EnemyAIState_BkWormAI_Move::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
}
