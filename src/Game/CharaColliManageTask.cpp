/* CharaColliManageTask (class described in Game/CharaColliManageTask.h). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/CharaColliManageTask.h"
#include "Game/CharaColliManager.h"
#include "Game/fn_801DDDD4.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

const char *CharaColliManageTask::s_name = "CharaColliManageTask";

CharaColliManageTask::CharaColliManageTask(Task *parent) : Task(parent) {
    m_name = s_name;
    fn_801DDDD4();
}

CharaColliManageTask::~CharaColliManageTask() {}

void CharaColliManageTask::Update(float) {
    CharaColliManagerSingleton::Instance()->fn_800C6C80();
}

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
