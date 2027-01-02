/* BlackDoomModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_DOOM boss, which
 * creates a unit for each mode (BlackDoomModeCtrlUnit_WAIT to _MOVETEST, see
 * BlackDoomModeCtrlUnitModes.h). The linker keeps this file's copies of the units' inline methods
 * and vtables. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BlackDoom/BlackDoomModeCtrlUnitModes.h"
#include "Game/Boss/BlackDoom/BlackDoomModeCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"

BossCtrlUnit *BlackDoomModeCtrlUnit::CreateUnit(int mode) {
    BossCtrlUnit *unit = 0;
    switch (mode) {
    /* MODE_NONE, MODE_WAIT and any number outside the enumeration give WAIT. */
    case MODE_NONE:
    case MODE_WAIT:
    default:
        unit = new BlackDoomModeCtrlUnit_WAIT(m_blackDoomParam);
        break;
    case MODE_EDIT:
        unit = new BlackDoomModeCtrlUnit_EDIT(m_blackDoomParam);
        break;
    case MODE_GET_COMBO:
        unit = new BlackDoomModeCtrlUnit_GET_COMBO(m_blackDoomParam);
        break;
    case MODE_GET_ATK:
        unit = new BlackDoomModeCtrlUnit_GET_ATK(m_blackDoomParam);
        break;
    case MODE_ATK_READY:
        unit = new BlackDoomModeCtrlUnit_ATK_READY(m_blackDoomParam);
        break;
    case MODE_ATK_DISK:
        unit = new BlackDoomModeCtrlUnit_ATK_DISK(m_blackDoomParam);
        break;
    case MODE_ATK_METEOR:
        unit = new BlackDoomModeCtrlUnit_ATK_METEOR(m_blackDoomParam);
        break;
    case MODE_ATK_BOOMERANG:
        unit = new BlackDoomModeCtrlUnit_ATK_BOOMERANG(m_blackDoomParam);
        break;
    case MODE_START:
        unit = new BlackDoomModeCtrlUnit_START(m_blackDoomParam);
        break;
    case MODE_BELOW_HALF:
        unit = new BlackDoomModeCtrlUnit_BELOW_HALF(m_blackDoomParam);
        break;
    case MODE_DEATH:
        unit = new BlackDoomModeCtrlUnit_DEATH(m_blackDoomParam);
        break;
    case MODE_MOVETEST:
        unit = new BlackDoomModeCtrlUnit_MOVETEST(m_blackDoomParam);
        break;
    }
    return unit;
}

BlackDoomModeCtrlUnit::~BlackDoomModeCtrlUnit() {}

bool BlackDoomModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
