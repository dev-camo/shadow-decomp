/* TEnemySetTask and TEnemySetBase (class names from RTTI): placed-enemy task and set-component
 * base. File name inferred from the first class, without its T (see VehicleCar.cpp). Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/EnemySetTask.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyCtrlFunc.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyMoveFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Enemy/EnemySetBase.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Stage/StageManager.h"

TEnemySetBase::TEnemySetBase() : m_state(STATE_WAIT_RESOURCES) {
    m_finishRequested = false;
    m_deactivated = false;
}

TEnemySetBase::~TEnemySetBase() {}

void TEnemySetBase::ResetFromSetData(SetAdapter *) {}

void TEnemySetBase::LoadSetData(SetAdapter *owner) {
    SetupPlacement(owner);
}

/* Initializes enemy position, rotation, and boundary from owner (requires non-null owner,
 * m_enemy, and owner->GetParamBlock()). */
void TEnemySetBase::SetupPlacement(SetAdapter *owner) {
    Vector3 pos;
    Angle3 rot;
    owner->GetPosition(&pos);
    owner->GetRotation(&rot);
    rot.x = NormalizeAngle(rot.x);
    rot.y = NormalizeAngle(rot.y);
    rot.z = NormalizeAngle(rot.z);
    m_enemy->SetHomePosition(pos);
    m_enemy->SetHomeRotation(rot);
    m_enemy->GetPosition() = pos;
    m_enemy->GetRotation() = rot;
    const EnemySetDataCommon *data =
        static_cast<const EnemySetDataCommon *>(owner->GetParamBlock());
    m_enemy->m_boundary.Setup(pos, rot, *data);
}

/* Setup needs a live set adapter. The first two states fall through when ready.
 * Regular updates start on the call after the enemy appears. */
void TEnemySetBase::UpdateSet(float dt) {
    switch (m_state) {
    case STATE_WAIT_RESOURCES: {
        if (ResourceManager::Instance()->GetLoadState(m_enemy->m_resourceKey) !=
            Resource::LOAD_FINISHED) {
            break;
        }
        if (!IsStageInitialized()) {
            break;
        }
        Vector3 pos;
        GetSetAdapter()->GetPosition(&pos);
        m_blockCheck = TBlockManage::CreateBlockCheck(&pos);
        m_state = STATE_WAIT_BLOCK;
    }
    case STATE_WAIT_BLOCK: {
        bool ready = false;
        if (m_blockCheck && !TBlockManage::IsCheckLoading(m_blockCheck)) {
            ready = true;
        }
        if (!ready) {
            break;
        }
        m_blockCheck.reset();
        m_enemy->m_set->LoadSetData(GetSetAdapter());
        m_enemy->m_display->SetupDisplay();
        m_enemy->m_status->SetupStatus();
        m_enemy->m_control->SetupCtrl();
        m_enemy->m_movement->SetupMovement();
        m_state = STATE_WAIT_APPEARANCE;
    }
    case STATE_WAIT_APPEARANCE:
        m_enemy->m_status->CheckAppearance();
        if (m_enemy->m_status->HasAppeared()) {
            m_enemy->m_appearanceFrame = g_gameState.clock.stageFrameCount;
            m_enemy->m_status->OnAppear();
            m_state = STATE_ACTIVE;
        }
        break;
    case STATE_ACTIVE:
        m_enemy->m_status->BeginStatusUpdate(dt);
        m_enemy->m_status->CheckMotionEnd(dt);
        m_enemy->m_control->UpdateCtrl(dt);
        m_enemy->m_status->UpdateMotionSequence(dt);
        m_enemy->m_display->UpdateMotion(dt);
        m_enemy->m_movement->UpdateMovement(dt);
        m_enemy->m_display->UpdateDisplay(dt);
        m_enemy->m_status->EndStatusUpdate(dt);
        break;
    }
}

void TEnemySetBase::DeactivateAndKeepState() {
    m_deactivated = true;
    SetAdapter *owner = GetSetAdapter();
    if (owner) {
        owner->DeactivateAndKeepState();
    }
}

void TEnemySetBase::DeactivateUntilOutOfRange() {
    m_deactivated = true;
    SetAdapter *owner = GetSetAdapter();
    if (owner) {
        owner->DeactivateUntilOutOfRange();
    }
}

/* Binds owner to this task and passes m_enemy's CharInfo (requires non-null m_enemy when owner is
 * non-null). */
TEnemySetTask::TEnemySetTask(Task *parent, SetAdapter *owner) : Task(parent), m_owner(0) {
    if (owner) {
        m_owner = owner;
        m_owner->AttachTask(this);
        boost::shared_ptr<CharInfo> charInfo(m_enemy->GetCharInfo().lock());
        m_owner->SetCharInfo(charInfo);
    }
}

/* Both deactivation paths already detach the task from its owner. A finish request alone
 * leaves that to the destructor. */
TEnemySetTask::~TEnemySetTask() {
    if (m_owner) {
        if (!m_enemy->m_set->IsDeactivated()) {
            m_owner->DetachTask();
            m_owner = 0;
        }
    }
}

/* The fade and the set component use the character's time step. GetDeltaTime runs even if
 * the set component requests an immediate finish. An owner that must finish or is out of range
 * skips the status check. */
void TEnemySetTask::Update(float dt) {
    float step = m_enemy->GetDeltaTime();
    if (m_enemy->m_set->IsFinishRequested()) {
        Finish();
        return;
    }
    float alpha = m_enemy->GetAlpha();
    if (m_owner) {
        if (m_owner->MustFinish()) {
            Finish();
            return;
        }
        if (m_owner->IsOutOfRange()) {
            alpha -= 2.0f * step;
            if (alpha < 0.0f) {
                Finish();
                return;
            }
        } else if (m_enemy->m_status->IsHidden()) {
            alpha -= 2.0f * step;
            if (alpha < 0.0f) {
                alpha = 0.0f;
            }
        } else {
            alpha += 2.0f * step;
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }
        }
    }
    m_enemy->SetAlpha(alpha);
    m_enemy->m_set->UpdateSet(step);
}
