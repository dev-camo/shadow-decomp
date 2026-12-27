/* Control units of the BLACK_BULL_0210 boss (class names from RTTI):
 * BlackBull0210CtrlUnit_MoveMotion and BlackBull0210CtrlUnit_FixLookCharCamera. File name
 * inferred from the classes. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/BlackBull0210CtrlUnit.h"
#include "Game/NpcManage.h"
#include "Game/Random.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"
#include <cmath>

BlackBull0210CtrlUnit_MoveMotion::BlackBull0210CtrlUnit_MoveMotion(BlackBull0210VarParam *param)
    : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
    m_phase = 2;
}

BlackBull0210CtrlUnit_MoveMotion::~BlackBull0210CtrlUnit_MoveMotion() {}

bool BlackBull0210CtrlUnit_MoveMotion::Update(float arg) {
    NpcManager *manager = NpcManager::Instance();
    manager->m_canAttack = false;

    if (m_blackBull0210Param->m_moveStopped != 0 || m_blackBull0210Param->m_turnStopped != 0) {
        return false;
    }

    u32 targetOffset = 0;
    u32 current = stMtnGetMotionId(m_blackBull0210Param->field_0x3C, 0);

    float absAngle = std::fabs(m_blackBull0210Param->m_remainingTurn);
    if (absAngle * (180.0f / g_pi) > m_blackBull0210Param->m_params.turnMotionAngle) {
        if (m_blackBull0210Param->m_remainingTurn <
            -m_blackBull0210Param->m_params.turnHardAngle * (g_pi / 180.0f)) {
            targetOffset = 12;
        } else if (m_blackBull0210Param->m_remainingTurn >
                   m_blackBull0210Param->m_params.turnHardAngle * (g_pi / 180.0f)) {
            targetOffset = 11;
        } else if (current != static_cast<u16>(m_blackBull0210Param->field_0x44 + 7) &&
                   current != static_cast<u16>(m_blackBull0210Param->field_0x44 + 8) &&
                   current != static_cast<u16>(m_blackBull0210Param->field_0x44 + 9) &&
                   current != static_cast<u16>(m_blackBull0210Param->field_0x44 + 5)) {
            targetOffset = 5;
        }
    } else if (stMtnControlWorkFlag(m_blackBull0210Param->field_0x3C, 0, 3,
                                    ST_MTN_FLAG_CTRL_READ) != 0) {
        int roll = static_cast<int>(6.0f * RandomFloat());
        switch (roll) {
        case 0:
            targetOffset = 7;
            break;
        case 1:
            targetOffset = 8;
            break;
        case 2:
            targetOffset = 9;
            break;
        default:
            targetOffset = 5;
            break;
        }
    }

    if (targetOffset != 0 &&
        current != static_cast<u16>(m_blackBull0210Param->field_0x44 + targetOffset)) {
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + targetOffset);
        if (targetOffset == 7 || IsMotionPlaying(m_blackBull0210Param->field_0x3C,
                                                 m_blackBull0210Param->field_0x44 + 7)) {
            stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 10.0f);
        } else {
            stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 40.0f);
        }
    }

    return false;
}

BlackBull0210CtrlUnit_FixLookCharCamera::BlackBull0210CtrlUnit_FixLookCharCamera(
    BlackBull0210VarParam *param)
    : BossCtrlUnit(param), BlackBull0210CtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param) {
    m_behindOffset = 60.0f;
    m_headOffset = 20.0f;
    m_offset = g_zeroVector;
}

bool BlackBull0210CtrlUnit_FixLookCharCamera::UpdateCondition() {
    if (m_blackBull0210Param->m_targetDistance < m_blackBull0210Param->m_params.cameraMinDistance &&
        m_blackBull0210Param->m_playerPosition.y < m_blackBull0210Param->m_charInfo->m_position.y) {
        return false;
    }

    if (m_blackBull0210Param->m_targetDistance > m_blackBull0210Param->m_params.cameraMaxDistance) {
        return false;
    }

    return true;
}

BlackBull0210CtrlUnit_FixLookCharCamera::~BlackBull0210CtrlUnit_FixLookCharCamera() {}

bool BlackBull0210CtrlUnit_FixLookCharCamera::Update(float arg) {
    return BossCtrlUnit_FixLookCharCamera::Update(arg);
}
