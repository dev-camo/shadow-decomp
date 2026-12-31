/* WaitInitialize (base GameSystem; class and base names from RTTI; file name inferred from the
 * class). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/System/WaitInitialize.h"
#include "Game/Common/SystemModeManager.h"

WaitInitialize::WaitInitialize() {
    m_frameCount = 0;
}

WaitInitialize::~WaitInitialize() {}

bool WaitInitialize::Initialize() {
    return true;
}

int WaitInitialize::Update() {
    m_frameCount++;
    if (m_frameCount > 30) {
        SystemModeManager::Mode mode = SystemModeManager::Instance()->GetStartMode(0);

        SystemModeManager::Instance()->SetNextMode(mode);
        return 1;
    }
    return 0;
}

bool WaitInitialize::Finalize() {
    return true;
}

void WaitInitialize::RequestExit() {}
