/* TEnemySetTask and TEnemySetBase (class names from RTTI): placed-enemy task and set-component
 * base. File name inferred from TEnemySetTask. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/TEnemySetTask.h"
#include "Game/Enemy.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/Gadget.h"
#include "Game/TEnemySetBase.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/StageManager.h"

TEnemySetBase::TEnemySetBase() : field_0x8(1) {
    field_0x14 = 0;
    field_0x15 = 0;
}

TEnemySetBase::~TEnemySetBase() {}

void TEnemySetBase::fn_8019B35C(SetAdapter *) {}

void TEnemySetBase::fn_8019B360(SetAdapter *owner) {
    fn_801A724C(owner);
}

/* Initializes enemy position, rotation, and boundary from owner (requires non-null owner,
 * m_enemy, and owner->GetParamBlock()). */
void TEnemySetBase::fn_801A724C(SetAdapter *owner) {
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

/* Advances the 4-stage enemy spawn/update state machine (cases 1 and 2 intentionally fall through
 * when ready; requires non-null m_enemy and its component pointers, plus a live owner from
 * fn_8017D788() on the ready path of state 1 for SetAdapter::GetPosition and on state 2 for
 * fn_8019B360). */
void TEnemySetBase::fn_8019B364(float dt) {
    switch (field_0x8) {
    case 1: {
        if (ResourceManager::Instance()->GetLoadState(m_enemy->m_resourceKey) !=
            Resource::LOAD_FINISHED) {
            break;
        }
        if (!IsStageInitialized()) {
            break;
        }
        Vector3 pos;
        fn_8017D788()->GetPosition(&pos);
        m_blockCheck = TBlockManage::CreateBlockCheck(&pos);
        field_0x8 = 2;
    }
    case 2: {
        bool ready = false;
        if (m_blockCheck && !TBlockManage::IsCheckLoading(m_blockCheck)) {
            ready = true;
        }
        if (!ready) {
            break;
        }
        m_blockCheck.reset();
        m_enemy->m_set->fn_8019B360(fn_8017D788());
        m_enemy->m_display->SetupDisplay();
        m_enemy->m_status->fn_801A9138();
        m_enemy->m_control->SetupCtrl();
        m_enemy->m_movement->SetupMovement();
        field_0x8 = 3;
    }
    case 3:
        m_enemy->m_status->fn_801A7FA0();
        if (m_enemy->m_status->fn_8017B720()) {
            m_enemy->field_0xF8 = g_gameState.clock.stageFrameCount;
            m_enemy->m_status->fn_801A8CE8();
            field_0x8 = 4;
        }
        break;
    case 4:
        m_enemy->m_status->BeginStatusUpdate(dt);
        m_enemy->m_status->fn_801A8440(dt);
        m_enemy->m_control->UpdateCtrl(dt);
        m_enemy->m_status->fn_801A83D8(dt);
        m_enemy->m_display->UpdateMotion(dt);
        m_enemy->m_movement->UpdateMovement(dt);
        m_enemy->m_display->UpdateDisplay(dt);
        m_enemy->m_status->EndStatusUpdate(dt);
        break;
    }
}

void TEnemySetBase::fn_8019B358() {
    field_0x15 = 1;
    SetAdapter *owner = fn_8017D788();
    if (owner != 0) {
        owner->DeactivateAndKeepState();
    }
}

void TEnemySetBase::fn_80187CB8() {
    field_0x15 = 1;
    SetAdapter *owner = fn_8017D788();
    if (owner != 0) {
        owner->DeactivateUntilOutOfRange();
    }
}

/* Binds owner to this task and passes m_enemy's CharInfo (requires non-null m_enemy when owner is
 * non-null). */
TEnemySetTask::TEnemySetTask(Task *parent, SetAdapter *owner) : Task(parent), field_0x2C(0) {
    if (owner != 0) {
        field_0x2C = owner;
        field_0x2C->AttachTask(this);
        boost::shared_ptr<CharInfo> charInfo(m_enemy->GetCharInfo().lock());
        field_0x2C->SetCharInfo(charInfo);
    }
}

/* Notifies owner on destruction unless m_set->fn_8019B350() is set (requires non-null m_enemy and
 * m_enemy->m_set when field_0x2C is non-null). */
TEnemySetTask::~TEnemySetTask() {
    if (field_0x2C != 0) {
        if (!m_enemy->m_set->fn_8019B350()) {
            field_0x2C->DetachTask();
            field_0x2C = 0;
        }
    }
}

/* The fade and the set component use the character's time step. GetDeltaTime runs even if
 * the set component requests an immediate finish. An owner that must finish or is out of range
 * skips the status check. */
void TEnemySetTask::Update(float dt) {
    float step = m_enemy->GetDeltaTime();
    if (m_enemy->m_set->fn_8018EBA0()) {
        Finish();
        return;
    }
    float alpha = m_enemy->GetAlpha();
    if (field_0x2C != 0) {
        if (field_0x2C->MustFinish()) {
            Finish();
            return;
        }
        if (field_0x2C->IsOutOfRange()) {
            alpha -= 2.0f * step;
            if (alpha < 0.0f) {
                Finish();
                return;
            }
        } else if (m_enemy->m_status->fn_8017B728()) {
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
    m_enemy->m_set->fn_8019B364(step);
}
