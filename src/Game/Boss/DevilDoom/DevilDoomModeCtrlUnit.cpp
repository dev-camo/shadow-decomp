/* DevilDoomModeCtrlUnit (class name from RTTI): the mode control unit of the DEVIL_DOOM boss, and
 * the units it creates for each mode, DevilDoomModeCtrlUnit_WAIT to _DEATH (see
 * DevilDoomModeCtrlUnit.h). File name inferred from the classes. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/DevilDoom/DevilDoomModeCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/Boss/DevilDoom/DevilDoomCtrlUnit.h"
#include "Game/Boss/DevilDoom/DevilDoomVarParam.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionMatrix.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Math/Random.h"
#include "Game/Common/MessageManager.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

DevilDoomModeCtrlUnit_DEATH::~DevilDoomModeCtrlUnit_DEATH() {}

bool DevilDoomModeCtrlUnit_DEATH::Update(float arg) {
    u16 motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_END1;
    u16 current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
    if (current == motionId) {
        if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                     m_devilDoomParam->m_motionIdBase +
                                         DevilDoomMotion::DEVILDOOM_END2);
            if (m_devilDoomParam->m_eyeOpen[1]) {
                stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                     ST_MTN_FLAG_CTRL_SET);
            }
        }
    } else {
        motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_END2;
        current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
        if (current == motionId) {
            if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
                stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                         m_devilDoomParam->m_motionIdBase +
                                             DevilDoomMotion::DEVILDOOM_END3);
                if (m_devilDoomParam->m_eyeOpen[1]) {
                    stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                         ST_MTN_FLAG_CTRL_SET);
                }
            }
        } else {
            motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_END3;
            current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
            if (current == motionId && !m_goalRequested) {
                MotionRange range;
                stMtnGetRange(m_devilDoomParam->m_motion, 0, &range);
                if (range.currentFrame > range.endFrame - 60.0f) {
                    StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
                    m_goalRequested = 1;
                }
            }
        }
    }
    return false;
}

DevilDoomModeCtrlUnit_BELOW_HALF::~DevilDoomModeCtrlUnit_BELOW_HALF() {
    m_devilDoomParam->m_damageDisabled = 0;
    m_devilDoomParam->m_eyeTrackEnabled = 1;
    m_devilDoomParam->m_neckTrackEnabled = 1;
    m_devilDoomParam->m_battleActive = 1;
    /* Sets m_motionMirrored to m_eyeOpen[0] != 0; the original tests both cases before storing, so
     * the form is kept. */
    if (m_devilDoomParam->m_eyeOpen[0] && !m_devilDoomParam->m_motionMirrored) {
        m_devilDoomParam->m_motionMirrored = true;
    } else if (!m_devilDoomParam->m_eyeOpen[0] && m_devilDoomParam->m_motionMirrored) {
        m_devilDoomParam->m_motionMirrored = false;
    }
}

bool DevilDoomModeCtrlUnit_BELOW_HALF::Update(float arg) {
    if (m_devilDoomParam->m_motionAttribute) {
        switch (m_eventStep) {
        case 0:
            m_devilDoomParam->m_wingsEnabled = 0;
            m_devilDoomParam->m_eyeOpen[m_openEye] = 0;
            break;
        case 1:
            m_devilDoomParam->m_wingsEnabled = 1;
            m_devilDoomParam->m_eyeOpen[1 - m_openEye] = 1;
            m_devilDoomParam->m_eyeMirrored = !m_devilDoomParam->m_eyeMirrored;
            break;
        }
        m_eventStep++;
        m_devilDoomParam->m_motionAttribute = 0;
    }
    if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    }
    return false;
}

DevilDoomModeCtrlUnit_START::~DevilDoomModeCtrlUnit_START() {
    m_devilDoomParam->m_damageDisabled = 0;
    m_devilDoomParam->m_battleActive = 1;
    m_devilDoomParam->m_wingsEnabled = 1;
    for (int i = 0; i < 3; i++) {
        m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_BitGroupControl(m_devilDoomParam, i));
    }
}

bool DevilDoomModeCtrlUnit_START::Update(float arg) {
    if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    }
    return false;
}

DevilDoomModeCtrlUnit_ATK_BIT3::~DevilDoomModeCtrlUnit_ATK_BIT3() {}

bool DevilDoomModeCtrlUnit_ATK_BIT3::Update(float arg) {
    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    return false;
}

DevilDoomModeCtrlUnit_ATK_BIT2::~DevilDoomModeCtrlUnit_ATK_BIT2() {}

bool DevilDoomModeCtrlUnit_ATK_BIT2::Update(float arg) {
    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    return false;
}

DevilDoomModeCtrlUnit_ATK_BIT1::~DevilDoomModeCtrlUnit_ATK_BIT1() {}

bool DevilDoomModeCtrlUnit_ATK_BIT1::Update(float arg) {
    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    return false;
}

DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW::~DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW() {
    if (m_throwDelay > 0.0f) {
        m_devilDoomParam->m_psychoThrowTimer = m_throwDelay;
    }
}

bool DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW::Update(float arg) {
    if (m_devilDoomParam->m_motionAttribute) {
        m_devilDoomParam->m_psychoThrowRequest = 1;
        m_devilDoomParam->m_motionAttribute = 0;
    }
    if (m_devilDoomParam->m_psychoTimer > 0.0f && m_devilDoomParam->m_psychoHasThrowable &&
        m_throwDelay < 0.0f) {
        MotionRange range;
        stMtnGetRange(m_devilDoomParam->m_motion, 0, &range);
        if (range.currentFrame > range.endFrame + 60.0f * m_throwDelay) {
            m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_PSYCHO_THROW;
            return false;
        }
    }
    if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    }
    return false;
}

DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE::~DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE() {}

bool DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE::Update(float arg) {
    u16 motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYPSYCHO0;
    u16 current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
    if (current == motionId) {
        if (m_devilDoomParam->m_motionAttribute) {
            m_devilDoomParam->AddCtrlUnit(
                new DevilDoomCtrlUnit_PsychoObjectControl(m_devilDoomParam));
            m_devilDoomParam->m_motionAttribute = 0;
            MessageManager::Instance()->EntryMessage(426, 0, 0, 0);
            Vibration::StartTimed(8, 3.0f, Vibration::PAD_ALL);
        }
        if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                     m_devilDoomParam->m_motionIdBase +
                                         DevilDoomMotion::DEVILDOOM_BODYPSYCHO1);
            if (m_devilDoomParam->m_motionMirrored) {
                stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                     ST_MTN_FLAG_CTRL_SET);
            }
            m_timer = 0.0f;
        }
    } else {
        motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYPSYCHO1;
        current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
        if (current == motionId) {
            m_timer += arg;
            if (m_timer > m_devilDoomParam->m_params.psychoPrepareTime) {
                m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_PSYCHO_THROW;
            }
        } else {
            motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYPSYCHO2;
            current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
            if (current == motionId) {
                if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                    0) {
                    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_PSYCHO_THROW;
                }
            }
        }
    }
    return false;
}

DevilDoomModeCtrlUnit_ATK_FIRE::~DevilDoomModeCtrlUnit_ATK_FIRE() {
    m_devilDoomParam->m_damageDisabled = 0;
    m_devilDoomParam->m_neckTrackEnabled = 1;
    m_devilDoomParam->m_fireBreathTimer = m_devilDoomParam->m_params.fireBreathCooldown;
}

bool DevilDoomModeCtrlUnit_ATK_FIRE::Update(float arg) {
    u16 motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYFIRE0;
    u16 current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
    if (current == motionId) {
        if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                     m_devilDoomParam->m_motionIdBase +
                                         DevilDoomMotion::DEVILDOOM_BODYFIRE1);
            if (m_devilDoomParam->m_motionMirrored) {
                stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                     ST_MTN_FLAG_CTRL_SET);
            }
            m_timer = 0.0f;
            m_devilDoomParam->m_turnStopped = 1;

            /* The breath unit gets the translation of node 1018 (when m_motionMirrored is set) or
             * 1028 with y = 0, moved 30 units along the horizontal direction from the character's
             * position to it, and that direction scaled by m_params.fireBreathSpeed
             * (Vector3::Normalize makes it the zero vector when it is too short to normalise). */
            MotionTransform *transform;
            if (m_devilDoomParam->m_motionMirrored) {
                transform = stMtnGetNodeTransform(m_devilDoomParam->m_motion, 1018);
            } else {
                transform = stMtnGetNodeTransform(m_devilDoomParam->m_motion, 1028);
            }
            Vector3 translation;
            MotionMatrixGetTranslation(&translation, &transform->matrix);
            Vector3 position;
            MotionVectorToVector3(&position, &translation);
            position.y = 0.0f;
            Vector3 direction = position - m_devilDoomParam->m_charInfo->m_position;
            direction.y = 0.0f;
            direction.Normalize();
            position += direction * 30.0f;
            direction *= m_devilDoomParam->m_params.fireBreathSpeed;
            m_devilDoomParam->AddCtrlUnit(
                new DevilDoomCtrlUnit_FireBreath(m_devilDoomParam, &position, &direction));
        }
    } else {
        motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYFIRE1;
        current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
        if (current == motionId) {
            m_timer += arg;
            if (m_timer > 800.0f / m_devilDoomParam->m_params.fireBreathSpeed) {
                stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                         m_devilDoomParam->m_motionIdBase +
                                             DevilDoomMotion::DEVILDOOM_BODYFIRE2);
                stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
                if (m_devilDoomParam->m_motionMirrored) {
                    stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                         ST_MTN_FLAG_CTRL_SET);
                }
            }
        } else {
            motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYFIRE2;
            current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
            if (current == motionId) {
                if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                    0) {
                    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
                }
            }
        }
    }
    return false;
}

DevilDoomModeCtrlUnit_CHAOS_CONTROL::~DevilDoomModeCtrlUnit_CHAOS_CONTROL() {
    m_devilDoomParam->m_damageDisabled = 0;
    m_devilDoomParam->m_fadeOut = 0;
    m_devilDoomParam->m_wingsEnabled = 1;
    MessageManager::Instance()->EntryMessage(430, 0, 0, 0);
}

bool DevilDoomModeCtrlUnit_CHAOS_CONTROL::Update(float arg) {
    float previousTimer = m_timer;
    m_timer += arg;
    if (m_timer > m_devilDoomParam->m_params.chaosControlDelay) {
        /* When m_targetPosition with y = 0 is longer than 0.0001, the character's position becomes
         * that vector scaled to length m_params.chaosControlRadius, negated when m_targetDistance
         * is below m_params.chaosControlRadius. */
        Vector3 position(m_devilDoomParam->m_targetPosition);
        position.y = 0.0f;
        if (position.Length() > 0.0001) {
            position = position.Normalized() * m_devilDoomParam->m_params.chaosControlRadius;
            if (m_devilDoomParam->m_targetDistance <
                m_devilDoomParam->m_params.chaosControlRadius) {
                position = -position;
            }
            m_devilDoomParam->m_charInfo->m_position = position;
        }

        Vector3 offset =
            m_devilDoomParam->m_targetPosition - m_devilDoomParam->m_charInfo->m_position;
        m_devilDoomParam->m_targetAngle = std::atan2(-offset.x, -offset.z);
        m_devilDoomParam->m_facingYaw = m_devilDoomParam->m_targetAngle;
        if (m_devilDoomParam->m_motionMirrored) {
            m_devilDoomParam->m_charInfo->m_rotation.y =
                m_devilDoomParam->m_facingYaw - 0.5f * g_pi;
        } else {
            m_devilDoomParam->m_charInfo->m_rotation.y =
                m_devilDoomParam->m_facingYaw + 0.5f * g_pi;
        }
        m_devilDoomParam->m_targetYawDelta = 0.0f;
        offset.y = 0.0f;
        m_devilDoomParam->m_targetDistance = offset.Length();
        if (m_warpForPsycho) {
            m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_PSYCHO_PREPARE;
        } else {
            m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
        }
        if (previousTimer <= m_devilDoomParam->m_params.chaosControlDelay) {
            AudioManager::Instance()->Play(SE_ZH053_BDMOVE2, 0, 0);
        }
    }
    return false;
}

DevilDoomModeCtrlUnit_INVERSE::~DevilDoomModeCtrlUnit_INVERSE() {}

bool DevilDoomModeCtrlUnit_INVERSE::Update(float arg) {
    if (m_devilDoomParam->m_motionAttribute != 0) {
        /* Toggles m_motionMirrored, adds pi to m_facingYaw and sets m_targetYawDelta to
         * m_targetAngle - m_facingYaw; while the absolute value of either angle is greater than pi,
         * it adds -2 pi to it when it is greater than 0, otherwise 2 pi. */
        m_devilDoomParam->m_motionMirrored = !m_devilDoomParam->m_motionMirrored;
        m_devilDoomParam->m_facingYaw += g_pi;
        while (std::fabs(m_devilDoomParam->m_facingYaw) > g_pi) {
            m_devilDoomParam->m_facingYaw +=
                m_devilDoomParam->m_facingYaw > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        m_devilDoomParam->m_targetYawDelta =
            m_devilDoomParam->m_targetAngle - m_devilDoomParam->m_facingYaw;
        while (std::fabs(m_devilDoomParam->m_targetYawDelta) > g_pi) {
            m_devilDoomParam->m_targetYawDelta +=
                m_devilDoomParam->m_targetYawDelta > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        m_devilDoomParam->m_motionAttribute = 0;
    }
    if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    }
    return false;
}

DevilDoomModeCtrlUnit_GET_ATK::~DevilDoomModeCtrlUnit_GET_ATK() {
    m_devilDoomParam->m_damageDisabled = 0;
    m_devilDoomParam->m_eyeTrackEnabled = 1;
    m_devilDoomParam->m_neckTrackEnabled = 1;
    /* The original tests each of the next two bytes and stores only when the store changes it;
     * the form is kept. */
    if (!m_devilDoomParam->m_battleActive) {
        m_devilDoomParam->m_battleActive = 1;
    }
    if (m_devilDoomParam->m_eyeOpen[m_openEye]) {
        m_devilDoomParam->m_eyeOpen[m_openEye] = 0;
    }
    if (!m_devilDoomParam->m_eyeOpen[1 - m_openEye]) {
        m_devilDoomParam->m_eyeOpen[1 - m_openEye] = 1;
        m_devilDoomParam->m_eyeMirrored = !m_devilDoomParam->m_eyeMirrored;
        m_devilDoomParam->m_wingsEnabled = 1;
    }
    /* Sets m_motionMirrored to m_eyeOpen[0] != 0; the original tests both cases before storing, so
     * the form is kept. */
    if (m_devilDoomParam->m_eyeOpen[0] && !m_devilDoomParam->m_motionMirrored) {
        m_devilDoomParam->m_motionMirrored = true;
    } else if (!m_devilDoomParam->m_eyeOpen[0] && m_devilDoomParam->m_motionMirrored) {
        m_devilDoomParam->m_motionMirrored = false;
    }
}

bool DevilDoomModeCtrlUnit_GET_ATK::Update(float arg) {
    if (m_devilDoomParam->m_motionAttribute) {
        switch (m_eventStep) {
        case 0:
            m_devilDoomParam->m_wingsEnabled = 0;
            m_devilDoomParam->m_eyeOpen[m_openEye] = 0;
            break;
        case 1:
            m_devilDoomParam->m_wingsEnabled = 1;
            m_devilDoomParam->m_eyeOpen[1 - m_openEye] = 1;
            m_devilDoomParam->m_eyeMirrored = !m_devilDoomParam->m_eyeMirrored;
            break;
        }
        m_eventStep++;
        m_devilDoomParam->m_motionAttribute = 0;
    }
    if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
    }
    return false;
}

DevilDoomModeCtrlUnit_EDIT::~DevilDoomModeCtrlUnit_EDIT() {}

bool DevilDoomModeCtrlUnit_EDIT::Update(float arg) {
    return false;
}

DevilDoomModeCtrlUnit_WAIT::~DevilDoomModeCtrlUnit_WAIT() {}

bool DevilDoomModeCtrlUnit_WAIT::Update(float arg) {
    /* The ATK_FIRE test is written out in both cases below: an inline function holding it stays an
     * out-of-line call (it calls std::fabs, which is inline as well), and the original makes no
     * call there. */
    float limit = m_devilDoomParam->m_params.inverseAngle * (g_pi / 180.0f);
    if (std::fabs(m_devilDoomParam->m_targetYawDelta) > limit) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_INVERSE;
        return false;
    }

    switch (m_devilDoomParam->m_attackPhase) {
    case DevilDoomVarParam::ATTACK_PHASE_PSYCHO:
        m_devilDoomParam->m_turnStopped = 0;
        if (!m_devilDoomParam->m_psychoHasThrowable) {
            m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_NONE;
        }
        if (m_devilDoomParam->m_psychoTimer < 0.0f) {
            m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_NONE;
        }
        if (m_devilDoomParam->m_psychoThrowTimer < 0.0f) {
            m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_PSYCHO_THROW;
        }
        break;
    case DevilDoomVarParam::ATTACK_PHASE_BIT:
        m_devilDoomParam->m_turnStopped = 1;
        if (m_devilDoomParam->m_fireBreathTimer < 0.0f &&
            std::fabs(m_devilDoomParam->m_targetYawDelta) <
                m_devilDoomParam->m_params.frontHalfAngle * (g_pi / 180.0f) &&
            m_devilDoomParam->m_targetDistance < m_devilDoomParam->m_params.fireBreathRange) {
            m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_FIRE;
            return false;
        }
        break;
    default:
        if (m_devilDoomParam->m_fireBreathTimer < 0.0f &&
            std::fabs(m_devilDoomParam->m_targetYawDelta) <
                m_devilDoomParam->m_params.frontHalfAngle * (g_pi / 180.0f) &&
            m_devilDoomParam->m_targetDistance < m_devilDoomParam->m_params.fireBreathRange) {
            m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_FIRE;
            return false;
        }

        m_devilDoomParam->m_psychoTimer = 0.0f;
        float ratio = m_devilDoomParam->m_hp / m_devilDoomParam->m_fullHp;
        switch (m_devilDoomParam->m_lastAttackType) {
        case DevilDoomVarParam::ATTACK_PHASE_PSYCHO:
            if (ratio > 0.75f) {
                m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_BIT1;
            } else if (ratio > 0.5f) {
                m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_BIT2;
            } else if (ratio > 0.25f) {
                switch (static_cast<int>(2.0f * RandomFloat())) {
                case 0:
                    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_BIT2;
                    break;
                case 1:
                    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_BIT3;
                    break;
                }
            } else {
                switch (static_cast<int>(3.0f * RandomFloat())) {
                case 0:
                    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_BIT1;
                    break;
                case 1:
                    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_BIT2;
                    break;
                case 2:
                    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_BIT3;
                    break;
                }
            }
            break;
        case DevilDoomVarParam::ATTACK_PHASE_BIT:
            if (!g_gameState.currentStage.IsTimeSlowed()) {
                m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_PSYCHO_PREPARE;
            }
            break;
        default:
            if (RandomFloat() < 0.5f) {
                m_devilDoomParam->m_lastAttackType = DevilDoomVarParam::ATTACK_PHASE_PSYCHO;
            } else {
                m_devilDoomParam->m_lastAttackType = DevilDoomVarParam::ATTACK_PHASE_BIT;
            }
            break;
        }
        break;
    }
    return false;
}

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
