/* BkWingLargeAI, the AI of the BK_WINGLARGE enemy, and its ResistVacuum, Caution, Attack and
 * DeadToAirWing states (class names from RTTI); original filename unknown. */
#include "Game/Enemy/AI/BkWingLargeAI.h"
#include "Game/Enemy/BkWingLarge.h"
#include "Game/Common/CharCommand.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Enemy/AI/EnemyAIState.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Vehicle/Vehicle.h"
#include "Game/Vehicle/VehicleTask.h"
#include "Game/Math/Geometry.h"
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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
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
    if (owner) {
        m_ai = owner;
    }
}

BkWingLargeAI::BkWingLargeAI() {
    m_wing = dynamic_cast<BkWingLargeBase *>(m_enemy->m_display);
}

void BkWingLargeAI::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_VACUUM:
        if (!m_wing->FollowsPath()) {
            m_stateMachine.ChangeState(EnemyAIState_BkWingLargeAI_ResistVacuum::Instance());
            command.m_flags |= CharCommand::FLAG_RECEIVED;
            return;
        }
        break;
    }
    FlyerCommonAI::OnCommand(command);
}

void BkWingLargeAI::OnWait() {
    if (m_wing->FollowsPath()) {
        m_stateMachine.ChangeState(EnemyAIState_FlyerCommonAI_MoveOnPath::Instance());
    } else {
        m_stateMachine.ChangeState(EnemyAIState_FlyerCommonAI_WaitFloating::Instance());
    }
}

void BkWingLargeAI::OnCaution() {
    if (m_wing->CanAttack()) {
        m_stateMachine.ChangeState(EnemyAIState_BkWingLargeAI_Caution::Instance());
    }
}

void BkWingLargeAI::OnDefeat() {
    if (m_wing->m_setData.type & 0xF) {
        m_stateMachine.ChangeState(EnemyAIState_BkWingLargeAI_DeadToAirWing::Instance());
    } else {
        FlyerCommonAI::OnDefeat();
    }
}

void BkWingLargeAI::CreateVehicle() {
    const bool useAirBolt = ((m_wing->m_setData.type >> 4) & 0xF) != 0;
    Vehicle::Kind::Id kind = useAirBolt ? Vehicle::Kind::AirBolt : Vehicle::Kind::AirWing;
    Vehicle::VehicleTask *task = Vehicle::CreateVehicle(kind);
    if (task) {
        task->SetTransform(&m_enemy->GetPosition(), &m_enemy->GetRotation());
        task->RemoveWhenOutOfRange();
        SetAdapter *owner = m_enemy->m_set->GetSetAdapter();
        if (owner) {
            task->SetRemovalRange(owner->GetRangeWithMargin());
        } else {
            task->SetRemovalRange(500.0f);
        }
        AudioManager::Instance()->Play(SE_EN069_AIRBOLT4, &m_enemy->GetPosition(), 0,
                                       SE_OPTION_POSITION);
        m_enemy->m_display->PlayAppearEffect();
    }
}

void EnemyAIState_BkWingLargeAI_ResistVacuum::Enter() {
    m_ai->m_enemy->m_display->GetRender()->SetSpeedScale(3.0f);
    if (m_ai->m_enemy->m_status->GetCurrentMotion() != BkWingLargeBase::MOTION_RESIST_VACUUM) {
        m_ai->m_enemy->m_status->SetMotion(BkWingLargeBase::MOTION_RESIST_VACUUM, true);
    }
    m_ai->m_timer.Set(1.0f);
}

void EnemyAIState_BkWingLargeAI_ResistVacuum::Update() {
    Vector3 direction(-m_ai->m_targetInfo.GetDirection());
    m_ai->m_turnControl.TurnToDirection(direction);
    if (m_ai->m_timer.IsExpired()) {
        m_ai->OnWait();
    }
}

void EnemyAIState_BkWingLargeAI_ResistVacuum::Exit() {
    m_ai->m_enemy->m_display->GetRender()->SetSpeedScale(1.0f);
}

void EnemyAIState_BkWingLargeAI_Caution::Enter() {
    m_ai->m_timer.Set(1.0f);
}

void EnemyAIState_BkWingLargeAI_Caution::Update() {
    Vector3 direction(m_ai->m_targetInfo.GetDirection());
    direction.y += 10.0f;
    m_ai->m_turnControl.TurnToDirection(direction);
    if (m_ai->m_timer.IsExpired()) {
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWingLargeAI_Attack::Instance());
    }
}

void EnemyAIState_BkWingLargeAI_Caution::Exit() {}

void EnemyAIState_BkWingLargeAI_Attack::Enter() {
    m_ai->m_wing->StartAttack();
    m_ai->m_enemy->PlaySound(SE_EN068_AIRBOLT3);
}

void EnemyAIState_BkWingLargeAI_Attack::Update() {
    Vector3 direction(m_ai->m_targetInfo.GetDirection());
    direction.y += 5.0f;
    m_ai->m_turnControl.TurnToDirection(direction);
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        if (!m_ai->m_enemy->IsInBoundary(m_ai->GetTargetPosition())) {
            m_ai->OnWait();
            return;
        }
        m_ai->m_stateMachine.ChangeState(EnemyAIState_BkWingLargeAI_Caution::Instance());
    }
}

void EnemyAIState_BkWingLargeAI_Attack::Exit() {
    m_ai->m_wing->StopAttack();
}

void EnemyAIState_BkWingLargeAI_DeadToAirWing::Enter() {
    m_ai->m_enemy->m_status->SetMotion(m_ai->m_enemy->m_parameter->GetDeadMotion(), true);
}

void EnemyAIState_BkWingLargeAI_DeadToAirWing::Update() {
    m_ai->m_enemy->GetRotation().x = LerpAngle(m_ai->m_enemy->GetRotation().x, 0.0f, 0.5f);
    m_ai->m_enemy->GetRotation().z = LerpAngle(m_ai->m_enemy->GetRotation().z, 0.0f, 0.5f);
    if (m_ai->m_enemy->m_status->IsSequenceFinished()) {
        m_ai->CreateVehicle();
        m_ai->m_enemy->m_set->RequestFinish();
    }
}

void EnemyAIState_BkWingLargeAI_DeadToAirWing::Exit() {}
