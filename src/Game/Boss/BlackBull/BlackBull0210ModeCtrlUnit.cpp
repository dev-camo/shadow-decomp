/* BlackBull0210ModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_BULL_0210
 * boss, which creates a unit for each mode (BlackBull0210ModeCtrlUnit_WAIT to _MOVETEST, see
 * BlackBull0210ModeCtrlUnit.h). The linker keeps this file's copies of the units' inline methods
 * and vtables. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BlackBull/BlackBull0210ModeCtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBull0210CtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"

const Vector3 g_blackBull0210Waypoints[8] = {
    Vector3(0.0f, 0.0f, 680.0f),    Vector3(680.0f, 0.0f, 680.0f),  Vector3(680.0f, 0.0f, 0.0f),
    Vector3(680.0f, 0.0f, -680.0f), Vector3(0.0f, 0.0f, -680.0f),   Vector3(-680.0f, 0.0f, -680.0f),
    Vector3(-680.0f, 0.0f, 0.0f),   Vector3(-680.0f, 0.0f, 680.0f),
};

/* Modes 1, 3 to 11 and 13 to 15 select a unit; any other value, including MODE_NONE, MODE_WAIT
 * and MODE_ATK_CHARGE, gives WAIT. */
BossCtrlUnit *BlackBull0210ModeCtrlUnit::CreateUnit(int mode) {
    BossCtrlUnit *unit = 0;
    switch (mode) {
    default:
        unit = new BlackBull0210ModeCtrlUnit_WAIT(m_blackBull0210Param);
        break;
    case MODE_EDIT:
        unit = new BlackBull0210ModeCtrlUnit_EDIT(m_blackBull0210Param);
        break;
    case MODE_CHASE:
        unit = new BlackBull0210ModeCtrlUnit_CHASE(m_blackBull0210Param);
        break;
    case MODE_ESCAPE:
        unit = new BlackBull0210ModeCtrlUnit_ESCAPE(m_blackBull0210Param);
        break;
    case MODE_DIZZY:
        unit = new BlackBull0210ModeCtrlUnit_DIZZY(m_blackBull0210Param);
        break;
    case MODE_GET_COMBO:
        unit = new BlackBull0210ModeCtrlUnit_GET_COMBO(m_blackBull0210Param);
        break;
    case MODE_GET_ATK:
        unit = new BlackBull0210ModeCtrlUnit_GET_ATK(m_blackBull0210Param);
        break;
    case MODE_BELOW_HALF:
        unit = new BlackBull0210ModeCtrlUnit_BELOW_HALF(m_blackBull0210Param);
        break;
    case MODE_DEATH:
        unit = new BlackBull0210ModeCtrlUnit_DEATH(m_blackBull0210Param);
        break;
    case MODE_ATK_BREATH:
        unit = new BlackBull0210ModeCtrlUnit_ATK_BREATH(m_blackBull0210Param);
        break;
    case MODE_ATK_WAVERING:
        unit = new BlackBull0210ModeCtrlUnit_ATK_WAVERING(m_blackBull0210Param);
        break;
    case MODE_ATK_CLOSERANGE:
        unit = new BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE(m_blackBull0210Param);
        break;
    case MODE_START:
        unit = new BlackBull0210ModeCtrlUnit_START(m_blackBull0210Param);
        break;
    case MODE_MOVETEST:
        unit = new BlackBull0210ModeCtrlUnit_MOVETEST(m_blackBull0210Param);
        break;
    }
    return unit;
}

BlackBull0210ModeCtrlUnit::~BlackBull0210ModeCtrlUnit() {}

bool BlackBull0210ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
