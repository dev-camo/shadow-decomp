/* CharaColliManageTask (class described in CharaColliManageTask.h). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Collision/CharaColliManageTask.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Common/CullingGroup.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

const char *CharaColliManageTask::s_name = "CharaColliManageTask";

CharaColliManageTask::CharaColliManageTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetupCullingGroups();
}

CharaColliManageTask::~CharaColliManageTask() {}

void CharaColliManageTask::Update(float) {
    CharaColliManagerSingleton::Instance()->Update();
}

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
