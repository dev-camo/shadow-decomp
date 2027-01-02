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
    BossCtrlUnit *unit = 0;
    switch (mode) {
    /* MODE_NONE, MODE_WAIT and any number outside the enumeration give WAIT. */
    case MODE_NONE:
    default:
        unit = new HeavyDog0510ModeCtrlUnit_WAIT(m_heavyDog0510Param);
        break;
    case MODE_EDIT:
        unit = new HeavyDog0510ModeCtrlUnit_EDIT(m_heavyDog0510Param);
        break;
    case MODE_CHASE:
        unit = new HeavyDog0510ModeCtrlUnit_CHASE(m_heavyDog0510Param);
        break;
    case MODE_ESCAPE:
        unit = new HeavyDog0510ModeCtrlUnit_ESCAPE(m_heavyDog0510Param);
        break;
    case MODE_GET_ATK:
        unit = new HeavyDog0510ModeCtrlUnit_GET_ATK(m_heavyDog0510Param);
        break;
    case MODE_START:
        unit = new HeavyDog0510ModeCtrlUnit_START(m_heavyDog0510Param);
        break;
    case MODE_BELOW_HALF:
        unit = new HeavyDog0510ModeCtrlUnit_BELOW_HALF(m_heavyDog0510Param);
        break;
    case MODE_DESTROY:
        unit = new HeavyDog0510ModeCtrlUnit_DESTROY(m_heavyDog0510Param);
        break;
    case MODE_ATK_ROCKET:
        unit = new HeavyDog0510ModeCtrlUnit_ATK_ROCKET(m_heavyDog0510Param);
        break;
    case MODE_ATK_BARRIER:
        unit = new HeavyDog0510ModeCtrlUnit_ATK_BARRIER(m_heavyDog0510Param);
        break;
    case MODE_ATK_MINE:
        unit = new HeavyDog0510ModeCtrlUnit_ATK_MINE(m_heavyDog0510Param);
        break;
    case MODE_MOVETEST:
        unit = new HeavyDog0510ModeCtrlUnit_MOVETEST(m_heavyDog0510Param);
        break;
    }
    return unit;
}

HeavyDog0510ModeCtrlUnit::~HeavyDog0510ModeCtrlUnit() {}

bool HeavyDog0510ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
