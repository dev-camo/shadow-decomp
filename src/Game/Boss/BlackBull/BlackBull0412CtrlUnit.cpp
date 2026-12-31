/* Control units of the BLACK_BULL_0412 boss (class names from RTTI):
 * BlackBull0412CtrlUnit_MoveMotion and BlackBull0412CtrlUnit_FixLookCharCamera. File name
 * inferred from the classes. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Boss/BlackBull/BlackBull0412CtrlUnit.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Math/Random.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include <cmath>

BlackBull0412CtrlUnit_MoveMotion::BlackBull0412CtrlUnit_MoveMotion(BlackBull0412VarParam *param)
    : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

BlackBull0412CtrlUnit_MoveMotion::~BlackBull0412CtrlUnit_MoveMotion() {}

bool BlackBull0412CtrlUnit_MoveMotion::Update(float arg) {
    if (m_blackBull0412Param->m_moveStopped != 0 || m_blackBull0412Param->m_turnStopped != 0) {
        return false;
    }

    u32 targetMotion = 0;
    u32 current = stMtnGetMotionId(m_blackBull0412Param->m_motion, 0);

    float absAngle = std::fabs(m_blackBull0412Param->m_remainingTurn);
    if (absAngle * (180.0f / g_pi) > m_blackBull0412Param->m_params.turnMotionAngle) {
        if (m_blackBull0412Param->m_remainingTurn <
            -m_blackBull0412Param->m_params.turnHardAngle * (g_pi / 180.0f)) {
            targetMotion = BlackBull0412Motion::BKBOSS2C_TURNR;
        } else if (m_blackBull0412Param->m_remainingTurn >
                   m_blackBull0412Param->m_params.turnHardAngle * (g_pi / 180.0f)) {
            targetMotion = BlackBull0412Motion::BKBOSS2C_TURN;
        } else if (current != static_cast<u16>(m_blackBull0412Param->m_motionIdBase +
                                               BlackBull0412Motion::BKBOSS2C_HOVERA) &&
                   current != static_cast<u16>(m_blackBull0412Param->m_motionIdBase +
                                               BlackBull0412Motion::BKBOSS2C_HOVERB) &&
                   current != static_cast<u16>(m_blackBull0412Param->m_motionIdBase +
                                               BlackBull0412Motion::BKBOSS2C_HOVERC) &&
                   current != static_cast<u16>(m_blackBull0412Param->m_motionIdBase +
                                               BlackBull0412Motion::BKBOSS2C_FLY)) {
            targetMotion = BlackBull0412Motion::BKBOSS2C_FLY;
        }
    } else if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
               0) {
        int roll = static_cast<int>(6.0f * RandomFloat());
        switch (roll) {
        case 0:
            targetMotion = BlackBull0412Motion::BKBOSS2C_HOVERA;
            break;
        case 1:
            targetMotion = BlackBull0412Motion::BKBOSS2C_HOVERB;
            break;
        case 2:
            targetMotion = BlackBull0412Motion::BKBOSS2C_HOVERC;
            break;
        default:
            targetMotion = BlackBull0412Motion::BKBOSS2C_FLY;
            break;
        }
    }

    if (targetMotion != 0 &&
        current != static_cast<u16>(m_blackBull0412Param->m_motionIdBase + targetMotion)) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase + targetMotion);
        if (targetMotion == BlackBull0412Motion::BKBOSS2C_HOVERA ||
            IsMotionPlaying(m_blackBull0412Param->m_motion,
                            m_blackBull0412Param->m_motionIdBase +
                                BlackBull0412Motion::BKBOSS2C_HOVERA)) {
            stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 10.0f);
        } else {
            stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 40.0f);
        }
    }

    return false;
}

BlackBull0412CtrlUnit_FixLookCharCamera::BlackBull0412CtrlUnit_FixLookCharCamera(
    BlackBull0412VarParam *param)
    : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param),
      m_cameraState(CAMERA_STATE_RESET) {}

bool BlackBull0412CtrlUnit_FixLookCharCamera::UpdateCondition() {
    if (m_blackBull0412Param->m_targetDistance <
            m_blackBull0412Param->m_params.closeRangeDistance &&
        m_blackBull0412Param->m_playerPosition.y < -30.0f) {
        m_cameraState = CAMERA_STATE_RESET;
        return false;
    }

    switch (m_cameraState) {
    case CAMERA_STATE_RESET:
        if (m_blackBull0412Param->m_playerPosition.y < -30.0f) {
            m_behindOffset = 80.0f;
            m_headOffset = 20.0f;
            m_offset = g_zeroVector;
            m_offset.y = -150.0f;
            m_cameraState = CAMERA_STATE_LOW_PLAYER;
        } else {
            m_behindOffset = 60.0f;
            m_headOffset = 16.0f;
            m_offset = g_zeroVector;
            m_cameraState = CAMERA_STATE_HIGH_PLAYER;
        }
        break;
    case CAMERA_STATE_HIGH_PLAYER:
        if (m_blackBull0412Param->m_playerPosition.y < -30.0f) {
            m_cameraState = CAMERA_STATE_RESET;
            return false;
        }
        break;
    case CAMERA_STATE_LOW_PLAYER:
        if (m_blackBull0412Param->m_playerPosition.y >= -30.0f) {
            m_cameraState = CAMERA_STATE_RESET;
            return false;
        }
        break;
    }

    return true;
}

BlackBull0412CtrlUnit_FixLookCharCamera::~BlackBull0412CtrlUnit_FixLookCharCamera() {}

bool BlackBull0412CtrlUnit_FixLookCharCamera::Update(float arg) {
    return BossCtrlUnit_FixLookCharCamera::Update(arg);
}
