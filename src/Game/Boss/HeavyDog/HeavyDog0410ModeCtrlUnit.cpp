/* HeavyDog0410ModeCtrlUnit (class name from RTTI): the mode control unit of the HEAVY_DOG_0410
 * boss, which creates a unit for each mode (HeavyDog0410ModeCtrlUnit_WAIT to _MOVETEST, see
 * HeavyDog0410ModeCtrlUnit.h). The linker keeps this file's copies of the units' inline methods and
 * vtables. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Boss/HeavyDog/HeavyDog0410ModeCtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDog0410CtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"

/* Modes 1 and 3 to 12 select a unit; any other value, including MODE_NONE and MODE_WAIT, gives
 * WAIT. */
BossCtrlUnit *HeavyDog0410ModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    default:
        return new HeavyDog0410ModeCtrlUnit_WAIT(m_heavyDog0410Param);
    case MODE_EDIT:
        return new HeavyDog0410ModeCtrlUnit_EDIT(m_heavyDog0410Param);
    case MODE_CHASE:
        return new HeavyDog0410ModeCtrlUnit_CHASE(m_heavyDog0410Param);
    case MODE_ESCAPE:
        return new HeavyDog0410ModeCtrlUnit_ESCAPE(m_heavyDog0410Param);
    case MODE_GET_ATK:
        return new HeavyDog0410ModeCtrlUnit_GET_ATK(m_heavyDog0410Param);
    case MODE_START:
        return new HeavyDog0410ModeCtrlUnit_START(m_heavyDog0410Param);
    case MODE_BELOW_HALF:
        return new HeavyDog0410ModeCtrlUnit_BELOW_HALF(m_heavyDog0410Param);
    case MODE_DESTROY:
        return new HeavyDog0410ModeCtrlUnit_DESTROY(m_heavyDog0410Param);
    case MODE_ATK_ROCKET:
        return new HeavyDog0410ModeCtrlUnit_ATK_ROCKET(m_heavyDog0410Param);
    case MODE_ATK_BARRIER:
        return new HeavyDog0410ModeCtrlUnit_ATK_BARRIER(m_heavyDog0410Param);
    case MODE_ATK_MINE:
        return new HeavyDog0410ModeCtrlUnit_ATK_MINE(m_heavyDog0410Param);
    case MODE_MOVETEST:
        return new HeavyDog0410ModeCtrlUnit_MOVETEST(m_heavyDog0410Param);
    }
}

HeavyDog0410ModeCtrlUnit::~HeavyDog0410ModeCtrlUnit() {}

bool HeavyDog0410ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
