/* Control units of the BLACK_BULL_0210 boss (class names from RTTI):
 * BlackBull0210CtrlUnit_MoveMotion and BlackBull0210CtrlUnit_FixLookCharCamera. File name
 * inferred from the classes. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/BlackBull/BlackBull0210CtrlUnit.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Math/Random.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include <cmath>

BlackBull0210CtrlUnit_MoveMotion::BlackBull0210CtrlUnit_MoveMotion(BlackBull0210VarParam *param)
    : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

BlackBull0210CtrlUnit_MoveMotion::~BlackBull0210CtrlUnit_MoveMotion() {}

bool BlackBull0210CtrlUnit_MoveMotion::Update(float arg) {
    NpcManager *manager = NpcManager::Instance();
    manager->m_canAttack = false;

    if (m_blackBull0210Param->m_moveStopped != 0 || m_blackBull0210Param->m_turnStopped != 0) {
        return false;
    }

    u32 targetMotion = 0;
    u32 current = stMtnGetMotionId(m_blackBull0210Param->m_motion, 0);

    float absAngle = std::fabs(m_blackBull0210Param->m_remainingTurn);
    if (absAngle * (180.0f / g_pi) > m_blackBull0210Param->m_params.turnMotionAngle) {
        if (m_blackBull0210Param->m_remainingTurn <
            -m_blackBull0210Param->m_params.turnHardAngle * (g_pi / 180.0f)) {
            targetMotion = BlackBull0210Motion::BKBOSS2C_TURNR;
        } else if (m_blackBull0210Param->m_remainingTurn >
                   m_blackBull0210Param->m_params.turnHardAngle * (g_pi / 180.0f)) {
            targetMotion = BlackBull0210Motion::BKBOSS2C_TURN;
        } else if (current != static_cast<u16>(m_blackBull0210Param->m_motionIdBase +
                                               BlackBull0210Motion::BKBOSS2C_HOVERA) &&
                   current != static_cast<u16>(m_blackBull0210Param->m_motionIdBase +
                                               BlackBull0210Motion::BKBOSS2C_HOVERB) &&
                   current != static_cast<u16>(m_blackBull0210Param->m_motionIdBase +
                                               BlackBull0210Motion::BKBOSS2C_HOVERC) &&
                   current != static_cast<u16>(m_blackBull0210Param->m_motionIdBase +
                                               BlackBull0210Motion::BKBOSS2C_FLY)) {
            targetMotion = BlackBull0210Motion::BKBOSS2C_FLY;
        }
    } else if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
               0) {
        int roll = static_cast<int>(6.0f * RandomFloat());
        switch (roll) {
        case 0:
            targetMotion = BlackBull0210Motion::BKBOSS2C_HOVERA;
            break;
        case 1:
            targetMotion = BlackBull0210Motion::BKBOSS2C_HOVERB;
            break;
        case 2:
            targetMotion = BlackBull0210Motion::BKBOSS2C_HOVERC;
            break;
        default:
            targetMotion = BlackBull0210Motion::BKBOSS2C_FLY;
            break;
        }
    }

    if (targetMotion != 0 &&
        current != static_cast<u16>(m_blackBull0210Param->m_motionIdBase + targetMotion)) {
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase + targetMotion);
        if (targetMotion == BlackBull0210Motion::BKBOSS2C_HOVERA ||
            IsMotionPlaying(m_blackBull0210Param->m_motion,
                            m_blackBull0210Param->m_motionIdBase +
                                BlackBull0210Motion::BKBOSS2C_HOVERA)) {
            stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 10.0f);
        } else {
            stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 40.0f);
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
