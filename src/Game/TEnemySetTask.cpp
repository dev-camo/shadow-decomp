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
#include "Game/fn_80177CF8.h"

TEnemySetBase::TEnemySetBase() : field_0x8(1) {
    field_0x14 = 0;
    field_0x15 = 0;
}

TEnemySetBase::~TEnemySetBase() {}

void TEnemySetBase::fn_8019B35C(SetAdapter *) {}

void TEnemySetBase::fn_8019B360(SetAdapter *owner) {
    fn_801A724C(owner);
}

extern "C" {
/* Stores pos at enemy->field_0x48 (unchecked non-null enemy). */
void fn_801A735C(Enemy *enemy, const Vector3 &pos) {
    enemy->field_0x48 = pos;
}

/* Stores rot at enemy->field_0x60 (unchecked non-null enemy). */
void fn_801A7340(Enemy *enemy, const UnkRotation3 &rot) {
    enemy->field_0x60 = rot;
}
}

/* Initializes enemy position, rotation, and boundary from owner (requires non-null owner,
 * m_enemy, and owner->GetParamBlock()). */
void TEnemySetBase::fn_801A724C(SetAdapter *owner) {
    Vector3 pos;
    UnkRotation3 rot;
    owner->GetPosition(&pos);
    owner->GetRotation(&rot);
    rot.x = NormalizeAngle(rot.x);
    rot.y = NormalizeAngle(rot.y);
    rot.z = NormalizeAngle(rot.z);
    fn_801A735C(m_enemy, pos);
    fn_801A7340(m_enemy, rot);
    *fn_8017C690(m_enemy) = pos;
    *fn_8017C684(m_enemy) = rot;
    const UnkEnemySetDataCommon *data =
        static_cast<const UnkEnemySetDataCommon *>(owner->GetParamBlock());
    m_enemy->m_boundary.fn_801A69FC(pos, rot, *data);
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
        if (!fn_80177CF8()) {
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
        m_enemy->m_display->fn_8019B3A0();
        m_enemy->m_status->fn_801A9138();
        m_enemy->m_control->fn_8019B420();
        m_enemy->m_movement->fn_8019B438();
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
        m_enemy->m_display->fn_8019B3A4(dt);
        m_enemy->m_movement->fn_8019B43C(dt);
        m_enemy->m_display->fn_8019B3A8(dt);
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
        boost::shared_ptr<CharInfo> charInfo(fn_8017D014(m_enemy).lock());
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

/* Updates fade alpha and steps m_enemy->m_set using fn_8017C3B0(m_enemy) rather than dt.
 * fn_8017C3B0 runs before testing m_set->fn_8018EBA0(), so m_enemy, its m_charInfo, that CharInfo's
 * m_frameTime, and m_enemy->m_set must be live (plus m_enemy->m_status when field_0x2C is
 * non-null). */
void TEnemySetTask::Update(float dt) {
    float step = fn_8017C3B0(m_enemy);
    if (m_enemy->m_set->fn_8018EBA0()) {
        Finish();
        return;
    }
    float alpha = m_enemy->field_0xEC;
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
    fn_8019AAD4(m_enemy, alpha);
    m_enemy->m_set->fn_8019B364(step);
}
