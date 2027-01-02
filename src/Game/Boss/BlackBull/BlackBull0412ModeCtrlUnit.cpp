/* BlackBull0412ModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_BULL_0412
 * boss, which creates a unit for each mode (BlackBull0412ModeCtrlUnit_WAIT to _START, see
 * BlackBull0412ModeCtrlUnit.h). The linker keeps this file's copies of the units' inline methods
 * and vtables. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BlackBull/BlackBull0412ModeCtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBull0412CtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"

/* Modes 1, 4 and 6 to 14 select a unit; any other value, including MODE_NONE, MODE_WAIT,
 * MODE_CHASE, MODE_DIZZY and MODE_MOVETEST, gives WAIT. */
BossCtrlUnit *BlackBull0412ModeCtrlUnit::CreateUnit(int mode) {
    BossCtrlUnit *unit = 0;
    switch (mode) {
    default:
        unit = new BlackBull0412ModeCtrlUnit_WAIT(m_blackBull0412Param);
        break;
    case MODE_EDIT:
        unit = new BlackBull0412ModeCtrlUnit_EDIT(m_blackBull0412Param);
        break;
    case MODE_ESCAPE:
        unit = new BlackBull0412ModeCtrlUnit_ESCAPE(m_blackBull0412Param);
        break;
    case MODE_GET_COMBO:
        unit = new BlackBull0412ModeCtrlUnit_GET_COMBO(m_blackBull0412Param);
        break;
    case MODE_GET_ATK:
        unit = new BlackBull0412ModeCtrlUnit_GET_ATK(m_blackBull0412Param);
        break;
    case MODE_BELOW_HALF:
        unit = new BlackBull0412ModeCtrlUnit_BELOW_HALF(m_blackBull0412Param);
        break;
    case MODE_DEATH:
        unit = new BlackBull0412ModeCtrlUnit_DEATH(m_blackBull0412Param);
        break;
    case MODE_ATK_BREATH:
        unit = new BlackBull0412ModeCtrlUnit_ATK_BREATH(m_blackBull0412Param);
        break;
    case MODE_ATK_WAVERING:
        unit = new BlackBull0412ModeCtrlUnit_ATK_WAVERING(m_blackBull0412Param);
        break;
    case MODE_ATK_CLOSERANGE:
        unit = new BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE(m_blackBull0412Param);
        break;
    case MODE_ATK_CHARGE:
        unit = new BlackBull0412ModeCtrlUnit_ATK_CHARGE(m_blackBull0412Param);
        break;
    case MODE_START:
        unit = new BlackBull0412ModeCtrlUnit_START(m_blackBull0412Param);
        break;
    }
    return unit;
}

BlackBull0412ModeCtrlUnit::~BlackBull0412ModeCtrlUnit() {}

bool BlackBull0412ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
