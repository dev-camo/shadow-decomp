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
#include <dolphin/types.h>
#include "layout_check.h"

/* The units that DevilDoomModeCtrlUnit (DevilDoomCtrlUnit.h) creates, one for each mode of the
 * DEVIL_DOOM boss (class names and bases from RTTI). The units request the next mode by storing a
 * DevilDoomModeCtrlUnit::Mode value in BossVarParam::m_nextMode, which BossModeCtrlUnit::Update
 * moves to m_mode and passes to CreateUnit (see BossVarParam; the word "mode" is inferred from the
 * class names). The mode units' constructors are inline: the copies the linker keeps are those of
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
    virtual ~DevilDoomModeCtrlUnit_WAIT();
    virtual bool Update(float arg);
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
    virtual ~DevilDoomModeCtrlUnit_EDIT();
    virtual bool Update(float arg);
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
    virtual ~DevilDoomModeCtrlUnit_GET_ATK();
    virtual bool Update(float arg);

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
    virtual ~DevilDoomModeCtrlUnit_INVERSE();
    virtual bool Update(float arg);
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
    virtual ~DevilDoomModeCtrlUnit_CHAOS_CONTROL();
    virtual bool Update(float arg);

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
    virtual ~DevilDoomModeCtrlUnit_ATK_FIRE();
    virtual bool Update(float arg);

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
    virtual ~DevilDoomModeCtrlUnit_ATK_PSYCHO_PREPARE();
    virtual bool Update(float arg);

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
    virtual ~DevilDoomModeCtrlUnit_ATK_PSYCHO_THROW();
    virtual bool Update(float arg);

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
    virtual ~DevilDoomModeCtrlUnit_ATK_BIT1();
    virtual bool Update(float arg);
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
    virtual ~DevilDoomModeCtrlUnit_ATK_BIT2();
    virtual bool Update(float arg);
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
    virtual ~DevilDoomModeCtrlUnit_ATK_BIT3();
    virtual bool Update(float arg);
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
    virtual ~DevilDoomModeCtrlUnit_START();
    virtual bool Update(float arg);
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
    virtual ~DevilDoomModeCtrlUnit_BELOW_HALF();
    virtual bool Update(float arg);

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
    virtual ~DevilDoomModeCtrlUnit_DEATH();
    virtual bool Update(float arg);

    /* Update sets it when it requests StageAction::Goal, and requests nothing while it is set (name
     * inferred). */
    /* 0x0C */ u8 m_goalRequested;
};
CHECK_SIZEOF(DevilDoomModeCtrlUnit_DEATH, 0x20);

#endif
