/* Mission::TimerMission (class name from RTTI): a virtual-base Mission with a countdown duration
 * and TimerMessageManage. Definitions are in reverse address order (deferred inlining emits
 * last-defined first). */
#include "Game/TimerMission.h"
#include "Game/GameState.h"

extern "C" bool fn_8000A950(float value);

namespace Mission {

TimerMission::TimerMission(int id, int index, float time)
    : Mission(id, index), field_0x8(time), field_0xC(id, index, time) {}

TimerMission::~TimerMission() {}

void TimerMission::fn_8016AA98() {
    float timer = g_gameState.clock.remainingTime;
    field_0xC.Update(timer);
    if (fn_8000A950(timer)) {
        fn_8016B270();
    }
}

void TimerMission::fn_8016AF40() {
    field_0xC.Save();
}

void TimerMission::fn_8016AF44() {
    field_0xC.Restore();
}

void TimerMission::fn_8016AF48() {
    field_0xC.Reset();
}

int TimerMission::fn_8016AF38() {
    return MISSION_KIND_TIMER;
}

} // namespace Mission
