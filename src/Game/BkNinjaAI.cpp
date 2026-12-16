/* BkNinja::BkNinjaAI, the AI of the BK_NINJA enemy, and its GunAttack, MoveDisappear, AppearHome
 * and WaitWarp states (class names from RTTI); original filename unknown. The ninja warps between
 * the two placement points of its set data: WaitWarp shows it at the current point, MoveDisappear
 * hides it, and AppearHome brings it back after it has left its boundary. */
#include "Game/BkNinjaAI.h"
#include "Game/AngleConversion.h"
#include "Game/BkNinja.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/TEnemyAIState.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace BkNinja {

class EnemyAIState_BkNinjaAI_WaitWarp : public TEnemyAIState {
  public:
    EnemyAIState_BkNinjaAI_WaitWarp();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkNinjaAI_WaitWarp *Instance();

    /* 0x4 */ BkNinjaAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkNinjaAI_WaitWarp, 0x8);

EnemyAIState_BkNinjaAI_WaitWarp::EnemyAIState_BkNinjaAI_WaitWarp() : m_ai(0) {}

void EnemyAIState_BkNinjaAI_WaitWarp::SetOwner(EnemyBaseAI *ai) {
    BkNinjaAI *owner = dynamic_cast<BkNinjaAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkNinjaAI_AppearHome : public TEnemyAIState {
  public:
    EnemyAIState_BkNinjaAI_AppearHome();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkNinjaAI_AppearHome *Instance();

    /* 0x4 */ BkNinjaAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkNinjaAI_AppearHome, 0x8);

EnemyAIState_BkNinjaAI_AppearHome::EnemyAIState_BkNinjaAI_AppearHome() : m_ai(0) {}

void EnemyAIState_BkNinjaAI_AppearHome::SetOwner(EnemyBaseAI *ai) {
    BkNinjaAI *owner = dynamic_cast<BkNinjaAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkNinjaAI_MoveDisappear : public TEnemyAIState {
  public:
    EnemyAIState_BkNinjaAI_MoveDisappear();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkNinjaAI_MoveDisappear *Instance();

    /* 0x4 */ BkNinjaAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkNinjaAI_MoveDisappear, 0x8);

EnemyAIState_BkNinjaAI_MoveDisappear::EnemyAIState_BkNinjaAI_MoveDisappear() : m_ai(0) {}

void EnemyAIState_BkNinjaAI_MoveDisappear::SetOwner(EnemyBaseAI *ai) {
    BkNinjaAI *owner = dynamic_cast<BkNinjaAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_BkNinjaAI_GunAttack : public TEnemyAIState {
  public:
    EnemyAIState_BkNinjaAI_GunAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkNinjaAI_GunAttack *Instance();

    /* 0x4 */ BkNinjaAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_BkNinjaAI_GunAttack, 0x8);

EnemyAIState_BkNinjaAI_GunAttack::EnemyAIState_BkNinjaAI_GunAttack() : m_ai(0) {}

void EnemyAIState_BkNinjaAI_GunAttack::SetOwner(EnemyBaseAI *ai) {
    BkNinjaAI *owner = dynamic_cast<BkNinjaAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

BkNinjaAI::BkNinjaAI() {
    /* EnemyTemplate<BkNinja, BkNinjaAI> creates the display as a BkNinja, so the cast does not
     * fail for this AI; the states use field_0x74 without a null check. */
    field_0x74 = dynamic_cast<BkNinja *>(m_enemy->m_display);
}

BkNinjaAI::~BkNinjaAI() {}

void BkNinjaAI::fn_8019D4D8() {
    switch (field_0x74->m_setData.appearType) {
    case 1:
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        break;
    case 2:
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_BkNinjaAI_WaitWarp::Instance());
        break;
    case 0:
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        break;
    default:
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        break;
    }
}

EnemyAIState_BkNinjaAI_WaitWarp *EnemyAIState_BkNinjaAI_WaitWarp::Instance() {
    static EnemyAIState_BkNinjaAI_WaitWarp instance;
    return &instance;
}

void BkNinjaAI::fn_8019D428() {
    switch (field_0x74->m_setData.appearType) {
    case 1:
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
        break;
    case 2:
    case 3:
        field_0x28.fn_8019F944(EnemyAIState_BkNinjaAI_WaitWarp::Instance());
        break;
    case 0:
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
        break;
    default:
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
        break;
    }
}

EnemyAIState_BkNinjaAI_GunAttack *EnemyAIState_BkNinjaAI_GunAttack::Instance() {
    static EnemyAIState_BkNinjaAI_GunAttack instance;
    return &instance;
}

void BkNinjaAI::fn_8019D1C8() {
    field_0x28.fn_8019F944(EnemyAIState_BkNinjaAI_GunAttack::Instance());
}

void EnemyAIState_BkNinjaAI_WaitWarp::Enter() {
    m_ai->field_0x74->field_0x2D4 = true;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_802AC9A4(), true);
    *fn_8017C690(m_ai->m_enemy) = m_ai->field_0x74->fn_802AD810();
    fn_8017C684(m_ai->m_enemy)->y = m_ai->field_0x74->fn_802AD7B4();
    m_ai->field_0x74->fn_802AC2F8();
    m_ai->SetTimer(1.0f);
    m_ai->field_0x24 = 0;
}

float BkNinja::fn_802AEB94() {
    return m_setData.waitInterval;
}

EnemyAIState_BkNinjaAI_AppearHome *EnemyAIState_BkNinjaAI_AppearHome::Instance() {
    static EnemyAIState_BkNinjaAI_AppearHome instance;
    return &instance;
}

/* Steps: 0 starts, 1 waits for the timer and then waits the set data's waitInterval (2) or, when
 * it is not positive, stays shown for good (100); 2 waits that time, 3 waits the current point's
 * disappear time, and 4 warps to the other point unless the target is inside the boundary. */
void EnemyAIState_BkNinjaAI_WaitWarp::Update() {
    m_ai->m_enemy->m_display->fn_8017F234(false);
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->m_enemy->m_display->fn_801812C8();
        m_ai->field_0x24++;
    case 1:
        if (m_ai->IsTimeUp()) {
            if (m_ai->field_0x74->m_setData.waitInterval > 0.0f) {
                m_ai->SetTimer(m_ai->field_0x74->fn_802AEB94());
                m_ai->field_0x24 = 2;
            } else {
                m_ai->field_0x24 = 100;
            }
            m_ai->field_0x74->fn_802AC368();
        }
        break;
    case 2:
        if (m_ai->IsTimeUp()) {
            m_ai->SetTimer(0.5f);
            m_ai->field_0x74->fn_802AC2F8();
            m_ai->field_0x24 = 3;
        }
        break;
    case 3:
        if (m_ai->IsTimeUp()) {
            m_ai->SetTimer(m_ai->field_0x74->fn_802AD798());
            m_ai->field_0x24 = 4;
        }
        break;
    case 4: {
        const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
        if (m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
            m_ai->field_0x28.fn_8019F944(EnemyAIState_BkNinjaAI_AppearHome::Instance());
        } else if (m_ai->IsTimeUp()) {
            m_ai->field_0x74->fn_802AD778();
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->field_0x74->fn_802AC9A4(), true);
            *fn_8017C690(m_ai->m_enemy) = m_ai->field_0x74->fn_802AD810();
            fn_8017C684(m_ai->m_enemy)->y = m_ai->field_0x74->fn_802AD7B4();
            m_ai->SetTimer(1.0f);
            m_ai->field_0x24 = 0;
        }
        break;
    }
    case 100:
        break;
    }
}

void EnemyAIState_BkNinjaAI_WaitWarp::Exit() {
    m_ai->field_0x74->field_0x2D4 = false;
    m_ai->field_0x74->fn_802AC368();
}

void EnemyAIState_BkNinjaAI_MoveDisappear::Enter() {
    m_ai->field_0x74->field_0x2D4 = true;
    m_ai->SetTimer(1.0f);
    m_ai->field_0x24 = 0;
    m_ai->field_0x74->fn_802AC2F8();
}

/* Steps: 0 waits for the timer and moves the hidden enemy to a random point within 100 of the
 * target, facing it; 1 restarts the display; 2 waits for the timer and attacks again. */
void EnemyAIState_BkNinjaAI_MoveDisappear::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->IsTimeUp()) {
            *fn_8017C690(m_ai->m_enemy) =
                m_ai->field_0x74->fn_802AD404(*m_ai->fn_8017C3C8(), 100.0f);
            fn_8017C684(m_ai->m_enemy)->y = m_ai->field_0x38.fn_8019F6D4();
            m_ai->SetTimer(1.0f);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        m_ai->m_enemy->m_display->fn_801812C8();
        m_ai->field_0x24++;
    case 2:
        if (m_ai->IsTimeUp()) {
            m_ai->fn_8019D1C8();
        }
        break;
    }
}

void EnemyAIState_BkNinjaAI_MoveDisappear::Exit() {
    m_ai->field_0x74->field_0x2D4 = false;
    m_ai->field_0x74->fn_802AC368();
}

/* Not matching: the original forms the address of the enemy's field_0x48 before calling
 * fn_8017C690; ours keeps the enemy pointer and adds the offset afterwards. */
void EnemyAIState_BkNinjaAI_AppearHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(1, true);
    *fn_8017C690(m_ai->m_enemy) = m_ai->m_enemy->field_0x48;
    *fn_8017C684(m_ai->m_enemy) = *fn_80183EAC(m_ai->m_enemy);
    fn_8017C684(m_ai->m_enemy)->y = m_ai->field_0x38.fn_8019F6D4();
    m_ai->SetTimer(1.0f);
    m_ai->field_0x74->fn_802AC2F8();
    m_ai->field_0x24 = 0;
}

/* Steps: 0 restarts the display; 1 waits for the timer, plays motion 1 and shows the enemy; 2 waits
 * for the motion to end and returns home or attacks. */
void EnemyAIState_BkNinjaAI_AppearHome::Update() {
    m_ai->m_enemy->m_display->fn_8017F234(false);
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->m_enemy->m_display->fn_801812C8();
        m_ai->field_0x24++;
    case 1:
        if (m_ai->IsTimeUp()) {
            m_ai->m_enemy->m_status->fn_8017B61C(1, true);
            m_ai->field_0x74->fn_802AC368();
            m_ai->field_0x24++;
        }
        break;
    case 2:
        if (m_ai->m_enemy->m_status->fn_8017B708()) {
            const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
            if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
                m_ai->fn_8019D428();
            } else {
                m_ai->fn_8019D1C8();
            }
        }
        break;
    }
}

void EnemyAIState_BkNinjaAI_AppearHome::Exit() {}

void EnemyAIState_BkNinjaAI_GunAttack::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->SetTimer(1.0f);
    m_ai->field_0x24 = 0;
    m_ai->field_0x78 = 0;
}

EnemyAIState_BkNinjaAI_MoveDisappear *EnemyAIState_BkNinjaAI_MoveDisappear::Instance() {
    static EnemyAIState_BkNinjaAI_MoveDisappear instance;
    return &instance;
}

/* Steps: 0 turns towards the target until facing it or the timer runs out, then fires (motion of
 * parameter slot 0x58, sound 0x606A); 1 waits for each shot's motion to end, then leaves for home
 * outside the boundary, disappears after the set data's shoot count, turns again when the target is
 * more than 10 degrees off, or fires again. */
/* Not matching: the original loads the set data's shoot count before incrementing field_0x78 and
 * stores the new count after the compare. */
void EnemyAIState_BkNinjaAI_GunAttack::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->m_enemy->m_display->fn_8017F234(false);
        if (m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C()) || m_ai->IsTimeUp()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
            m_ai->m_enemy->m_display->fn_8017F234(true);
            fn_8019A954(m_ai->m_enemy, 0x606A, true);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            const Fn8040Vector3 *position = m_ai->fn_8017C3C8();
            if (!m_ai->m_enemy->m_boundary.fn_801A68C0(*position)) {
                m_ai->fn_8019D428();
            } else if (++m_ai->field_0x78 >= m_ai->field_0x74->m_setData.shootCount) {
                m_ai->field_0x28.fn_8019F944(EnemyAIState_BkNinjaAI_MoveDisappear::Instance());
            } else if (fn_8000A980(m_ai->field_0x38.fn_8019F698()) > DegreesToRadians(10.0f)) {
                m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(),
                                                     true);
                m_ai->m_enemy->m_display->fn_8017F234(false);
                m_ai->SetTimer(1.0f);
                m_ai->field_0x24 = 0;
            } else {
                m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(),
                                                     true);
                m_ai->m_enemy->m_display->fn_8017F234(true);
                fn_8019A954(m_ai->m_enemy, 0x606A, true);
            }
        }
        break;
    }
}

void EnemyAIState_BkNinjaAI_GunAttack::Exit() {
    m_ai->m_enemy->m_display->fn_8017F234(true);
}

} // namespace BkNinja
