/* WaitInitialize (base GameSystem; class and base names from RTTI; file name inferred from the
 * class). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/WaitInitialize.h"
#include "Game/Singleton.h"
#include "Game/UnkObject_801E59B8.h"

WaitInitialize::WaitInitialize() {
    m_frameCount = 0;
}

WaitInitialize::~WaitInitialize() {}

bool WaitInitialize::UnkSlot1() {
    return true;
}

int WaitInitialize::UnkSlot2() {
    m_frameCount++;
    if (m_frameCount > 30) {
        int kind = Sonicteam::System::Singleton<
                       UnkObject_801E59B8,
                       Sonicteam::System::CreateStatic<UnkObject_801E59B8> >::Instance()
                       ->fn_801E5850(0);

        Sonicteam::System::Singleton<
            UnkObject_801E59B8, Sonicteam::System::CreateStatic<UnkObject_801E59B8> >::Instance()
            ->fn_801E5858(kind);
        return 1;
    }
    return 0;
}

bool WaitInitialize::UnkSlot3() {
    return true;
}

void WaitInitialize::UnkSlot4() {}
