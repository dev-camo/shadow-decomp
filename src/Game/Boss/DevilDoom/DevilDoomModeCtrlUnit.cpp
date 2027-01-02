/* DevilDoomModeCtrlUnit (class name from RTTI): the mode control unit of the DEVIL_DOOM boss, which
 * creates a unit for each mode (DevilDoomModeCtrlUnit_WAIT to _DEATH, see DevilDoomModeCtrlUnit.h).
 * The linker keeps this file's copies of the units' inline methods and vtables. File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Boss/DevilDoom/DevilDoomModeCtrlUnit.h"
#include "Game/Boss/DevilDoom/DevilDoomCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"

/* Modes 1 and 3 to 14 select a unit; any other value, including MODE_NONE and MODE_WAIT, gives
 * WAIT. */
BossCtrlUnit *DevilDoomModeCtrlUnit::CreateUnit(int mode) {
    BossCtrlUnit *unit = 0;
    switch (mode) {
    default:
        unit = new DevilDoomModeCtrlUnit_WAIT(m_devilDoomParam);
        break;
    case MODE_EDIT:
        unit = new DevilDoomModeCtrlUnit_EDIT(m_devilDoomParam);
        break;
    case MODE_GET_ATK:
        unit = new DevilDoomModeCtrlUnit_GET_ATK(m_devilDoomParam);
        break;
    case MODE_INVERSE:
        unit = new DevilDoomModeCtrlUnit_INVERSE(m_devilDoomParam);
        break;
    case MODE_CHAOS_CONTROL:
        unit = new DevilDoomModeCtrlUnit_CHAOS_CONTROL(m_devilDoomParam);
        break;
    case MODE_ATK_FIRE:
        unit = new DevilDoomModeCtrlUnit_ATK_FIRE(m_devilDoomParam);
        break;
    case MODE_ATK_PSYCHO_PREPARE:
        unit = new DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE(m_devilDoomParam);
        break;
    case MODE_ATK_PSYCHO_THROW:
        unit = new DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW(m_devilDoomParam);
        break;
    case MODE_ATK_BIT1:
        unit = new DevilDoomModeCtrlUnit_ATK_BIT1(m_devilDoomParam);
        break;
    case MODE_ATK_BIT2:
        unit = new DevilDoomModeCtrlUnit_ATK_BIT2(m_devilDoomParam);
        break;
    case MODE_ATK_BIT3:
        unit = new DevilDoomModeCtrlUnit_ATK_BIT3(m_devilDoomParam);
        break;
    case MODE_START:
        unit = new DevilDoomModeCtrlUnit_START(m_devilDoomParam);
        break;
    case MODE_BELOW_HALF:
        unit = new DevilDoomModeCtrlUnit_BELOW_HALF(m_devilDoomParam);
        break;
    case MODE_DEATH:
        unit = new DevilDoomModeCtrlUnit_DEATH(m_devilDoomParam);
        break;
    }
    return unit;
}

DevilDoomModeCtrlUnit::~DevilDoomModeCtrlUnit() {}

bool DevilDoomModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
