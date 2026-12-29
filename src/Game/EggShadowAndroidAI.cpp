/* EggShadowAndroid::EggShadowAndroidAI, the AI of the EggShadowAndroid boss, and its Falling,
 * HomingJump, RejectHoming, Jump and MissileAttack states (class names from RTTI); original
 * filename unknown. */
#include "Game/EggShadowAndroidAI.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/EggShadowAndroid.h"
#include "Game/Enemy.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/CharCommonCommand.h"
#include "Game/TEnemyAIState.h"
#include "Game/AudioManager.h"
#include "Game/PlayerUtility.h"
#include "Game/Random.h"
#include "Game/Geometry.h"
#include "Game/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <cmath>

namespace EggShadowAndroid {

class EnemyAIState_EggShadowAndroidAI_MissileAttack : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_MissileAttack();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_MissileAttack *Instance() {
        static EnemyAIState_EggShadowAndroidAI_MissileAttack instance;
        return &instance;
    }

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_MissileAttack, 0x8);

EnemyAIState_EggShadowAndroidAI_MissileAttack::EnemyAIState_EggShadowAndroidAI_MissileAttack()
    : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_MissileAttack::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggShadowAndroidAI_Jump : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_Jump();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_Jump *Instance() {
        static EnemyAIState_EggShadowAndroidAI_Jump instance;
        return &instance;
    }

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_Jump, 0x8);

EnemyAIState_EggShadowAndroidAI_Jump::EnemyAIState_EggShadowAndroidAI_Jump() : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_Jump::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggShadowAndroidAI_RejectHoming : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_RejectHoming();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_RejectHoming *Instance() {
        static EnemyAIState_EggShadowAndroidAI_RejectHoming instance;
        return &instance;
    }

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_RejectHoming, 0x8);

EnemyAIState_EggShadowAndroidAI_RejectHoming::EnemyAIState_EggShadowAndroidAI_RejectHoming()
    : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_RejectHoming::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggShadowAndroidAI_HomingJump : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_HomingJump();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_HomingJump *Instance() {
        static EnemyAIState_EggShadowAndroidAI_HomingJump instance;
        return &instance;
    }

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_HomingJump, 0x8);

EnemyAIState_EggShadowAndroidAI_HomingJump::EnemyAIState_EggShadowAndroidAI_HomingJump()
    : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_HomingJump::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

class EnemyAIState_EggShadowAndroidAI_Falling : public TEnemyAIState {
  public:
    EnemyAIState_EggShadowAndroidAI_Falling();
    virtual void SetOwner(EnemyBaseAI *ai);
    virtual void Enter();
    virtual void Update();
    virtual void Exit();

    static EnemyAIState_EggShadowAndroidAI_Falling *Instance() {
        static EnemyAIState_EggShadowAndroidAI_Falling instance;
        return &instance;
    }

    /* 0x4 */ EggShadowAndroidAI *m_ai;
};
CHECK_SIZEOF(EnemyAIState_EggShadowAndroidAI_Falling, 0x8);

EnemyAIState_EggShadowAndroidAI_Falling::EnemyAIState_EggShadowAndroidAI_Falling() : m_ai(0) {}

void EnemyAIState_EggShadowAndroidAI_Falling::SetOwner(EnemyBaseAI *ai) {
    EggShadowAndroidAI *owner = dynamic_cast<EggShadowAndroidAI *>(ai);
    if (owner != 0) {
        m_ai = owner;
    }
}

EggShadowAndroidAI::EggShadowAndroidAI() {
    m_android = dynamic_cast<EggShadowAndroid *>(m_enemy->m_display);
}

EggShadowAndroidAI::~EggShadowAndroidAI() {}

void EggShadowAndroidAI::OnCommand(CharCommand &command) {
    if (command.m_type == CharCommand::TYPE_ANNOUNCE_ATTACK &&
        static_cast<AnnounceAttackCommand &>(command).m_kind ==
            AnnounceAttackCommand::KIND_HOMING_ATTACK) {
        m_target = static_cast<AnnounceAttackCommand &>(command).m_sender;
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        m_stateMachine.ChangeState(EnemyAIState_EggShadowAndroidAI_Jump::Instance());
    } else {
        EnemyBaseAI::OnCommand(command);
    }
}

void EggShadowAndroidAI::OnStart() {
    if (m_android->m_setData.appearType == EggShadowAndroid::APPEAR_STAND) {
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_GoHome::Instance());
    }
}

void EggShadowAndroidAI::OnWait() {
    m_stateMachine.ChangeState(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EggShadowAndroidAI::OnAttack() {
    m_stateMachine.ChangeState(EnemyAIState_EggShadowAndroidAI_MissileAttack::Instance());
}

void EnemyAIState_EggShadowAndroidAI_MissileAttack::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
}

void EnemyAIState_EggShadowAndroidAI_MissileAttack::Update() {
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        if (m_ai->m_enemy->CheckNearestPlayer() &&
            std::fabs(m_ai->m_targetInfo.GetYawError()) < DegreesToRadians(5.0f)) {
            m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetAttackMotion(), true);
        } else {
            m_ai->OnWait();
        }
    }
}

void EnemyAIState_EggShadowAndroidAI_MissileAttack::Exit() {
    m_ai->m_android->ReleaseLockonTarget();
}

void EnemyAIState_EggShadowAndroidAI_Jump::Enter() {
    m_ai->m_android->m_damageFlags.Set(EggShadowAndroid::DAMAGE_NO_HOMING);
    m_ai->m_stateMachine.Lock();
    m_ai->m_enemy->m_status->SetMotion(EggShadowAndroid::MOTION_JUMP_START, true);
    m_ai->m_timer.Set(0.75f);
    m_ai->m_enemy->GetVelocity() = Vector3(0.0f, 100.0f, 0.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_EggShadowAndroidAI_Jump::Update() {
    /* The original (USA (GUPE8P) 0x8029E804-0x8029E820) locks m_target and reads the position
     * before the expired() test below, without a null test: it relies on the target that
     * OnCommand stored before switching to this state still being alive. An expired target
     * would dereference an empty shared_ptr here. */
    m_ai->m_enemy->GetCharInfo().lock()->TurnYawToPosition(m_ai->m_target.lock()->m_position,
                                                           10.0f);
    if (!m_ai->m_timer.IsExpired()) {
        m_ai->m_enemy->GetAcceleration() += Vector3(0.0f, 270.0f, 0.0f);
    }
    if (!m_ai->m_target.expired() &&
        m_ai->m_target.lock()->m_position.y < m_ai->m_enemy->GetPosition().y + 5.0f &&
        IsPlayerInHomingAttack(m_ai->m_target.lock())) {
        m_ai->m_stateMachine.Unlock();
        m_ai->m_stateMachine.ChangeState(EnemyAIState_EggShadowAndroidAI_RejectHoming::Instance());
        return;
    }
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_enemy->m_status->SetMotion(EggShadowAndroid::MOTION_JUMP, true);
            m_ai->m_android->StartJumpEffect();
            m_ai->m_step = 1;
        }
        break;
    case 1:
        if (m_ai->m_enemy->GetVelocity().y < 0.0f || m_ai->m_enemy->m_movement->IsOnGround()) {
            m_ai->m_android->StopJumpEffect();
            m_ai->m_step = 2;
        }
        break;
    case 2:
        if (m_ai->m_enemy->m_status->IsMotionEnd()) {
            m_ai->m_stateMachine.Unlock();
            m_ai->m_stateMachine.ChangeState(EnemyAIState_EggShadowAndroidAI_Falling::Instance());
            return;
        }
        break;
    }
    m_ai->m_android->UpdatePosition();
}

void EnemyAIState_EggShadowAndroidAI_Jump::Exit() {
    m_ai->m_android->m_damageFlags.Reset(EggShadowAndroid::DAMAGE_NO_HOMING);
    m_ai->m_android->StopJumpEffect();
    m_ai->m_stateMachine.Unlock();
}

void EnemyAIState_EggShadowAndroidAI_RejectHoming::Enter() {
    m_ai->m_android->m_damageFlags.Set(EggShadowAndroid::DAMAGE_NO_HOMING);
    m_ai->m_stateMachine.Lock();
    if (m_ai->m_enemy->m_status->GetCurrentMotion() != EggShadowAndroid::MOTION_JUMP) {
        m_ai->m_enemy->m_status->SetMotion(EggShadowAndroid::MOTION_JUMP, true);
    }
    AudioManager::Instance()->Play(SE_SD05_JUMPDASH, &m_ai->m_enemy->GetPosition(), 0,
                                   SE_OPTION_POSITION);
    m_ai->m_android->StartBelt();
    m_ai->m_android->m_moveFlags.Set(EggShadowAndroid::MOVE_HOMING);
    m_ai->m_timer.Set(3.0f);
    m_ai->m_step = 0;
}

void EnemyAIState_EggShadowAndroidAI_RejectHoming::Update() {
    if (m_ai->m_android->IsHitByHomingAttack()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->m_stateMachine.ChangeState(EnemyAIState_EggShadowAndroidAI_HomingJump::Instance());
        return;
    }
    if (m_ai->m_timer.IsExpired() || m_ai->m_target.expired()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->m_stateMachine.ChangeState(EnemyAIState_EggShadowAndroidAI_Falling::Instance());
        return;
    }
    m_ai->m_enemy->GetCharInfo().lock()->TurnToPosition(m_ai->m_target.lock()->m_position, 10.0f);
    Vector3 forward = RotateY(Vector3(0.0f, 0.0f, -1.0f), m_ai->m_enemy->GetRotation().y);
    forward = RotateX(forward, m_ai->m_enemy->GetRotation().x);
    forward = RotateZ(forward, m_ai->m_enemy->GetRotation().z);
    m_ai->m_enemy->GetAcceleration() += forward * 1000.0f;
    m_ai->m_enemy->GetVelocity() = forward * m_ai->m_enemy->GetVelocity().Length();
    m_ai->m_android->UpdatePosition();
}

void EnemyAIState_EggShadowAndroidAI_RejectHoming::Exit() {
    m_ai->m_android->m_damageFlags.Reset(EggShadowAndroid::DAMAGE_NO_HOMING);
    m_ai->m_stateMachine.Unlock();
    m_ai->m_android->m_moveFlags.Reset(EggShadowAndroid::MOVE_HOMING);
    m_ai->m_android->StopBelt();
}

void EnemyAIState_EggShadowAndroidAI_HomingJump::Enter() {
    m_ai->m_android->m_damageFlags.Set(EggShadowAndroid::DAMAGE_NO_HOMING);
    m_ai->m_stateMachine.Lock();
    m_ai->m_timer.Set(0.75f);
    m_ai->m_enemy->GetVelocity() = Vector3(0.0f, 100.0f, 0.0f);
    m_ai->m_step = 0;
}

/* The motions that the HomingJump state picks from at random once the enemy's status allows it
 * (slot 0x28). */
static const int s_homingJumpMotions[3] = {
    EggShadowAndroid::MOTION_HOMING_JUMP1,
    EggShadowAndroid::MOTION_HOMING_JUMP2,
    EggShadowAndroid::MOTION_HOMING_JUMP3,
};

void EnemyAIState_EggShadowAndroidAI_HomingJump::Update() {
    if (!m_ai->m_timer.IsExpired()) {
        m_ai->m_enemy->GetAcceleration() += Vector3(0.0f, 200.0f, 0.0f);
    }
    switch (m_ai->m_step) {
    case 0:
        if (m_ai->m_enemy->m_status->IsMotionEnd()) {
            //! @bug RandomInt can return its count itself (its float rounds up to 1), and the
            //! original then reads the word after the three motions (USA (GUPE8P) 0x8029E004,
            //! Japan (GUPJ8P) 0x8029E41C, PAL (GUPP8P) 0x8029E410).
#ifdef SHADOW_MATCHING
            m_ai->m_enemy->m_status->SetMotion(s_homingJumpMotions[RandomInt(3)], true);
#else
            /* Builds without SHADOW_MATCHING take the last motion instead. Matching builds keep
             * the original's single expression: a named index changes its registers. */
            u32 motion = RandomInt(3);
            if (motion >= 3) {
                motion = 2;
            }
            m_ai->m_enemy->m_status->SetMotion(s_homingJumpMotions[motion], true);
#endif
            m_ai->m_step++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
            m_ai->m_stateMachine.Unlock();
            m_ai->m_stateMachine.ChangeState(EnemyAIState_EggShadowAndroidAI_Falling::Instance());
            return;
        }
        break;
    }
    m_ai->m_android->UpdatePosition();
}

void EnemyAIState_EggShadowAndroidAI_HomingJump::Exit() {
    m_ai->m_android->m_damageFlags.Reset(EggShadowAndroid::DAMAGE_NO_HOMING);
    m_ai->m_stateMachine.Unlock();
}

void EnemyAIState_EggShadowAndroidAI_Falling::Enter() {
    m_ai->m_enemy->GetVelocity() = Vector3(0.0f, -1.0f, 0.0f);
    m_ai->m_android->m_damageFlags.Set(EggShadowAndroid::DAMAGE_NO_HOMING);
    m_ai->m_stateMachine.Lock();
    if (m_ai->m_enemy->m_status->GetCurrentMotion() != EggShadowAndroid::MOTION_JUMP) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetFallMotion(), true);
    }
    m_ai->m_android->StartFlightEffect();
}

void EnemyAIState_EggShadowAndroidAI_Falling::Update() {
    m_ai->m_enemy->GetRotation().x = LerpAngle(m_ai->m_enemy->GetRotation().x, 0.0f, 0.5f);
    m_ai->m_enemy->GetRotation().z = LerpAngle(m_ai->m_enemy->GetRotation().z, 0.0f, 0.5f);
    if (m_ai->m_enemy->m_status->GetCurrentMotion() == EggShadowAndroid::MOTION_JUMP &&
        m_ai->m_enemy->m_status->IsMotionEnd()) {
        m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetFallMotion(), true);
    }
    float ground = m_ai->m_enemy->m_movement->GetGroundHeight();
    if (m_ai->m_enemy->GetPosition().y - ground < 10.0f) {
        m_ai->m_android->m_damageFlags.Reset(EggShadowAndroid::DAMAGE_NO_HOMING);
        m_ai->m_android->StopFlightEffect();
    }
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->m_stateMachine.Unlock();
        m_ai->m_enemy->GetRotation().x = 0.0f;
        m_ai->m_enemy->GetRotation().z = 0.0f;
        m_ai->OnWait();
    }
}

void EnemyAIState_EggShadowAndroidAI_Falling::Exit() {
    m_ai->m_android->m_damageFlags.Reset(EggShadowAndroid::DAMAGE_NO_HOMING);
    m_ai->m_stateMachine.Unlock();
    m_ai->m_android->StopFlightEffect();
}

} // namespace EggShadowAndroid
