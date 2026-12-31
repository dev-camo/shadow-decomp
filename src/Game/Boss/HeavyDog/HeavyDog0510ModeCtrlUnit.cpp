/* HeavyDog0510ModeCtrlUnit (class name from RTTI): the control unit of the HEAVY_DOG_0510 boss
 * that runs its current mode through the mode units of HeavyDog0510ModeCtrlUnit.h.
 * BossModeCtrlUnit::Update passes CreateUnit BossVarParam::m_mode, which it fills from the
 * mode requested in m_nextMode (see BossVarParam). File name inferred from the class. The linker
 * keeps this file's copies of the inline methods and vtables of the mode units and of
 * HeavyDog0510CtrlUnit. The methods below are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDog0510CtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDog0510ModeCtrlUnit.h"

BossCtrlUnit *HeavyDog0510ModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    /* MODE_NONE, MODE_WAIT and any number outside the enumeration give WAIT. */
    case MODE_NONE:
    default:
        return new HeavyDog0510ModeCtrlUnit_WAIT(m_heavyDog0510Param);
    case MODE_EDIT:
        return new HeavyDog0510ModeCtrlUnit_EDIT(m_heavyDog0510Param);
    case MODE_CHASE:
        return new HeavyDog0510ModeCtrlUnit_CHASE(m_heavyDog0510Param);
    case MODE_ESCAPE:
        return new HeavyDog0510ModeCtrlUnit_ESCAPE(m_heavyDog0510Param);
    case MODE_GET_ATK:
        return new HeavyDog0510ModeCtrlUnit_GET_ATK(m_heavyDog0510Param);
    case MODE_START:
        return new HeavyDog0510ModeCtrlUnit_START(m_heavyDog0510Param);
    case MODE_BELOW_HALF:
        return new HeavyDog0510ModeCtrlUnit_BELOW_HALF(m_heavyDog0510Param);
    case MODE_DESTROY:
        return new HeavyDog0510ModeCtrlUnit_DESTROY(m_heavyDog0510Param);
    case MODE_ATK_ROCKET:
        return new HeavyDog0510ModeCtrlUnit_ATK_ROCKET(m_heavyDog0510Param);
    case MODE_ATK_BARRIER:
        return new HeavyDog0510ModeCtrlUnit_ATK_BARRIER(m_heavyDog0510Param);
    case MODE_ATK_MINE:
        return new HeavyDog0510ModeCtrlUnit_ATK_MINE(m_heavyDog0510Param);
    case MODE_MOVETEST:
        return new HeavyDog0510ModeCtrlUnit_MOVETEST(m_heavyDog0510Param);
    }
}

HeavyDog0510ModeCtrlUnit::~HeavyDog0510ModeCtrlUnit() {}

bool HeavyDog0510ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
