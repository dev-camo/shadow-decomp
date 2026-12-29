/* BkNinja::BkNinjaAI, the AI of the BK_NINJA enemy, and its GunAttack, MoveDisappear, AppearHome
 * and WaitWarp states (class names from RTTI); original filename unknown. The ninja warps between
 * the two placement points of its set data: WaitWarp shows it at the current point, MoveDisappear
 * hides it, and AppearHome brings it home when the target is inside the boundary. */
#include "Game/BkNinjaAI.h"
#include "Game/AngleConversion.h"
#include "Game/BkNinja.h"
#include "Game/Enemy.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/SoundId.h"
#include "Game/TEnemyAIState.h"
#include "Game/Geometry.h"
#include "layout_check.h"
#include <cmath>

namespace BkNinja {

class EnemyAIState_BkNinjaAI_WaitWarp : public TEnemyAIState {
  public:
    EnemyAIState_BkNinjaAI_WaitWarp();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_BkNinjaAI_WaitWarp *Instance() {
        static EnemyAIState_BkNinjaAI_WaitWarp instance;
        return &instance;
    }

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

    static EnemyAIState_BkNinjaAI_AppearHome *Instance() {
        static EnemyAIState_BkNinjaAI_AppearHome instance;
        return &instance;
    }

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

    static EnemyAIState_BkNinjaAI_MoveDisappear *Instance() {
        static EnemyAIState_BkNinjaAI_MoveDisappear instance;
        return &instance;
    }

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

    static EnemyAIState_BkNinjaAI_GunAttack *Instance() {
        static EnemyAIState_BkNinjaAI_GunAttack instance;
        return &instance;
    }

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
     * fail for this AI; the states use m_ninja without a null check. */
    m_ninja = dynamic_cast<BkNinja *>(m_enemy->m_display);
}

BkNinjaAI::~BkNinjaAI() {}

void BkNinjaAI::fn_8019D4D8() {
    switch (m_ninja->m_setData.appearType) {
    case BkNinja::APPEAR_OFFSET:
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        break;
    case BkNinja::APPEAR_WARP:
    case BkNinja::APPEAR_AIR_SAUCER:
        m_stateMachine.ChangeState(EnemyAIState_BkNinjaAI_WaitWarp::Instance());
        break;
    case BkNinja::APPEAR_STAND:
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        break;
    default:
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
        break;
    }
}

void BkNinjaAI::fn_8019D428() {
    switch (m_ninja->m_setData.appearType) {
    case BkNinja::APPEAR_OFFSET:
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
        break;
    case BkNinja::APPEAR_WARP:
    case BkNinja::APPEAR_AIR_SAUCER:
        m_stateMachine.ChangeState(EnemyAIState_BkNinjaAI_WaitWarp::Instance());
        break;
    case BkNinja::APPEAR_STAND:
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
        break;
    default:
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
        break;
    }
}

void BkNinjaAI::fn_8019D1C8() {
    m_stateMachine.ChangeState(EnemyAIState_BkNinjaAI_GunAttack::Instance());
}

void EnemyAIState_BkNinjaAI_WaitWarp::Enter() {
    m_ai->m_ninja->m_warping = true;
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_ninja->GetWarpWaitMotion(), true);
    m_ai->m_enemy->GetPosition() = m_ai->m_ninja->GetWarpPosition();
    m_ai->m_enemy->GetRotation().y = m_ai->m_ninja->GetWarpRotationY();
    m_ai->m_ninja->StartDisappear();
    m_ai->m_timer.Set(1.0f);
    m_ai->m_step = 0;
}

float BkNinja::GetWaitInterval() {
    return m_setData.waitInterval;
}

/* Steps: 0 starts, 1 waits for the timer and then waits the set data's waitInterval (2) or, when
 * it is not positive, stays shown for good (100); 2 waits that time, 3 waits the current point's
 * disappear time, and 4 warps to the other point unless the target is inside the boundary. */
void EnemyAIState_BkNinjaAI_WaitWarp::Update() {
    m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->m_display->PlayAppearEffect();
        m_ai->m_step++;
    case 1:
        if (m_ai->m_timer.IsExpired()) {
            if (m_ai->m_ninja->m_setData.waitInterval > 0.0f) {
                m_ai->m_timer.Set(m_ai->m_ninja->GetWaitInterval());
                m_ai->m_step = 2;
            } else {
                m_ai->m_step = 100;
            }
            m_ai->m_ninja->StartAppear();
        }
        break;
    case 2:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_timer.Set(0.5f);
            m_ai->m_ninja->StartDisappear();
            m_ai->m_step = 3;
        }
        break;
    case 3:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_timer.Set(m_ai->m_ninja->GetWarpDisappearTime());
            m_ai->m_step = 4;
        }
        break;
    case 4:
        if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_BkNinjaAI_AppearHome::Instance());
        } else if (m_ai->m_timer.IsExpired()) {
            m_ai->m_ninja->SwitchWarpPos();
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_ninja->GetWarpWaitMotion(), true);
            m_ai->m_enemy->GetPosition() = m_ai->m_ninja->GetWarpPosition();
            m_ai->m_enemy->GetRotation().y = m_ai->m_ninja->GetWarpRotationY();
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step = 0;
        }
        break;
    case 100:
        break;
    }
}

void EnemyAIState_BkNinjaAI_WaitWarp::Exit() {
    m_ai->m_ninja->m_warping = false;
    m_ai->m_ninja->StartAppear();
}

void EnemyAIState_BkNinjaAI_MoveDisappear::Enter() {
    m_ai->m_ninja->m_warping = true;
    m_ai->m_timer.Set(1.0f);
    m_ai->m_step = 0;
    m_ai->m_ninja->StartDisappear();
}

/* Steps: 0 waits for the timer and moves the hidden enemy to a random point within 100 of the
 * target, facing it; 1 restarts the display; 2 waits for the timer and attacks again. */
void EnemyAIState_BkNinjaAI_MoveDisappear::Update() {
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->GetPosition() =
                m_ai->m_ninja->FindPositionAround(m_ai->GetTargetPosition(), 100.0f);
            m_ai->m_enemy->GetRotation().y = m_ai->m_targetInfo.GetYaw();
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        m_ai->m_enemy->m_display->PlayAppearEffect();
        m_ai->m_step++;
    case 2:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->fn_8019D1C8();
        }
        break;
    }
}

void EnemyAIState_BkNinjaAI_MoveDisappear::Exit() {
    m_ai->m_ninja->m_warping = false;
    m_ai->m_ninja->StartAppear();
}

void EnemyAIState_BkNinjaAI_AppearHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(BkNinja::MOTION_WAIT_TYPE0, true);
    /* Take the home address before looking up the current position. */
    const Vector3 &home = m_ai->m_enemy->GetHomePosition();
    Vector3 &current = m_ai->m_enemy->GetPosition();
    current = home;
    m_ai->m_enemy->GetRotation() = m_ai->m_enemy->GetHomeRotation();
    m_ai->m_enemy->GetRotation().y = m_ai->m_targetInfo.GetYaw();
    m_ai->m_timer.Set(1.0f);
    m_ai->m_ninja->StartDisappear();
    m_ai->m_step = 0;
}

/* Steps: 0 restarts the display; 1 waits for the timer, plays MOTION_WAIT_TYPE0 and shows the
 * enemy; 2 waits for the motion to end and switches to Wait or WaitWarp outside the boundary, or
 * attacks inside it. */
void EnemyAIState_BkNinjaAI_AppearHome::Update() {
    m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->m_display->PlayAppearEffect();
        m_ai->m_step++;
    case 1:
        if (m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->fn_8017B61C(BkNinja::MOTION_WAIT_TYPE0, true);
            m_ai->m_ninja->StartAppear();
            m_ai->m_step++;
        }
        break;
    case 2:
        if (m_ai->m_enemy->m_status->fn_8017B708()) {
            if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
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
    m_ai->m_timer.Set(1.0f);
    m_ai->m_step = 0;
    m_ai->m_shotCount = 0;
}

/* Steps: 0 turns towards the target until facing it or the timer runs out, then fires (motion of
 * parameter slot 0x58, SE_EN106_NJVOICE2); 1 waits for each shot's motion to end. Outside the
 * boundary the AI selects Wait or WaitWarp. Inside, it disappears at the shot limit, turns again if
 * the target is more than 10 degrees off, or fires again. */
void EnemyAIState_BkNinjaAI_GunAttack::Update() {
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
        if (m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection()) ||
            m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(), true);
            m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
            m_ai->m_enemy->PlayVoice(SE_EN106_NJVOICE2);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
                m_ai->fn_8019D428();
                break;
            }

            int shotLimit = m_ai->m_ninja->m_setData.shootCount;
            int shots = ++m_ai->m_shotCount;
            if (shots >= shotLimit) {
                m_ai->m_stateMachine.ChangeState(EnemyAIState_BkNinjaAI_MoveDisappear::Instance());
            } else if (std::fabs(m_ai->m_targetInfo.GetYawError()) > DegreesToRadians(10.0f)) {
                m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(),
                                                     true);
                m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
                m_ai->m_timer.Set(1.0f);
                m_ai->m_step = 0;
            } else {
                m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017FA78(),
                                                     true);
                m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
                m_ai->m_enemy->PlayVoice(SE_EN106_NJVOICE2);
            }
        }
        break;
    }
}

void EnemyAIState_BkNinjaAI_GunAttack::Exit() {
    m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
}

} // namespace BkNinja
