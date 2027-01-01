/* GunSoldier::GunSoldierAI and its states (class names from RTTI); original filename unknown. Each
 * state has one instance, constructed on first use by its accessor Instance (name inferred). */
#include "Game/Enemy/AI/GunSoldierAI.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyMoveFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Enemy/GunSoldier.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Random.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"
#include <cmath>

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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
        m_ai = owner;
    }
}

GunSoldierAI::GunSoldierAI() {
    m_gunSoldier = dynamic_cast<GunSoldierBase *>(m_enemy->m_display);
}

void GunSoldierAI::OnStart() {
    if (m_gunSoldier->m_recovered) {
        m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Thanks::Instance());
        return;
    }
    switch (m_gunSoldier->m_appearType) {
    case GunSoldierBase::APPEAR_STAND:
        m_stateMachine.ChangeState(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        break;
    case GunSoldierBase::APPEAR_LINEAR_MOVE:
    case GunSoldierBase::APPEAR_TRIANGLE_MOVE:
    case GunSoldierBase::APPEAR_RANDOM_MOVE:
        m_stateMachine.ChangeState(EnemyAIState_SoldierCommonAI_WaitAction_Moving::Instance());
        break;
    case GunSoldierBase::APPEAR_OFFSET:
        m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_AppearHome::Instance());
        break;
    case GunSoldierBase::APPEAR_HINSHI:
        m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Hinshi::Instance());
        break;
    }
}

void GunSoldierAI::OnDefeat() {
    m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_ToHinshi::Instance());
}

void GunSoldierAI::OnWait() {
    if (m_gunSoldier->m_recovered) {
        m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Thanks::Instance());
        return;
    }
    switch (m_gunSoldier->m_appearType) {
    case GunSoldierBase::APPEAR_STAND:
    case GunSoldierBase::APPEAR_OFFSET:
        m_stateMachine.ChangeState(EnemyAIState_SoldierCommonAI_WaitAction_Standing::Instance());
        break;
    case GunSoldierBase::APPEAR_LINEAR_MOVE:
    case GunSoldierBase::APPEAR_TRIANGLE_MOVE:
    case GunSoldierBase::APPEAR_RANDOM_MOVE:
        m_stateMachine.ChangeState(EnemyAIState_SoldierCommonAI_WaitAction_Moving::Instance());
        break;
    case GunSoldierBase::APPEAR_HINSHI:
        m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Hinshi::Instance());
        break;
    }
}

void GunSoldierAI::OnRecover() {
    m_gunSoldier->m_recovered = true;
    m_stateMachine.Unlock();
    m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Thanks::Instance());
}

void GunSoldierAI::OnCaution() {
    m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Caution::Instance());
}

void GunSoldierAI::SelectAttackState() {
    if (m_gunSoldier->GetWeaponType() == GunSoldierBase::WEAPON_NONE ||
        m_gunSoldier->GetWeaponType() == GunSoldierBase::WEAPON_KNIFE) {
        m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_ChaseTarget::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Attack::Instance());
    }
}

/* The USA release (GUPE8P) keeps this accessor (0x80187D40) and a copy of the destructor between
 * ToHinshi's Enter and SelectAttackState. Defining it here gives that order because the compiler
 * emits out-of-line functions in reverse definition order. An in-class definition puts it after
 * its only caller, OnStart (0x80188218). */
EnemyAIState_GunSoldierAI_AppearHome *EnemyAIState_GunSoldierAI_AppearHome::Instance() {
    static EnemyAIState_GunSoldierAI_AppearHome instance;
    return &instance;
}

void EnemyAIState_GunSoldierAI_ToHinshi::Enter() {
    m_ai->m_stateMachine.Lock();
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetDeadMotion(), true);
}

void EnemyAIState_GunSoldierAI_ToHinshi::Update() {
    if (m_ai->m_enemy->m_movement->IsOnDeadlyGround()) {
        m_ai->m_enemy->m_set->DeactivateUntilOutOfRange();
        m_ai->m_enemy->m_set->RequestFinish();
        return;
    }
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Hinshi::Instance());
        return;
    }
}

void EnemyAIState_GunSoldierAI_ToHinshi::Exit() {
    m_ai->m_stateMachine.Unlock();
}

void EnemyAIState_GunSoldierAI_Hinshi::Enter() {
    m_ai->m_stateMachine.Lock();
    m_ai->m_gunSoldier->SetHinshiCollisionFlags();
    m_ai->m_enemy->m_status->SetPushOutEnabled(false);
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(false, true);
    if (m_ai->m_gunSoldier->m_hitFromFront) {
        m_ai->m_enemy->m_status->SetMotion(GunSoldierBase::MOTION_HINSHI_FRONT, true);
    } else {
        m_ai->m_enemy->m_status->SetMotion(GunSoldierBase::MOTION_HINSHI_BACK, true);
    }
    float time = RandomRange(30.0f, 60.0f);
    m_ai->m_timer.Set(time);
}

void EnemyAIState_GunSoldierAI_Hinshi::Update() {
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(false, true);
    if (m_ai->m_timer.IsExpired()) {
        float time = RandomRange(30.0f, 60.0f);
        m_ai->m_timer.Set(time);
        m_ai->m_enemy->PlaySound(SE_EN015_GUNVOICE3);
    }
}

void EnemyAIState_GunSoldierAI_Hinshi::Exit() {
    m_ai->m_stateMachine.Unlock();
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(true, true);
    m_ai->m_enemy->m_status->SetPushOutEnabled(true);
    m_ai->m_gunSoldier->ResetCollisionFlags();
}

void EnemyAIState_GunSoldierAI_Thanks::Enter() {
    m_ai->m_enemy->m_status->GetStatusFlags()->Set(EnemyStatFunc::BIT_RECOVERING);
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(false, true);
    m_ai->m_stateMachine.Lock();
    m_ai->m_enemy->m_status->SetMotion(GunSoldierBase::MOTION_THANKS, true);
    m_ai->m_step = 0;
}

void EnemyAIState_GunSoldierAI_Thanks::Update() {
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(false, true);
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(GunSoldierBase::MOTION_THANKS_LOOP, true);
            m_ai->m_step = 1;
        }
        break;
    case 1:
        if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            float time = RandomRange(5.0f, 15.0f);
            m_ai->m_timer.Set(time);
            m_ai->m_step = 2;
        }
        break;
    case 2:
        if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition()) || m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->SetMotion(GunSoldierBase::MOTION_THANKS, true);
            m_ai->m_step = 0;
        }
        break;
    }
    if (m_ai->m_enemy->m_status->IsDamaged()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_ChaseTarget::Instance());
        return;
    }
}

void EnemyAIState_GunSoldierAI_Thanks::Exit() {
    m_ai->m_stateMachine.Unlock();
    m_ai->m_enemy->m_status->GetStatusFlags()->Reset(EnemyStatFunc::BIT_RECOVERING);
    m_ai->m_enemy->m_status->SetAttackAndDamageEnabled(true, true);
}

void EnemyAIState_GunSoldierAI_Caution::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetCautionMotion(), true);
}

void EnemyAIState_GunSoldierAI_Caution::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (m_ai->m_gunSoldier->GetWeaponType() == GunSoldierBase::WEAPON_NONE ||
        m_ai->m_gunSoldier->GetWeaponType() == GunSoldierBase::WEAPON_KNIFE) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_ChaseTarget::Instance());
        return;
    }
    if (m_ai->m_enemy->m_status->IsMotionEnd()) {
        m_ai->SelectAttackState();
        return;
    }
}

void EnemyAIState_GunSoldierAI_Caution::Exit() {}

void EnemyAIState_GunSoldierAI_ChaseTarget::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
}

void EnemyAIState_GunSoldierAI_ChaseTarget::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_GoHome::Instance());
        return;
    }
    if (m_ai->m_targetInfo.GetDistanceXZ() < 15.0f) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_NearAttack::Instance());
        return;
    }
}

void EnemyAIState_GunSoldierAI_ChaseTarget::Exit() {}

void EnemyAIState_GunSoldierAI_NearAttack::Enter() {
    m_ai->m_gunSoldier->m_attackVariant =
        static_cast<GunSoldierBase::AttackVariant>(g_gameState.clock.frameCount & 1);
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
}

void EnemyAIState_GunSoldierAI_NearAttack::Update() {
    m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection());
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_GoHome::Instance());
        return;
    }
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        if (m_ai->m_targetInfo.GetDistanceXZ() > 20.0f) {
            m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_ChaseTarget::Instance());
            return;
        }
        m_ai->m_gunSoldier->m_attackVariant =
            static_cast<GunSoldierBase::AttackVariant>(g_gameState.clock.frameCount & 1);
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
    }
}

void EnemyAIState_GunSoldierAI_NearAttack::Exit() {}

void EnemyAIState_GunSoldierAI_Attack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
    m_ai->m_gunSoldier->m_aimAtPlayer = false;
    m_ai->m_timer.Set(1.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_GunSoldierAI_Attack::Update() {
    switch (m_ai->m_step) {
    case 0:
        m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
        if (m_ai->m_turnControl.TurnYawToDirection(m_ai->m_targetInfo.GetDirection()) ||
            m_ai->m_timer.IsExpired()) {
            m_ai->m_gunSoldier->m_attackVariant =
                static_cast<GunSoldierBase::AttackVariant>(g_gameState.clock.frameCount & 1);
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
            m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
            m_ai->m_timer.Set(3.0f);
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_timer.IsExpired() ||
            (m_ai->m_enemy->m_status->IsMotionEnd() &&
             std::fabs(m_ai->m_targetInfo.GetYawError()) > DegreesToRadians(30.0f))) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
            m_ai->m_enemy->m_display->SetRootMotionEnabled(false);
            m_ai->m_gunSoldier->m_aimAtPlayer = false;
            m_ai->m_timer.Set(1.0f);
            m_ai->m_step--;
            return;
        }
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
        }
        break;
    }
    if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_GoHome::Instance());
        return;
    }
}

void EnemyAIState_GunSoldierAI_Attack::Exit() {
    m_ai->m_gunSoldier->m_aimAtPlayer = false;
    m_ai->m_enemy->m_display->SetRootMotionEnabled(true);
}

void EnemyAIState_GunSoldierAI_GoHome::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

void EnemyAIState_GunSoldierAI_GoHome::Update() {
    Vector3 direction = m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition();
    m_ai->m_turnControl.TurnYawToDirection(direction);
    if (m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_GunSoldierAI_Caution::Instance());
        return;
    }
    direction.y = 0.0f;
    if (direction.Length() < 10.0f) {
        m_ai->OnWait();
        return;
    }
}

void EnemyAIState_GunSoldierAI_GoHome::Exit() {}

void EnemyAIState_GunSoldierAI_AppearHome::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetMoveMotion(), true);
    m_ai->m_enemy->SetDestination(m_ai->m_enemy->GetHomePosition());
}

void EnemyAIState_GunSoldierAI_AppearHome::Update() {
    Vector3 direction = m_ai->m_enemy->GetDestination() - m_ai->m_enemy->GetPosition();
    m_ai->m_turnControl.TurnYawToDirection(direction);
    direction.y = 0.0f;
    if (direction.Length() < 10.0f) {
        m_ai->SelectAttackState();
        return;
    }
}

void EnemyAIState_GunSoldierAI_AppearHome::Exit() {}

} // namespace GunSoldier
