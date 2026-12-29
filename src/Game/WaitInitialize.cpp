/* WaitInitialize (base GameSystem; class and base names from RTTI; file name inferred from the
 * class). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/WaitInitialize.h"
#include "Game/UnkObject_801E59B8.h"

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
        UnkObject_801E59B8::Mode mode = UnkObject_801E59B8::Instance()->GetStartMode(0);

        UnkObject_801E59B8::Instance()->SetNextMode(mode);
        return 1;
    }
    return 0;
}

bool WaitInitialize::Finalize() {
    return true;
}

void WaitInitialize::RequestExit() {}
