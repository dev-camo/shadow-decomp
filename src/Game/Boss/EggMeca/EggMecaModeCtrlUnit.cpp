/* EggMecaModeCtrlUnit (class name from RTTI): the control unit of the Egg Mecha bosses that runs
 * their current mode through the mode units of EggMecaModeCtrlUnit.h. BossModeCtrlUnit::Update
 * passes CreateUnit BossVarParam::m_mode, which it fills from the mode requested in m_nextMode
 * (see BossVarParam). File name inferred from the class. The linker keeps this file's copies of
 * the mode units' inline methods and vtables. The methods below are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Boss/EggMeca/EggMecaModeCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/EggMeca/EggMeca.h"
#include "Game/Boss/EggMeca/EggMecaVarParam.h"

BossCtrlUnit *EggMecaModeCtrlUnit::CreateUnit(int mode) {
    BossCtrlUnit *unit = 0;
    switch (mode) {
    /* MODE_WAIT and 7 have no unit of their own beyond default: like MODE_NONE and any mode
     * outside 0-16 they create WAIT through default. */
    case MODE_NONE:
    case MODE_WAIT:
    case 7:
    default:
        unit = new EggMecaModeCtrlUnit_WAIT(m_eggMecaParam);
        break;
    case MODE_EDIT:
        unit = new EggMecaModeCtrlUnit_EDIT(m_eggMecaParam);
        break;
    case MODE_GET_COMBO:
        unit = new EggMecaModeCtrlUnit_GET_COMBO(m_eggMecaParam);
        break;
    case MODE_GET_ATK:
        unit = new EggMecaModeCtrlUnit_GET_ATK(m_eggMecaParam);
        break;
    case MODE_MOVE:
        unit = new EggMecaModeCtrlUnit_MOVE(m_eggMecaParam);
        break;
    case MODE_DASH:
        unit = new EggMecaModeCtrlUnit_DASH(m_eggMecaParam);
        break;
    case MODE_ATK_HAMMER:
        unit = new EggMecaModeCtrlUnit_ATK_HAMMER(m_eggMecaParam);
        break;
    case MODE_ATK_SHOOT:
        unit = new EggMecaModeCtrlUnit_ATK_SHOOT(m_eggMecaParam);
        break;
    case MODE_ATK_MOVE:
        unit = new EggMecaModeCtrlUnit_ATK_MOVE(m_eggMecaParam);
        break;
    case MODE_ATK_BOMB:
        unit = new EggMecaModeCtrlUnit_ATK_BOMB(m_eggMecaParam);
        break;
    case MODE_ATK_LASER:
        unit = new EggMecaModeCtrlUnit_ATK_LASER(m_eggMecaParam);
        break;
    case MODE_ATK_JUMP:
        unit = new EggMecaModeCtrlUnit_ATK_JUMP(m_eggMecaParam);
        break;
    case MODE_START:
        unit = new EggMecaModeCtrlUnit_START(m_eggMecaParam);
        break;
    case MODE_BELOW_HALF:
        unit = new EggMecaModeCtrlUnit_BELOW_HALF(m_eggMecaParam);
        break;
    case MODE_DEATH:
        unit = new EggMecaModeCtrlUnit_DEATH(m_eggMecaParam);
        break;
    }
    return unit;
}

EggMecaModeCtrlUnit::~EggMecaModeCtrlUnit() {}

bool EggMecaModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
