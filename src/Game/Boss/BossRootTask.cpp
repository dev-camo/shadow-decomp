/* BossRootTask (class described in BossRootTask.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Boss/BossRootTask.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/Gadget/Gadget.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Math/Geometry.h"

const char *BossRootTask::s_name = "BossRootTask";

/* The effect launcher that the boss files share (described in BossRootTask.h). */
boost::shared_ptr<SonicteamUSA::System::Effect::EffectLaunchInfoUSA> g_bossEffectLaunchInfo;

BossRootTask::BossRootTask(Task *parent, SetAdapter *owner, bool startInWait,
                           BossVarParam *varParam)
    : Task(parent), m_param(varParam) {
    m_name = s_name;
    if (owner) {
        m_owner = owner;
        m_owner->AttachTask(this);
    }
    m_initialized = false;
    m_startInWait = startInWait;
}

BossRootTask::~BossRootTask() {
    if (m_owner) {
        m_owner->DetachTask();
        m_owner = 0;
    }
}

void BossRootTask::Update(float dt) {
    if (!m_initialized) {
        if (ResourceManager::Instance()->GetLoadState(RESOURCE_BOSS) == Resource::LOAD_FINISHED &&
            StageActionManager::Instance()->m_actionId == StageAction::Play) {
            Init();
            m_initialized = true;
        } else {
            /* This return is an unreachable branch to the epilogue in the original (0x8027DF14
             * in USA); the failed tests jump to the epilogue directly. An early return before
             * the Init call compiles to different code (0x100 bytes instead of 0x104). */
            return;
        }
    }

    if (m_owner) {
        if (m_owner->IsEditing()) {
            if (m_param->m_mode != 1) {
                m_param->m_nextMode = 1;
            }
            if (m_owner->IsChanged()) {
                ReadOwner();
                m_owner->ClearChanged();
            }
        } else if (m_param->m_mode == 1) {
            m_param->m_nextMode = 2;
        }

        if (m_owner->MustFinish()) {
            Finish();
            return;
        }
    }
}

void BossRootTask::ReadOwner() {
    m_owner->GetPosition(&m_param->m_charInfo->m_position);
    m_owner->GetRotation(&m_param->m_charInfo->m_rotation);
    m_param->m_charInfo->m_rotation.x = NormalizeAngle(m_param->m_charInfo->m_rotation.x);
    m_param->m_charInfo->m_rotation.y = NormalizeAngle(m_param->m_charInfo->m_rotation.y);
    m_param->m_charInfo->m_rotation.z = NormalizeAngle(m_param->m_charInfo->m_rotation.z);
}
