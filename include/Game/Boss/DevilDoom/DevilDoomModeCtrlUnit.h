#ifndef GAME_BOSS_DEVILDOOM_DEVILDOOMMODECTRLUNIT_H
#define GAME_BOSS_DEVILDOOM_DEVILDOOMMODECTRLUNIT_H

#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/GameInfo/CsdOneShot.h"
#include "Game/Boss/DevilDoom/DevilDoomCtrlUnit.h"
#include "Game/Boss/DevilDoom/DevilDoomVarParam.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Common/MessageManager.h"
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Motion/MotionMatrix.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Math/Random.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <cmath>

/* The units that DevilDoomModeCtrlUnit (DevilDoomCtrlUnit.h) creates, one for each mode of the
 * DEVIL_DOOM boss (class names and bases from RTTI). The units request the next mode by storing a
 * DevilDoomModeCtrlUnit::Mode value in BossVarParam::m_nextMode, which BossModeCtrlUnit::Update
 * moves to m_mode and passes to CreateUnit (see BossVarParam; the word "mode" is inferred from the
 * class names). All methods of the mode units are inline: the copies the linker keeps are those of
 * DevilDoomModeCtrlUnit.cpp, which follow CreateUnit. Each unit uses the variables through
 * DevilDoomCtrlUnit::m_devilDoomParam; the parameter types are inferred from the boss task, which
 * passes its DevilDoomVarParam. The motions are numbered from the base id at
 * BossVarParam::m_motionIdBase: a unit passes that word plus a DevilDoomMotion::Id as a 16-bit
 * motion id. Where a unit compares stMtnGetMotionId's result with a motion id, both are locals and
 * the id is set before the call, as the original computes it there and compares the result with it
 * (a later motion request, when made, reads m_motionIdBase again). */

class DevilDoomModeCtrlUnit_WAIT : public DevilDoomCtrlUnit {
  public:
    /* Blends to DEVILDOOM_BODYFLY unless stMtnGetMotionId already reports it for player 0. */
    DevilDoomModeCtrlUnit_WAIT(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        u16 motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYFLY;
        u16 current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
        if (current != motionId) {
            stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                     m_devilDoomParam->m_motionIdBase +
                                         DevilDoomMotion::DEVILDOOM_BODYFLY);
            stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
            if (m_devilDoomParam->m_motionMirrored) {
                stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                     ST_MTN_FLAG_CTRL_SET);
            }
        }
    }

    virtual ~DevilDoomModeCtrlUnit_WAIT() {}

    virtual bool Update(float arg) {
        /* The ATK_FIRE test is written out in both cases below: an inline function holding it stays
         * an out-of-line call (it calls std::fabs, which is inline as well), and the original makes
         * no call there. */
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
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_WAIT, 0x1C);

class DevilDoomModeCtrlUnit_EDIT : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_EDIT(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                 m_devilDoomParam->m_motionIdBase +
                                     DevilDoomMotion::DEVILDOOM_BODYFLY);
        m_devilDoomParam->m_turnStopped = 1;
    }

    virtual ~DevilDoomModeCtrlUnit_EDIT() {}

    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_EDIT, 0x1C);

class DevilDoomModeCtrlUnit_GET_ATK : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_GET_ATK(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
        stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                 m_devilDoomParam->m_motionIdBase +
                                     DevilDoomMotion::DEVILDOOM_BODYHIT);
        if (m_devilDoomParam->m_eyeOpen[1]) {
            stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                 ST_MTN_FLAG_CTRL_SET);
        }
        m_devilDoomParam->m_damageDisabled = 1;
        m_devilDoomParam->m_turnStopped = 1;
        m_devilDoomParam->m_eyeTrackEnabled = 0;
        m_devilDoomParam->m_neckTrackEnabled = 0;
        if (!m_devilDoomParam->m_firstHitCameraPlayed) {
            m_devilDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
                m_devilDoomParam, DevilDoomFile::CAM_DEVILDOOM_HIT_CAMERA1_SNB, 0.0f, 0.0f));
            m_devilDoomParam->m_battleActive = 0;
            m_devilDoomParam->m_firstHitCameraPlayed = 1;
        }
        if (m_devilDoomParam->m_eyeOpen[0]) {
            m_openEye = 0;
        } else {
            m_openEye = 1;
        }
        m_eventStep = 0;
        m_devilDoomParam->m_motionAttribute = 0;
        m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_DoomsEye(
            m_devilDoomParam, m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DOOMSEYE_DDHIT));
    }

    virtual ~DevilDoomModeCtrlUnit_GET_ATK() {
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
        /* Sets m_motionMirrored to m_eyeOpen[0] != 0; the original tests both cases before storing,
         * so the form is kept. */
        if (m_devilDoomParam->m_eyeOpen[0] && !m_devilDoomParam->m_motionMirrored) {
            m_devilDoomParam->m_motionMirrored = true;
        } else if (!m_devilDoomParam->m_eyeOpen[0] && m_devilDoomParam->m_motionMirrored) {
            m_devilDoomParam->m_motionMirrored = false;
        }
    }

    virtual bool Update(float arg) {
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

    /* 0 when m_eyeOpen[0] was set at construction, otherwise 1. Update clears m_eyeOpen[m_openEye]
     * on the first update that finds m_motionAttribute set and sets m_eyeOpen[1 - m_openEye] on the
     * second; the destructor does either that is still needed (names and signedness inferred). */
    /* 0x0C */ s32 m_openEye;
    /* Counts the updates that find m_motionAttribute set (only the first two act). */
    /* 0x10 */ s32 m_eventStep;
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_GET_ATK, 0x24);

class DevilDoomModeCtrlUnit_INVERSE : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_INVERSE(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                 m_devilDoomParam->m_motionIdBase +
                                     DevilDoomMotion::DEVILDOOM_BODYCHANGE);
        stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
        if (m_devilDoomParam->m_motionMirrored) {
            stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                 ST_MTN_FLAG_CTRL_SET);
        }
        m_devilDoomParam->m_turnStopped = 1;
        m_devilDoomParam->m_motionAttribute = 0;
    }

    virtual ~DevilDoomModeCtrlUnit_INVERSE() {}

    virtual bool Update(float arg) {
        if (m_devilDoomParam->m_motionAttribute != 0) {
            /* Toggles m_motionMirrored, adds pi to m_facingYaw and sets m_targetYawDelta to
             * m_targetAngle - m_facingYaw; while the absolute value of either angle is greater than
             * pi, it adds -2 pi to it when it is greater than 0, otherwise 2 pi. */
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
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_INVERSE, 0x1C);

class DevilDoomModeCtrlUnit_CHAOS_CONTROL : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_CHAOS_CONTROL(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        m_timer = 0.0f;
        u16 motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYFLY;
        u16 current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
        if (current != motionId) {
            stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                     m_devilDoomParam->m_motionIdBase +
                                         DevilDoomMotion::DEVILDOOM_BODYFLY);
            stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
            if (m_devilDoomParam->m_motionMirrored) {
                stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                     ST_MTN_FLAG_CTRL_SET);
            }
        }
        m_devilDoomParam->m_damageDisabled = 1;
        m_devilDoomParam->m_turnStopped = 1;
        m_devilDoomParam->m_fadeOut = 1;
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_NONE;
        m_devilDoomParam->m_wingsEnabled = 0;
        if (m_devilDoomParam->m_warpForPsycho) {
            m_warpForPsycho = 1;
            m_devilDoomParam->m_warpForPsycho = 0;
        } else {
            m_warpForPsycho = 0;
        }
        MessageManager::Instance()->EntryMessage(429, 0, 0, 0);
        AudioManager::Instance()->Play(SE_ZH052_BDMOVE1, 0, 0);
        Vibration::Start(8, Vibration::PAD_ALL);
    }

    virtual ~DevilDoomModeCtrlUnit_CHAOS_CONTROL() {
        m_devilDoomParam->m_damageDisabled = 0;
        m_devilDoomParam->m_fadeOut = 0;
        m_devilDoomParam->m_wingsEnabled = 1;
        MessageManager::Instance()->EntryMessage(430, 0, 0, 0);
    }

    virtual bool Update(float arg) {
        float previousTimer = m_timer;
        m_timer += arg;
        if (m_timer > m_devilDoomParam->m_params.chaosControlDelay) {
            /* When m_targetPosition with y = 0 is longer than 0.0001, the character's position
             * becomes that vector scaled to length m_params.chaosControlRadius, negated when
             * m_targetDistance is below m_params.chaosControlRadius. */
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

    /* Update adds its argument to it and compares the sum with m_params.chaosControlDelay (names
     * inferred). */
    /* 0x0C */ float m_timer;
    /* Copied from m_devilDoomParam->m_warpForPsycho at construction (then cleared there). Once
     * m_timer exceeds m_params.chaosControlDelay, Update requests MODE_ATK_PSYCHO_PREPARE when
     * set, else MODE_WAIT. */
    /* 0x10 */ u8 m_warpForPsycho;
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_CHAOS_CONTROL, 0x24);

class DevilDoomModeCtrlUnit_ATK_FIRE : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_ATK_FIRE(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        m_timer = 0.0f;
        stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                 m_devilDoomParam->m_motionIdBase +
                                     DevilDoomMotion::DEVILDOOM_BODYFIRE0);
        stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
        if (m_devilDoomParam->m_motionMirrored) {
            stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                 ST_MTN_FLAG_CTRL_SET);
        }
        m_devilDoomParam->m_damageDisabled = 1;
        m_devilDoomParam->m_turnStopped = 0;
        m_devilDoomParam->m_neckTrackEnabled = 0;
        MessageManager::Instance()->EntryMessage(428, 0, 0, 0);
    }

    virtual ~DevilDoomModeCtrlUnit_ATK_FIRE() {
        m_devilDoomParam->m_damageDisabled = 0;
        m_devilDoomParam->m_neckTrackEnabled = 1;
        m_devilDoomParam->m_fireBreathTimer = m_devilDoomParam->m_params.fireBreathCooldown;
    }

    virtual bool Update(float arg) {
        u16 motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYFIRE0;
        u16 current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
        if (current == motionId) {
            if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
                stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                         m_devilDoomParam->m_motionIdBase +
                                             DevilDoomMotion::DEVILDOOM_BODYFIRE1);
                if (m_devilDoomParam->m_motionMirrored) {
                    stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                         ST_MTN_FLAG_CTRL_SET);
                }
                m_timer = 0.0f;
                m_devilDoomParam->m_turnStopped = 1;

                /* The breath unit gets the translation of node 1018 (when m_motionMirrored is set)
                 * or 1028 with y = 0, moved 30 units along the horizontal direction from the
                 * character's position to it, and that direction scaled by m_params.fireBreathSpeed
                 * (Vector3::Normalize makes it the zero vector when it is too short to
                 * normalise). */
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
                    stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS,
                                                -1, -1);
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
                    if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3,
                                             ST_MTN_FLAG_CTRL_READ) != 0) {
                        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
                    }
                }
            }
        }
        return false;
    }

    /* Update clears it when it switches from DEVILDOOM_BODYFIRE0 to DEVILDOOM_BODYFIRE1 and, while
     * that plays, adds its argument to it and compares the sum with 800 / m_params.fireBreathSpeed
     * (name inferred). */
    /* 0x0C */ float m_timer;
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_ATK_FIRE, 0x20);

class DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE : public DevilDoomCtrlUnit {
  public:
    /* When m_targetDistance is below m_params.psychoOrbitMaxRadius it only requests
     * MODE_CHAOS_CONTROL and sets m_warpForPsycho; otherwise it sets m_lastAttackType,
     * m_attackPhase and m_psychoTimer and blends to DEVILDOOM_BODYPSYCHO0. */
    DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        m_timer = 0.0f;
        if (m_devilDoomParam->m_targetDistance < m_devilDoomParam->m_params.psychoOrbitMaxRadius) {
            m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_CHAOS_CONTROL;
            m_devilDoomParam->m_warpForPsycho = 1;
            return;
        }
        m_devilDoomParam->m_lastAttackType = DevilDoomVarParam::ATTACK_PHASE_PSYCHO;
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_PSYCHO;
        m_devilDoomParam->m_psychoTimer = m_devilDoomParam->m_params.psychoDuration;
        stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                 m_devilDoomParam->m_motionIdBase +
                                     DevilDoomMotion::DEVILDOOM_BODYPSYCHO0);
        stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
        if (m_devilDoomParam->m_motionMirrored) {
            stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                 ST_MTN_FLAG_CTRL_SET);
        }
        m_devilDoomParam->m_turnStopped = 0;
        m_devilDoomParam->m_motionAttribute = 0;
    }

    virtual ~DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE() {}

    virtual bool Update(float arg) {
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
            if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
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
                motionId =
                    m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYPSYCHO2;
                current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
                if (current == motionId) {
                    if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3,
                                             ST_MTN_FLAG_CTRL_READ) != 0) {
                        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_ATK_PSYCHO_THROW;
                    }
                }
            }
        }
        return false;
    }

    /* Update clears it when it switches from DEVILDOOM_BODYPSYCHO0 to DEVILDOOM_BODYPSYCHO1 and,
     * while that plays, adds its argument to it and compares the sum with
     * m_params.psychoPrepareTime (name inferred). */
    /* 0x0C */ float m_timer;
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE, 0x20);

class DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW : public DevilDoomCtrlUnit {
  public:
    /* Blends to DEVILDOOM_BODYPSYTHROWR when m_secondThrowMotion is set and clears it, else to
     * DEVILDOOM_BODYPSYTHROWL and sets it. */
    DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        if (m_devilDoomParam->m_secondThrowMotion) {
            stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                     m_devilDoomParam->m_motionIdBase +
                                         DevilDoomMotion::DEVILDOOM_BODYPSYTHROWR);
            m_devilDoomParam->m_secondThrowMotion = 0;
        } else {
            stMtnRequestSingleMotion(m_devilDoomParam->m_motion,
                                     m_devilDoomParam->m_motionIdBase +
                                         DevilDoomMotion::DEVILDOOM_BODYPSYTHROWL);
            m_devilDoomParam->m_secondThrowMotion = 1;
        }
        stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
        if (m_devilDoomParam->m_motionMirrored) {
            stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                 ST_MTN_FLAG_CTRL_SET);
        }
        m_devilDoomParam->m_psychoSelectRequest = 1;
        m_devilDoomParam->m_motionAttribute = 0;
        m_throwDelay =
            m_devilDoomParam->m_params.psychoThrowDelayMin +
            m_devilDoomParam->m_healthRatio * (m_devilDoomParam->m_params.psychoThrowDelayMax -
                                               m_devilDoomParam->m_params.psychoThrowDelayMin);
    }

    virtual ~DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW() {
        if (m_throwDelay > 0.0f) {
            m_devilDoomParam->m_psychoThrowTimer = m_throwDelay;
        }
    }

    virtual bool Update(float arg) {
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

    /* Linearly interpolated from psychoThrowDelayMin to psychoThrowDelayMax by m_healthRatio at
     * construction; the destructor stores it in m_psychoThrowTimer when > 0, and Update restarts
     * early when < 0 (name inferred). */
    /* 0x0C */ float m_throwDelay;
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW, 0x20);

class DevilDoomModeCtrlUnit_ATK_BIT1 : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_ATK_BIT1(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        m_devilDoomParam->m_lastAttackType = DevilDoomVarParam::ATTACK_PHASE_BIT;
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_BIT;
        m_devilDoomParam->m_bitPattern = DevilDoomVarParam::BIT_PATTERN_1;
        m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_BitAttackControl(m_devilDoomParam));
        m_devilDoomParam->m_motionAttribute = 0;
    }

    virtual ~DevilDoomModeCtrlUnit_ATK_BIT1() {}

    virtual bool Update(float arg) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_ATK_BIT1, 0x1C);

class DevilDoomModeCtrlUnit_ATK_BIT2 : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_ATK_BIT2(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        m_devilDoomParam->m_lastAttackType = DevilDoomVarParam::ATTACK_PHASE_BIT;
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_BIT;
        m_devilDoomParam->m_bitPattern = DevilDoomVarParam::BIT_PATTERN_2;
        m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_BitAttackControl(m_devilDoomParam));
        m_devilDoomParam->m_motionAttribute = 0;
        MessageManager::Instance()->EntryMessage(427, 0, 0, 0);
    }

    virtual ~DevilDoomModeCtrlUnit_ATK_BIT2() {}

    virtual bool Update(float arg) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_ATK_BIT2, 0x1C);

class DevilDoomModeCtrlUnit_ATK_BIT3 : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_ATK_BIT3(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        m_devilDoomParam->m_lastAttackType = DevilDoomVarParam::ATTACK_PHASE_BIT;
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_BIT;
        m_devilDoomParam->m_bitPattern = DevilDoomVarParam::BIT_PATTERN_3;
        m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_BitAttackControl(m_devilDoomParam));
        m_devilDoomParam->m_motionAttribute = 0;
    }

    virtual ~DevilDoomModeCtrlUnit_ATK_BIT3() {}

    virtual bool Update(float arg) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_ATK_BIT3, 0x1C);

class DevilDoomModeCtrlUnit_START : public DevilDoomCtrlUnit {
  public:
    DevilDoomModeCtrlUnit_START(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        stMtnRequestSingleMotion(m_devilDoomParam->m_motion, m_devilDoomParam->m_motionIdBase +
                                                                 DevilDoomMotion::DEVILDOOM_START);
        if (m_devilDoomParam->m_motionMirrored) {
            stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                 ST_MTN_FLAG_CTRL_SET);
        }
        m_devilDoomParam->m_damageDisabled = 1;
        m_devilDoomParam->m_turnStopped = 1;
        m_devilDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_devilDoomParam, DevilDoomFile::CAM_DEVILDOOM_START_CAMERA1_SNB, 0.0f, 0.0f));
        m_devilDoomParam->m_battleActive = 0;
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_NONE;
        m_devilDoomParam->m_wingsEnabled = 0;
        MessageManager::Instance()->EntryMessage(420, 0, 0, 0);
        AudioManager::Instance()->Play(SE_ZH068_BDDAMAGE3, 0, 0);
        CreateCsdOneShot("CsdFiles/BChara_DevDoom", "bchara", "open");
    }

    virtual ~DevilDoomModeCtrlUnit_START() {
        m_devilDoomParam->m_damageDisabled = 0;
        m_devilDoomParam->m_battleActive = 1;
        m_devilDoomParam->m_wingsEnabled = 1;
        for (int i = 0; i < 3; i++) {
            m_devilDoomParam->AddCtrlUnit(
                new DevilDoomCtrlUnit_BitGroupControl(m_devilDoomParam, i));
        }
    }

    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_START, 0x1C);

class DevilDoomModeCtrlUnit_BELOW_HALF : public DevilDoomCtrlUnit {
  public:
    /* When m_eyeOpen[1] is set, the camera motion unit gets the character's position and its
     * rotation with pi added to y; otherwise it is created without them. */
    DevilDoomModeCtrlUnit_BELOW_HALF(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        /* passCharPose keeps the result of the m_eyeOpen[1] test for the camera motion: testing
         * m_eyeOpen[1] again there compiles to other code. */
        bool passCharPose = false;
        stMtnPrepareBlendWithTarget(m_devilDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_devilDoomParam->m_motion, 0, 30.0f);
        /* Matching workaround: passing the sum directly or using a mutable u16 puts
         * passCharPose in r30 and this in r31. The const ID restores the original order
         * in all 38 instructions. Revisit if the motion request interface changes. */
        const u16 motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_BODYHIT;
        stMtnRequestSingleMotion(m_devilDoomParam->m_motion, motionId);
        if (m_devilDoomParam->m_eyeOpen[1]) {
            stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                 ST_MTN_FLAG_CTRL_SET);
            passCharPose = true;
        }
        m_devilDoomParam->m_damageDisabled = 1;
        m_devilDoomParam->m_turnStopped = 1;
        m_devilDoomParam->m_eyeTrackEnabled = 0;
        m_devilDoomParam->m_neckTrackEnabled = 0;
        if (passCharPose) {
            Vector3 position(m_devilDoomParam->m_charInfo->m_position);
            Angle3 rotation(m_devilDoomParam->m_charInfo->m_rotation);
            rotation.y += g_pi;
            m_devilDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
                m_devilDoomParam, DevilDoomFile::CAM_DEVILDOOM_HIT_CAMERA1_SNB, 0.0f, 0.0f,
                &position, &rotation));
        } else {
            m_devilDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
                m_devilDoomParam, DevilDoomFile::CAM_DEVILDOOM_HIT_CAMERA1_SNB, 0.0f, 0.0f));
        }
        m_devilDoomParam->m_battleActive = 0;
        if (m_devilDoomParam->m_eyeOpen[0]) {
            m_openEye = 0;
        } else {
            m_openEye = 1;
        }
        m_eventStep = 0;
        m_devilDoomParam->m_motionAttribute = 0;
        m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_DoomsEye(
            m_devilDoomParam, m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DOOMSEYE_DDHIT));
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_NONE;
        MessageManager::Instance()->EntryMessage(424, 0, 0, 0);
        AudioManager::Instance()->Play(SE_ZH068_BDDAMAGE3, 0, 0);
        Vibration::Start(12, Vibration::PAD_ALL);
    }

    virtual ~DevilDoomModeCtrlUnit_BELOW_HALF() {
        m_devilDoomParam->m_damageDisabled = 0;
        m_devilDoomParam->m_eyeTrackEnabled = 1;
        m_devilDoomParam->m_neckTrackEnabled = 1;
        m_devilDoomParam->m_battleActive = 1;
        /* Sets m_motionMirrored to m_eyeOpen[0] != 0; the original tests both cases before storing,
         * so the form is kept. */
        if (m_devilDoomParam->m_eyeOpen[0] && !m_devilDoomParam->m_motionMirrored) {
            m_devilDoomParam->m_motionMirrored = true;
        } else if (!m_devilDoomParam->m_eyeOpen[0] && m_devilDoomParam->m_motionMirrored) {
            m_devilDoomParam->m_motionMirrored = false;
        }
    }

    virtual bool Update(float arg) {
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

    /* As in DevilDoomModeCtrlUnit_GET_ATK (names and signedness inferred). */
    /* 0x0C */ s32 m_openEye;
    /* 0x10 */ s32 m_eventStep;
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_BELOW_HALF, 0x24);

class DevilDoomModeCtrlUnit_DEATH : public DevilDoomCtrlUnit {
  public:
    /* The camera motion unit is created as in DevilDoomModeCtrlUnit_BELOW_HALF. */
    DevilDoomModeCtrlUnit_DEATH(DevilDoomVarParam *param)
        : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
        bool passCharPose = false;
        m_goalRequested = 0;
        stMtnRequestSingleMotion(m_devilDoomParam->m_motion, m_devilDoomParam->m_motionIdBase +
                                                                 DevilDoomMotion::DEVILDOOM_END1);
        if (m_devilDoomParam->m_eyeOpen[1]) {
            stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, ST_MTN_FLG_MIRROR,
                                 ST_MTN_FLAG_CTRL_SET);
            passCharPose = true;
        }
        m_devilDoomParam->m_damageDisabled = 1;
        m_devilDoomParam->m_turnStopped = 1;
        if (passCharPose) {
            Vector3 position(m_devilDoomParam->m_charInfo->m_position);
            Angle3 rotation(m_devilDoomParam->m_charInfo->m_rotation);
            rotation.y += g_pi;
            m_devilDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
                m_devilDoomParam, DevilDoomFile::CAM_DEVILDOOM_END_CAMERA1_SNB, 0.0f, 0.0f,
                &position, &rotation));
        } else {
            m_devilDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
                m_devilDoomParam, DevilDoomFile::CAM_DEVILDOOM_END_CAMERA1_SNB, 0.0f, 0.0f));
        }
        m_devilDoomParam->m_battleActive = 0;
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_NONE;
        m_devilDoomParam->m_wingsEnabled = 0;
        MessageManager::Instance()->EntryMessage(425, 0, 0, 0);
        AudioManager::Instance()->Play(SE_ZH069_THEEND, 0, 0);
        Vibration::Start(7, Vibration::PAD_ALL);
    }

    virtual ~DevilDoomModeCtrlUnit_DEATH() {}

    virtual bool Update(float arg) {
        u16 motionId = m_devilDoomParam->m_motionIdBase + DevilDoomMotion::DEVILDOOM_END1;
        u16 current = stMtnGetMotionId(m_devilDoomParam->m_motion, 0);
        if (current == motionId) {
            if (stMtnControlWorkFlag(m_devilDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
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

    /* Update sets it when it requests StageAction::Goal, and requests nothing while it is set (name
     * inferred). */
    /* 0x0C */ u8 m_goalRequested;
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_DEATH, 0x20);

#endif
