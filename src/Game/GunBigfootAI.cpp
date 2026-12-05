/* GunBigfoot::GunBigfootAI and its states (class names from RTTI); original filename unknown. */
#include "Game/GunBigfootAI.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/GunBigfoot.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"
#include <cmath>

namespace GunBigfoot {

class EnemyAIState_GunBigfootAI_WaitCrouching : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_WaitCrouching();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_WaitCrouching *Instance();

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_WaitCrouching, 0x8);

EnemyAIState_GunBigfootAI_WaitCrouching::EnemyAIState_GunBigfootAI_WaitCrouching() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_WaitCrouching::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunBigfootAI_WaitHovering : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_WaitHovering();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_WaitHovering *Instance();

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_WaitHovering, 0x8);

EnemyAIState_GunBigfootAI_WaitHovering::EnemyAIState_GunBigfootAI_WaitHovering() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_WaitHovering::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunBigfootAI_WaitActAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_WaitActAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_WaitActAttack *Instance();

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_WaitActAttack, 0x8);

EnemyAIState_GunBigfootAI_WaitActAttack::EnemyAIState_GunBigfootAI_WaitActAttack() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_WaitActAttack::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunBigfootAI_GunAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_GunAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_GunAttack *Instance();

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_GunAttack, 0x8);

EnemyAIState_GunBigfootAI_GunAttack::EnemyAIState_GunBigfootAI_GunAttack() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_GunAttack::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_GunBigfootAI_HoverAttack : public TEnemyAIState {
  public:
    EnemyAIState_GunBigfootAI_HoverAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_GunBigfootAI_HoverAttack *Instance();

    /* 0x4 */ GunBigfootAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_GunBigfootAI_HoverAttack, 0x8);

EnemyAIState_GunBigfootAI_HoverAttack::EnemyAIState_GunBigfootAI_HoverAttack() : m_ai(0) {}

void EnemyAIState_GunBigfootAI_HoverAttack::SetOwner(EnemyBaseAI *ai) {
    GunBigfootAI *owner = dynamic_cast<GunBigfootAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

GunBigfootAI::GunBigfootAI() {
    field_0x74 = dynamic_cast<GunBigfoot *>(m_enemy->m_display);
    field_0x78 = m_enemy->field_0x28 & 1;
    field_0x7C = 0.0f;
}

GunBigfootAI::~GunBigfootAI() {}

EnemyAIState_GunBigfootAI_WaitCrouching *EnemyAIState_GunBigfootAI_WaitCrouching::Instance() {
    static EnemyAIState_GunBigfootAI_WaitCrouching instance;
    return &instance;
}

EnemyAIState_GunBigfootAI_WaitActAttack *EnemyAIState_GunBigfootAI_WaitActAttack::Instance() {
    static EnemyAIState_GunBigfootAI_WaitActAttack instance;
    return &instance;
}

void GunBigfootAI::fn_8019D4D8() {
    switch (field_0x74->field_0x28C) {
    case 0:
        field_0x28.fn_8019F944(EnemyAIState_GunBigfootAI_WaitCrouching::Instance());
        break;
    case 1:
    case 4:
        field_0x28.fn_8019F944(EnemyAIState_GunBigfootAI_WaitHovering::Instance());
        break;
    case 2:
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        break;
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_GunBigfootAI_WaitActAttack::Instance());
        break;
    }
}

EnemyAIState_GunBigfootAI_WaitHovering *EnemyAIState_GunBigfootAI_WaitHovering::Instance() {
    static EnemyAIState_GunBigfootAI_WaitHovering instance;
    return &instance;
}

void GunBigfootAI::fn_8019D428() {
    if (field_0x74->field_0x2A0) {
        field_0x28.fn_8019F944(EnemyAIState_GunBigfootAI_WaitHovering::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
    }
}

EnemyAIState_GunBigfootAI_HoverAttack *EnemyAIState_GunBigfootAI_HoverAttack::Instance() {
    static EnemyAIState_GunBigfootAI_HoverAttack instance;
    return &instance;
}

EnemyAIState_GunBigfootAI_GunAttack *EnemyAIState_GunBigfootAI_GunAttack::Instance() {
    static EnemyAIState_GunBigfootAI_GunAttack instance;
    return &instance;
}

void GunBigfootAI::fn_8019D1C8() {
    if (field_0x74->field_0x2A0) {
        field_0x28.fn_8019F944(EnemyAIState_GunBigfootAI_HoverAttack::Instance());
    } else {
        field_0x28.fn_8019F944(EnemyAIState_GunBigfootAI_GunAttack::Instance());
    }
}

void EnemyAIState_GunBigfootAI_WaitCrouching::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(1, true);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_GunBigfootAI_WaitCrouching::Update() {
    switch (m_ai->field_0x24) {
    case 0: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->m_enemy->m_status->fn_8017B61C(6, true);
            m_ai->field_0x24++;
        }
        break;
    }
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->fn_8019D1C8();
        }
        break;
    }
}

void EnemyAIState_GunBigfootAI_WaitCrouching::Exit() {}

void EnemyAIState_GunBigfootAI_WaitHovering::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(4, true);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_GunBigfootAI_WaitHovering::Update() {
    switch (m_ai->field_0x24) {
    case 0: {
        fn_8019B0F8(m_ai->m_enemy, &m_ai->m_enemy->field_0x60);
        m_ai->m_enemy->fn_8019ABF4();
        float amplitude = m_ai->field_0x74->field_0x294;
        if (amplitude > 0.1f) {
            float step = 20.0f * m_ai->field_0x20;
            if (m_ai->field_0x78) {
                float phase = m_ai->field_0x7C + step;
                m_ai->field_0x7C = phase;
                if (phase > amplitude) {
                    m_ai->field_0x78 = false;
                }
            } else {
                float phase = m_ai->field_0x7C - step;
                m_ai->field_0x7C = phase;
                if (phase < -amplitude) {
                    m_ai->field_0x78 = true;
                }
            }
            Fn8040Vector3 offset = m_ai->m_enemy->field_0x48 - *fn_8017C690(m_ai->m_enemy);
            float sway = amplitude * std::sin(0.5f * m_ai->field_0x7C * lbl_805FAD38 / amplitude);
            SubtractVector(&offset, fn_8040D0AC(Fn8040Vector3(sway, 0.0f, 0.0f),
                                                fn_80183EAC(m_ai->m_enemy)->y));
            if (fn_8040CF50(offset) > 2.0f * step) {
                fn_8040CE74(&offset);
                fn_8040CE38(&offset, step);
            }
            fn_8040CFF8(fn_80181F0C(m_ai->m_enemy), &offset);
        }
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            if (m_ai->field_0x74->field_0x28C == 1) {
                m_ai->m_enemy->m_status->fn_8017B61C(5, true);
                m_ai->field_0x74->field_0x2A0 = 0;
                m_ai->field_0x24++;
            } else {
                m_ai->fn_8019D1C8();
            }
        }
        break;
    }
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->fn_8019D1C8();
        }
        break;
    }
}

void EnemyAIState_GunBigfootAI_WaitHovering::Exit() {}

void EnemyAIState_GunBigfootAI_WaitActAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017FA78(), true);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_GunBigfootAI_WaitActAttack::Update() {
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->fn_8019D1C8();
        return;
    }
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
            m_ai->m_enemy->fn_8017DE10(
                fn_8019AADC(m_ai->m_enemy, fn_8017C690(m_ai->m_enemy), 30.0f));
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->fn_8019AD0C()) {
            fn_8019B0F8(m_ai->m_enemy, &m_ai->m_enemy->field_0x60);
            m_ai->field_0x24++;
        }
        break;
    case 2:
        if (m_ai->m_enemy->fn_8019ABF4()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
            m_ai->field_0x24 = 0;
        }
        break;
    }
}

void EnemyAIState_GunBigfootAI_WaitActAttack::Exit() {}

void EnemyAIState_GunBigfootAI_GunAttack::Enter() {
    m_ai->field_0x74->fn_802875C8();
    m_ai->field_0x24 = -1;
}

void EnemyAIState_GunBigfootAI_GunAttack::Update() {
    m_ai->field_0x74->fn_80184C20(
        *m_ai->fn_8017C3C8() + fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -20.0f), m_ai->fn_8019B430()));
    switch (m_ai->field_0x24) {
    case -1:
        if (m_ai->m_enemy->m_status->fn_8017B708()) {
            m_ai->field_0x74->field_0x2A2 = 1;
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_8017FA78(), true);
            m_ai->field_0x24 = 0;
        }
        break;
    case 0:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
            m_ai->field_0x6C = 2.0f;
            m_ai->field_0x70 = 2.0f;
            m_ai->field_0x24++;
        }
        break;
    case 1: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->fn_8019D428();
        } else if (m_ai->field_0x6C < 0.0f) {
            fn_8019B0B0(m_ai->m_enemy, m_ai->field_0x38.fn_8019F65C());
            m_ai->field_0x24++;
        }
        break;
    }
    case 2:
        if (m_ai->m_enemy->fn_8019ABF4()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
            m_ai->field_0x24 = 0;
        }
        break;
    }
}

void EnemyAIState_GunBigfootAI_GunAttack::Exit() {
    m_ai->field_0x74->field_0x2A2 = 0;
}

void EnemyAIState_GunBigfootAI_HoverAttack::Enter() {
    m_ai->field_0x74->field_0x2A2 = 1;
    m_ai->field_0x6C = 1.0f;
    m_ai->field_0x70 = 1.0f;
    m_ai->field_0x24 = 0;
}

void EnemyAIState_GunBigfootAI_HoverAttack::Update() {
    const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
    if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
        m_ai->fn_8019D428();
        return;
    }
    switch (m_ai->field_0x24) {
    case 0: {
        m_ai->field_0x74->fn_80184C20(
            m_ai->fn_80196628(-1.0f) +
            fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -20.0f), m_ai->fn_8019B430()));
        Fn8040Vector3 target(*m_ai->field_0x38.fn_8019F65C());
        m_ai->field_0x60.fn_8019F53C(&target);
        if (m_ai->field_0x6C < 0.0f) {
            m_ai->field_0x6C = 2.0f;
            m_ai->field_0x70 = 2.0f;
            m_ai->m_enemy->m_status->fn_8017B61C(8, true);
            m_ai->field_0x74->fn_802875C8();
            m_ai->field_0x24++;
        }
        break;
    }
    case 1: {
        float ratio;
        if (m_ai->field_0x70 > 0.01f) {
            ratio = m_ai->field_0x6C / m_ai->field_0x70;
        } else {
            ratio = 0.0f;
        }
        m_ai->field_0x74->fn_80184C20(
            m_ai->fn_80196628(-1.0f) +
            fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -20.0f * ratio), m_ai->fn_8019B430()));
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(4, true);
            m_ai->m_enemy->fn_8017DE10(
                fn_8019AADC(m_ai->m_enemy, fn_8017C690(m_ai->m_enemy), 30.0f));
            m_ai->field_0x24++;
        }
        break;
    }
    case 2: {
        m_ai->field_0x74->fn_80184C20(
            m_ai->fn_80196628(-1.0f) +
            fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -20.0f), m_ai->fn_8019B430()));
        Fn8040Vector3 target(*m_ai->field_0x38.fn_8019F65C());
        m_ai->field_0x60.fn_8019F53C(&target);
        if (fn_8019B298(m_ai->m_enemy, &m_ai->m_enemy->field_0x6C) < 2.0f) {
            m_ai->field_0x6C = 1.0f;
            m_ai->field_0x70 = 1.0f;
            m_ai->field_0x24 = 0;
        } else {
            Fn8040Vector3 direction = m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy);
            float speed = m_ai->m_enemy->m_parameter->fn_80181F04() * fn_8017C3B0(m_ai->m_enemy);
            float distance = fn_8040CF50(direction);
            if (speed > distance) {
                speed = distance;
            }
            fn_8040CE74(&direction);
            fn_8040CE38(&direction, speed);
            fn_8040CFF8(fn_80181F0C(m_ai->m_enemy), &direction);
        }
        break;
    }
    }
}

void EnemyAIState_GunBigfootAI_HoverAttack::Exit() {
    m_ai->field_0x74->field_0x2A2 = 0;
}

} // namespace GunBigfoot
