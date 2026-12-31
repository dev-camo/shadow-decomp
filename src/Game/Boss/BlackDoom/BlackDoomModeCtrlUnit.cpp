/* BlackDoomModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_DOOM boss, which
 * creates a unit for each mode (BlackDoomModeCtrlUnit_WAIT to _MOVETEST, see
 * BlackDoomModeCtrlUnitModes.h). The linker keeps this file's copies of the units' inline methods
 * and vtables. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BlackDoom/BlackDoomModeCtrlUnitModes.h"
#include "Game/Boss/BlackDoom/BlackDoomModeCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"

BossCtrlUnit *BlackDoomModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    /* MODE_NONE, MODE_WAIT and any number outside the enumeration give WAIT. */
    case MODE_NONE:
    case MODE_WAIT:
    default:
        return new BlackDoomModeCtrlUnit_WAIT(m_blackDoomParam);
    case MODE_EDIT:
        return new BlackDoomModeCtrlUnit_EDIT(m_blackDoomParam);
    case MODE_GET_COMBO:
        return new BlackDoomModeCtrlUnit_GET_COMBO(m_blackDoomParam);
    case MODE_GET_ATK:
        return new BlackDoomModeCtrlUnit_GET_ATK(m_blackDoomParam);
    case MODE_ATK_READY:
        return new BlackDoomModeCtrlUnit_ATK_READY(m_blackDoomParam);
    case MODE_ATK_DISK:
        return new BlackDoomModeCtrlUnit_ATK_DISK(m_blackDoomParam);
    case MODE_ATK_METEOR:
        return new BlackDoomModeCtrlUnit_ATK_METEOR(m_blackDoomParam);
    case MODE_ATK_BOOMERANG:
        return new BlackDoomModeCtrlUnit_ATK_BOOMERANG(m_blackDoomParam);
    case MODE_START:
        return new BlackDoomModeCtrlUnit_START(m_blackDoomParam);
    case MODE_BELOW_HALF:
        return new BlackDoomModeCtrlUnit_BELOW_HALF(m_blackDoomParam);
    case MODE_DEATH:
        return new BlackDoomModeCtrlUnit_DEATH(m_blackDoomParam);
    case MODE_MOVETEST:
        return new BlackDoomModeCtrlUnit_MOVETEST(m_blackDoomParam);
    }
}

BlackDoomModeCtrlUnit::~BlackDoomModeCtrlUnit() {}

bool BlackDoomModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
