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
    switch (mode) {
    default:
        return new DevilDoomModeCtrlUnit_WAIT(m_devilDoomParam);
    case MODE_EDIT:
        return new DevilDoomModeCtrlUnit_EDIT(m_devilDoomParam);
    case MODE_GET_ATK:
        return new DevilDoomModeCtrlUnit_GET_ATK(m_devilDoomParam);
    case MODE_INVERSE:
        return new DevilDoomModeCtrlUnit_INVERSE(m_devilDoomParam);
    case MODE_CHAOS_CONTROL:
        return new DevilDoomModeCtrlUnit_CHAOS_CONTROL(m_devilDoomParam);
    case MODE_ATK_FIRE:
        return new DevilDoomModeCtrlUnit_ATK_FIRE(m_devilDoomParam);
    case MODE_ATK_PSYCHO_PREPARE:
        return new DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE(m_devilDoomParam);
    case MODE_ATK_PSYCHO_THROW:
        return new DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW(m_devilDoomParam);
    case MODE_ATK_BIT1:
        return new DevilDoomModeCtrlUnit_ATK_BIT1(m_devilDoomParam);
    case MODE_ATK_BIT2:
        return new DevilDoomModeCtrlUnit_ATK_BIT2(m_devilDoomParam);
    case MODE_ATK_BIT3:
        return new DevilDoomModeCtrlUnit_ATK_BIT3(m_devilDoomParam);
    case MODE_START:
        return new DevilDoomModeCtrlUnit_START(m_devilDoomParam);
    case MODE_BELOW_HALF:
        return new DevilDoomModeCtrlUnit_BELOW_HALF(m_devilDoomParam);
    case MODE_DEATH:
        return new DevilDoomModeCtrlUnit_DEATH(m_devilDoomParam);
    }
}

DevilDoomModeCtrlUnit::~DevilDoomModeCtrlUnit() {}

bool DevilDoomModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
