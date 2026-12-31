#ifndef GAME_BOSS_BLACKBULL_BLACKBULL0412MODECTRLUNIT_H
#define GAME_BOSS_BLACKBULL_BLACKBULL0412MODECTRLUNIT_H

#include "Game/Boss/AttackCallbackContainer.h"
#include "Game/Boss/BlackBull/BlackBull0412CtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBullCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/System/Callback.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/GameInfo/CsdOneShot.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Boss/MotionCallbackContainer.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Gadget/Common/SetControl.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Common/MessageManager.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Motion/MotionRange.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The units that the BLACK_BULL_0412 boss's mode unit (BlackBull0412ModeCtrlUnit, declared in
 * BlackBull0412CtrlUnit.h) creates, one for each mode (class names and bases from RTTI). As for the
 * other bosses, a unit requests the next mode by storing a BlackBullCtrlUnit::Mode value in
 * BossVarParam::m_nextMode, and BlackBull0412ModeCtrlUnit::CreateUnit maps it to a unit (WAIT for
 * MODE_NONE, MODE_WAIT, MODE_CHASE, MODE_DIZZY, MODE_MOVETEST, or any other unhandled value). All
 * methods of the mode units are inline: the copies the linker keeps are those of
 * BlackBull0412ModeCtrlUnit.cpp, which follow CreateUnit. */

/* Resets the counter that GET_COMBO and GET_ATK compare (m_comboHits) and sends the boss back to
 * its home point (m_homePosition). Update counts m_waitTimer down. */
class BlackBull0412ModeCtrlUnit_WAIT : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_WAIT(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), m_waitTimer(0.0f) {
        m_blackBull0412Param->m_moveStopped = 0;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_faceVelocity = 0;
        m_blackBull0412Param->m_damageDisabled = 0;
        m_blackBull0412Param->m_comboHits = 0;
        if (!m_blackBull0412Param->m_skipWaitDelay) {
            m_waitTimer = m_blackBull0412Param->m_params.waitTime;
        }
        m_blackBull0412Param->m_skipWaitDelay = 0;
        m_blackBull0412Param->m_goalPosition = m_blackBull0412Param->m_homePosition;
    }

    virtual ~BlackBull0412ModeCtrlUnit_WAIT() {}

    /* Counts m_waitTimer down to 0, then chooses the next attack: once m_playerGrinding is set,
     * ATK_CHARGE at or below half health and ATK_WAVERING otherwise; else, once m_playerOnGround is
     * set, ATK_CLOSERANGE when m_targetDistance is below m_params.closeRangeDistance and ATK_BREATH
     * otherwise. */
    virtual bool Update(float arg) {
        m_waitTimer -= arg;
        if (m_waitTimer < 0.0f) {
            m_waitTimer = 0.0f;
        }
        if (m_waitTimer > 0.0f) {
            return false;
        }
        if (m_blackBull0412Param->m_playerGrinding) {
            if (m_blackBull0412Param->m_hp / m_blackBull0412Param->m_fullHp <= 0.5f) {
                m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_CHARGE;
            } else {
                m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_WAVERING;
            }
        } else if (m_blackBull0412Param->m_playerOnGround) {
            if (m_blackBull0412Param->m_targetDistance <
                m_blackBull0412Param->m_params.closeRangeDistance) {
                m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_CLOSERANGE;
            } else {
                m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_BREATH;
            }
        }
        return false;
    }

    /* Time left before the next attack: m_params.waitTime unless the previous unit set
     * m_skipWaitDelay, 0 then (name inferred). */
    /* 0x10 */ float m_waitTimer;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_WAIT, 0x24);

class BlackBull0412ModeCtrlUnit_EDIT : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_EDIT(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS2C_FLY);
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
    }

    virtual ~BlackBull0412ModeCtrlUnit_EDIT() {}

    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_EDIT, 0x20);

/* Raises the boss: Update accelerates it upward by m_stageParams.escapeAccel until its height
 * reaches m_stageParams.escapeHeight. */
class BlackBull0412ModeCtrlUnit_ESCAPE : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_ESCAPE(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_damageDisabled = 1;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        //! @bug m_speed is not set here, but Update adds to it while the variables' m_moveStopped
        //! is set, which this constructor does: the first update starts from whatever the
        //! allocation held.
#ifndef SHADOW_MATCHING
        m_speed = 0.0f;
#endif
    }

    virtual ~BlackBull0412ModeCtrlUnit_ESCAPE() {
        m_blackBull0412Param->m_neckTrackEnabled = 1;
    }

    /* While m_moveStopped is set, accelerates the boss upward by m_stageParams.escapeAccel; once
     * its height reaches m_stageParams.escapeHeight, clears m_moveStopped, keeps the speed in
     * m_velocity.y, and sends the boss home (m_homePosition). After that, requests WAIT (with
     * m_skipWaitDelay set) once m_goalDistance is below m_params.arrivalDistance. */
    virtual bool Update(float arg) {
        if (m_blackBull0412Param->m_moveStopped) {
            m_speed += m_blackBull0412Param->m_stageParams.escapeAccel * arg;
            m_blackBull0412Param->m_charInfo->m_position.y += m_speed * arg;
            if (m_blackBull0412Param->m_charInfo->m_position.y >=
                m_blackBull0412Param->m_stageParams.escapeHeight) {
                m_blackBull0412Param->m_moveStopped = 0;
                m_blackBull0412Param->m_velocity.y = m_speed;
                m_blackBull0412Param->m_goalPosition = m_blackBull0412Param->m_homePosition;
            }
        } else if (m_blackBull0412Param->m_goalDistance <
                   m_blackBull0412Param->m_params.arrivalDistance) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
            m_blackBull0412Param->m_skipWaitDelay = 1;
        }
        return false;
    }

    /* The upward speed (name inferred from its use). */
    /* 0x10 */ float m_speed;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ESCAPE, 0x24);

class BlackBull0412ModeCtrlUnit_GET_COMBO : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_GET_COMBO(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        m_blackBull0412Param->m_moveStopped = 1;
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS2C_FLY);
        stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 10.0f);
    }

    virtual ~BlackBull0412ModeCtrlUnit_GET_COMBO() {}

    /* Requests ESCAPE (clearing the hit count) once the hit count reaches m_params.maxComboHits,
     * and WAIT (clearing it too) when m_playerOnGround or m_playerGrinding is set. */
    virtual bool Update(float arg) {
        if (m_blackBull0412Param->m_comboHits >= m_blackBull0412Param->m_params.maxComboHits) {
            m_blackBull0412Param->m_comboHits = 0;
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
            return false;
        }
        if (m_blackBull0412Param->m_playerOnGround || m_blackBull0412Param->m_playerGrinding) {
            m_blackBull0412Param->m_comboHits = 0;
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_GET_COMBO, 0x20);

/* Restarts the motion BKBOSS2C_HIT, blending into it unless it already plays, and counts the hit
 * (m_comboHits). */
class BlackBull0412ModeCtrlUnit_GET_ATK : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_GET_ATK(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), m_time(0.0f) {
        u16 motionId = m_blackBull0412Param->m_motionIdBase + BlackBull0412Motion::BKBOSS2C_HIT;
        u16 current = stMtnGetMotionId(m_blackBull0412Param->m_motion, 0);
        if (motionId != current) {
            stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_PARA, -1,
                                        -1);
            stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                     m_blackBull0412Param->m_motionIdBase +
                                         BlackBull0412Motion::BKBOSS2C_HIT);
            stMtnRequestBlendRatio(m_blackBull0412Param->m_motion, 0, 0.0f);
            stMtnRequestNodeBlendRatio(m_blackBull0412Param->m_motion, 0, 5010, 0.0f, 1.0f);
        } else {
            stMtnRequestCurrentFrame(m_blackBull0412Param->m_motion, 0, 0.0f);
        }
        m_blackBull0412Param->m_damageDisabled = 1;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_comboHits++;
    }

    /* Clears the variables' m_damageDisabled and plays voice 181 (at or below half health) or 180
     * when the hit count reached the limit in m_params.maxComboHits and no dizzy unit runs. */
    virtual ~BlackBull0412ModeCtrlUnit_GET_ATK() {
        m_blackBull0412Param->m_damageDisabled = 0;
        if (!m_blackBull0412Param->m_dizzyActive &&
            m_blackBull0412Param->m_comboHits >= m_blackBull0412Param->m_params.maxComboHits) {
            if (m_blackBull0412Param->m_hp / m_blackBull0412Param->m_fullHp <= 0.5f) {
                MessageManager::Instance()->EntryMessage(181, 2, 0, 0);
            } else {
                MessageManager::Instance()->EntryMessage(180, 2, 0, 0);
            }
        }
    }

    /* While the variables' m_damageDisabled is set, counts the time and, once it passes
     * m_params.hitInvincibleTime with the hit count below m_params.maxComboHits, clears
     * m_damageDisabled (the voice condition of the destructor cannot hold then). When the motion
     * ends, requests GET_COMBO; near its end it slows the motion down. */
    virtual bool Update(float arg) {
        if (m_blackBull0412Param->m_damageDisabled) {
            m_time += g_gameState.frameTime.playFrameTime;
            if (m_time > m_blackBull0412Param->m_params.hitInvincibleTime &&
                m_blackBull0412Param->m_comboHits < m_blackBull0412Param->m_params.maxComboHits) {
                m_blackBull0412Param->m_damageDisabled = 0;
                if (!m_blackBull0412Param->m_dizzyActive &&
                    m_blackBull0412Param->m_comboHits >=
                        m_blackBull0412Param->m_params.maxComboHits) {
                    if (m_blackBull0412Param->m_hp / m_blackBull0412Param->m_fullHp <= 0.5f) {
                        MessageManager::Instance()->EntryMessage(181, 2, 0, 0);
                    } else {
                        MessageManager::Instance()->EntryMessage(180, 2, 0, 0);
                    }
                }
            }
        }
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            stMtnAbortBlend(m_blackBull0412Param->m_motion, 0);
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_GET_COMBO;
        } else {
            MotionRange range;
            stMtnGetRange(m_blackBull0412Param->m_motion, 0, &range);
            if (range.currentFrame > range.endFrame - 4.0f) {
                stMtnRequestNodeBlendRatio(m_blackBull0412Param->m_motion, 0, 5010, 0.0f,
                                           (range.endFrame - range.currentFrame) / 4.0f);
            }
        }
        return false;
    }

    /* The time since the hit while the variables' m_damageDisabled is set (name inferred). */
    /* 0x10 */ float m_time;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_GET_ATK, 0x24);

class BlackBull0412ModeCtrlUnit_BELOW_HALF : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_BELOW_HALF(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 20.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS2C_DAMAGE);
        m_blackBull0412Param->m_damageDisabled = 1;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
        m_blackBull0412Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackBull0412Param, BlackBull0412File::CAM_BKBOSS_DAMAGE_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackBull0412Param->m_battleActive = 0;
        Vibration::Start(12, Vibration::PAD_ALL);
    }

    virtual ~BlackBull0412ModeCtrlUnit_BELOW_HALF() {
        m_blackBull0412Param->m_damageDisabled = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 1;
        m_blackBull0412Param->m_battleActive = 1;
        MessageManager::Instance()->Enable();
        MessageManager::Instance()->EntryMessage(178, 2, 0, 0);
        MessageManager::Instance()->Disable();
    }

    /* Blends from BKBOSS2C_DAMAGE into BKBOSS2C_FLY when the first ends, and requests WAIT when the
     * second ends. */
    virtual bool Update(float arg) {
        u16 motionId = m_blackBull0412Param->m_motionIdBase + BlackBull0412Motion::BKBOSS2C_DAMAGE;
        if (motionId == stMtnGetMotionId(m_blackBull0412Param->m_motion, 0)) {
            if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
                stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS,
                                            -1, -1);
                stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 20.0f);
                stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                         m_blackBull0412Param->m_motionIdBase +
                                             BlackBull0412Motion::BKBOSS2C_FLY);
            }
        } else {
            motionId = m_blackBull0412Param->m_motionIdBase + BlackBull0412Motion::BKBOSS2C_FLY;
            if (motionId == stMtnGetMotionId(m_blackBull0412Param->m_motion, 0) &&
                stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 6, ST_MTN_FLAG_CTRL_READ) !=
                    0) {
                m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
            }
        }
        return false;
    }
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_BELOW_HALF, 0x20);

class BlackBull0412ModeCtrlUnit_DEATH : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_DEATH(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param), m_goalRequested(0) {
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS2C_DEAD);
        m_blackBull0412Param->m_charInfo->m_position.y = -60.0f;
        m_blackBull0412Param->m_damageDisabled = 1;
        m_blackBull0412Param->m_eyeTrackEnabled = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
        m_blackBull0412Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackBull0412Param, BlackBull0412File::CAM_BKBOSS_DEAD_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackBull0412Param->m_battleActive = 0;
        m_blackBull0412Param->m_motionAttribute = 0;
        MessageManager::Instance()->EntryMessage(179, 2, 0, 0);
        Vibration::Start(7, Vibration::PAD_ALL);
    }

    virtual ~BlackBull0412ModeCtrlUnit_DEATH() {
        boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }

    /* When m_motionAttribute is set, creates the effect of the variables' launch info at the boss's
     * position on the ground. Once within 60 frames of the motion's end, requests
     * StageAction::Goal, just once. */
    virtual bool Update(float arg) {
        if (m_blackBull0412Param->m_motionAttribute) {
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                    m_blackBull0412Param->m_effectLaunchInfo),
                BLACK_BULL_EFFECT_DEAD);
            boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
            if (effect) {
                Vector3 position(m_blackBull0412Param->m_charInfo->m_position);
                position.y = 0.0f;
                effect->SetBasePosition(position);
                effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
            }
            m_blackBull0412Param->m_motionAttribute = 0;
        }
        if (m_goalRequested == 0) {
            MotionRange range;
            stMtnGetRange(m_blackBull0412Param->m_motion, 0, &range);
            if (range.currentFrame > range.endFrame - 60.0f) {
                StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
                m_goalRequested = 1;
            }
        }
        return false;
    }

    /* Effect created when m_motionAttribute is set; the destructor requests its stop (name
     * inferred). */
    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Update sets it when it requests StageAction::Goal, and requests nothing while it is set (name
     * inferred). */
    /* 0x18 */ u8 m_goalRequested;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_DEATH, 0x2C);

class BlackBull0412ModeCtrlUnit_ATK_BREATH : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_ATK_BREATH(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS2C_FIREA);
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
        m_blackBull0412Param->m_motionAttribute = 0;
    }

    virtual ~BlackBull0412ModeCtrlUnit_ATK_BREATH() {
        m_blackBull0412Param->m_moveStopped = 0;
        m_blackBull0412Param->m_turnStopped = 0;
    }

    /* When the variables' m_motionAttribute is set, fires a fireball (KIND_EXPLOSION) from the
     * translation of model frame 5030 along its z axis (the negated third column of its matrix), at
     * the speed in m_params.fireBallSpeed. Requests WAIT when the motion ends. */
    virtual bool Update(float arg) {
        if (m_blackBull0412Param->m_motionAttribute) {
            MotionTransform *transform =
                stMtnGetNodeTransform(m_blackBull0412Param->m_motion, 5030);
            Vector3 translation;
            MotionMatrixGetTranslation(&translation, &transform->matrix);
            Vector3 position;
            MotionVectorToVector3(&position, &translation);
            Vector3 velocity(transform->matrix.values[0][2], transform->matrix.values[1][2],
                             transform->matrix.values[2][2]);
            velocity = -velocity;
            velocity.Normalize();
            velocity *= m_blackBull0412Param->m_params.fireBallSpeed;
            m_blackBull0412Param->AddCtrlUnit(
                new BlackBullCtrlUnit_FireBall(m_blackBull0412Param, &position, &velocity,
                                               BlackBullCtrlUnit_FireBall::KIND_EXPLOSION));
            m_blackBull0412Param->m_motionAttribute = 0;
        }
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ATK_BREATH, 0x20);

/* Starts the same motion as ATK_CLOSERANGE, clears its ring count and sets the vertical speed
 * bringing the boss to height m_stageParams.waveringStartHeight when Update's arguments add up to
 * 1.25. */
class BlackBull0412ModeCtrlUnit_ATK_WAVERING : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_ATK_WAVERING(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS2C_FIREB);
        m_blackBull0412Param->m_eyeTrackEnabled = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 0;
        m_shotCount = 0;
        m_speed = (m_blackBull0412Param->m_stageParams.waveringStartHeight -
                   m_blackBull0412Param->m_charInfo->m_position.y) /
                  1.25f;
        m_blackBull0412Param->m_motionAttribute = 0;
    }

    virtual ~BlackBull0412ModeCtrlUnit_ATK_WAVERING() {
        m_blackBull0412Param->m_eyeTrackEnabled = 1;
        m_blackBull0412Param->m_neckTrackEnabled = 1;
    }

    /* Moves the boss vertically at m_speed. When the variables' m_motionAttribute is set, sends a
     * ring of fire (BlackBullCtrlUnit_WaveRingFire) out from the translation of model frame 5030,
     * sets the speed that brings the boss down by m_stageParams.waveringDropStep over the restart
     * blend (m_params.waveringBlendFrames frames at 60 per second), and restarts the motion until
     * m_params.waveringShotCount rings are out. Requests WAIT when the motion ends. */
    virtual bool Update(float arg) {
        m_blackBull0412Param->m_charInfo->m_position.y += m_speed * arg;
        if (m_blackBull0412Param->m_motionAttribute) {
            Vector3 translation;
            MotionMatrixGetTranslation(
                &translation, &stMtnGetNodeTransform(m_blackBull0412Param->m_motion, 5030)->matrix);
            Vector3 position;
            MotionVectorToVector3(&position, &translation);
            m_blackBull0412Param->AddCtrlUnit(
                new BlackBullCtrlUnit_WaveRingFire(m_blackBull0412Param, &position, 0));
            m_shotCount++;
            m_blackBull0412Param->m_motionAttribute = 0;
            m_speed = -m_blackBull0412Param->m_stageParams.waveringDropStep /
                      (m_blackBull0412Param->m_params.waveringBlendFrames / 60.0f);
            if (m_shotCount < m_blackBull0412Param->m_params.waveringShotCount) {
                MotionRange range;
                stMtnGetRange(m_blackBull0412Param->m_motion, 0, &range);
                stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS,
                                            -1, -1);
                stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0,
                                       m_blackBull0412Param->m_params.waveringBlendFrames);
                stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                         m_blackBull0412Param->m_motionIdBase +
                                             BlackBull0412Motion::BKBOSS2C_FIREB);
                stMtnRequestCurrentFrame(m_blackBull0412Param->m_motion, 0,
                                         range.currentFrame -
                                             m_blackBull0412Param->m_params.waveringBlendFrames);
                return false;
            }
        }
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
        return false;
    }

    /* Fire rings sent so far; Update restarts the motion until reaching m_params.waveringShotCount
     * (name inferred). */
    /* 0x10 */ s32 m_shotCount;
    /* The vertical speed that Update applies to the boss (name inferred from its use). */
    /* 0x14 */ float m_speed;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ATK_WAVERING, 0x28);

/* Charges at the player: Update moves the boss from m_start towards the target in the variables'
 * m_targetPosition (following m_playerPosition while m_playerGrinding is set), stopping 95 units
 * short of it, over the motion BKBOSS4C_ATTACKA. When that motion ends it plays BKBOSS4C_ATTACKB
 * with two attacking collision spheres of radius m_stageParams.chargeColliRadius that the motion
 * callback moves to two model frames, then BKBOSS4C_ATTACKC, and requests WAIT. */
class BlackBull0412ModeCtrlUnit_ATK_CHARGE : public BlackBull0412CtrlUnit,
                                             public AttackCallbackContainer,
                                             public MotionCallbackContainer {
  public:
    /* Phase of the charge attack stored in m_state (names inferred from the charge, attack, and
     * recovery motions in Update: four-byte enumeration in the GameCube builds, single-byte
     * enumeration in the PS2 release). */
    enum State { STATE_CHARGE = 0, STATE_ATTACK = 1, STATE_RECOVERY = 2 };

    BlackBull0412ModeCtrlUnit_ATK_CHARGE(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_targetLocked = 1;
        m_state = STATE_CHARGE;
        m_start = m_blackBull0412Param->m_charInfo->m_position;
        m_blackBull0412Param->m_targetPosition.y = -20.0f;
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS4C_ATTACKA);
        m_colliIndex = 0;
    }

    virtual ~BlackBull0412ModeCtrlUnit_ATK_CHARGE() {
        m_blackBull0412Param->m_targetLocked = 0;
        for (int i = 0; i < 2; i++) {
            if (m_collis[i]) {
                m_collis[i].reset();
            }
        }
        stMtnSetNodeCallback(m_blackBull0412Param->m_motion, 0x139D, 0, 0);
        stMtnSetNodeCallback(m_blackBull0412Param->m_motion, 0x139F, 0, 0);
    }

    virtual bool Update(float arg) {
        switch (m_state) {
        case STATE_CHARGE: {
            MotionRange range;
            stMtnGetRange(m_blackBull0412Param->m_motion, 0, &range);
            float progress =
                (range.currentFrame - range.startFrame) / (range.endFrame - range.startFrame);
            if (m_blackBull0412Param->m_playerGrinding) {
                m_blackBull0412Param->m_targetPosition = m_blackBull0412Param->m_playerPosition;
            }
            Vector3 offset;
            offset = m_blackBull0412Param->m_targetPosition - m_start;
            float length = offset.Length();
            float travel = length - 95.0f;
            if (travel < 0.0f) {
                travel = 0.0f;
            }
            if (length < 0.0001) {
                offset = g_zeroVector;
            } else {
                offset *= travel / length;
            }
            m_blackBull0412Param->m_charInfo->m_position = progress * offset + m_start;
            if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
                stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                         m_blackBull0412Param->m_motionIdBase +
                                             BlackBull0412Motion::BKBOSS4C_ATTACKB);
                m_state = STATE_ATTACK;
                SonicteamUSA::System::CharaColli::CharaColliManager *manager =
                    CharaColliManagerSingleton::Instance();
                for (int i = 0; i < 2; i++) {
                    m_collis[i] =
                        manager->CreateSphere(m_blackBull0412Param->m_charInfo->m_position,
                                              m_blackBull0412Param->m_stageParams.chargeColliRadius,
                                              0, CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector);
                    if (m_collis[i]) {
                        m_collis[i]->SetWantsHitInfo(true);
                        boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
                            attackWeak(manager->CreateAttack(m_collis[i]));
                        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
                            attack = attackWeak.lock();
                        if (attack) {
                            attack->m_damage = 1.0f;
                            attack->m_strength = ATTACK_LEVEL_4;
                            attack->m_kindFlags = ATTACK_KIND_BULLET;
                            attack->m_attackEnabled = true;
                            attack->m_hitBeforeCallback = GetHitBeforeCallback();
                            attack->m_damageEnabled = false;
                        }
                    }
                }
                m_callback = GetMotionCallback();
                stMtnSetNodeCallback(m_blackBull0412Param->m_motion, 0x139D, DispatchMotionCallback,
                                     &m_callback);
                stMtnSetNodeCallback(m_blackBull0412Param->m_motion, 0x139F, DispatchMotionCallback,
                                     &m_callback);
            }
            break;
        }
        case STATE_ATTACK:
            if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
                stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                         m_blackBull0412Param->m_motionIdBase +
                                             BlackBull0412Motion::BKBOSS4C_ATTACKC);
                m_state = STATE_RECOVERY;
            }
            break;
        case STATE_RECOVERY:
            if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
                m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
            }
            break;
        }
        return false;
    }

    /* Hit callback of the collision objects: stores the offset of the hit from the boss and the
     * attack's m_damage (set to 1.0f by Update) in the parameter, and plays SE_ZB065_HEADATTACK at
     * the player's position (m_playerPosition). */
    virtual void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param) {
        boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attackWeak =
            param.m_attacker;
        param.m_direction = param.m_point - m_blackBull0412Param->m_charInfo->m_position;
        /* Locked without a test, as in the original: the attack calls this while it exists. */
        param.m_damage = attackWeak.lock()->m_damage;
        AudioManager::Instance()->Play(SE_ZB065_HEADATTACK, &m_blackBull0412Param->m_playerPosition,
                                       0, SE_OPTION_POSITION);
    }

    /* Moves the collision object of m_colliIndex to its point on the boss's model (the variables'
     * m_stageParams.chargeColliOffset0 for index 0, chargeColliOffset1 for index 1) in the frame of
     * the callback's matrix, then switches to the other one. */
    virtual void OnMotionCallback(_stMtnCallbackParam &param) {
        Matrix34 matrix;
        MotionMatrixToMatrix34(&matrix, param.matrix);
        if (m_colliIndex == 0) {
            matrix.Translate(m_blackBull0412Param->m_stageParams.chargeColliOffset0);
        } else {
            matrix.Translate(m_blackBull0412Param->m_stageParams.chargeColliOffset1);
        }
        Vector3 position(GetTranslation(&matrix));
        if (m_collis[m_colliIndex]) {
            m_collis[m_colliIndex]->SetPosition(position);
        }
        m_colliIndex = 1 - m_colliIndex;
    }

    /* Current phase of the charge attack (name inferred). */
    /* 0x18 */ State m_state;
    /* The boss's position when the charge started. */
    /* 0x1C */ Vector3 m_start;
    /* Unread Vector3: 0x10 bytes wide in the PS2 release (SLUS-21261), placing m_colliIndex at
     * 0x40 (0x50EFFC) and m_collis at 0x44 (0x50ED9C). */
    /* 0x28 */ Vector3 field_0x28;
    /* The collision object that the next motion callback moves: 0 or 1, toggled by every call. */
    /* 0x34 */ s32 m_colliIndex;
    /* 0x38 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_collis[2];
    /* 0x48 */ CallbackSlot<void, _stMtnCallbackParam &> m_callback;
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ATK_CHARGE, 0x64);

class BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS2C_FIREB);
        m_blackBull0412Param->m_eyeTrackEnabled = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_motionAttribute = 0;
    }

    virtual ~BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE() {
        m_blackBull0412Param->m_eyeTrackEnabled = 1;
        m_blackBull0412Param->m_neckTrackEnabled = 1;
    }

    /* When the variables' m_motionAttribute is set, fires a fireball (KIND_EXPLOSION) straight down
     * from the translation of model frame 5030 at the speed in m_params.fireBallSpeed. Requests
     * WAIT when the motion ends. */
    virtual bool Update(float arg) {
        if (m_blackBull0412Param->m_motionAttribute) {
            Vector3 translation;
            MotionMatrixGetTranslation(
                &translation, &stMtnGetNodeTransform(m_blackBull0412Param->m_motion, 5030)->matrix);
            Vector3 position;
            MotionVectorToVector3(&position, &translation);
            Vector3 velocity(0.0f, -1.0f, 0.0f);
            velocity *= m_blackBull0412Param->m_params.fireBallSpeed;
            m_blackBull0412Param->AddCtrlUnit(
                new BlackBullCtrlUnit_FireBall(m_blackBull0412Param, &position, &velocity,
                                               BlackBullCtrlUnit_FireBall::KIND_EXPLOSION));
            m_blackBull0412Param->m_motionAttribute = 0;
        }
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE, 0x20);

class BlackBull0412ModeCtrlUnit_START : public BlackBull0412CtrlUnit {
  public:
    BlackBull0412ModeCtrlUnit_START(BlackBull0412VarParam *param)
        : BossCtrlUnit(param), BlackBull0412CtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                 m_blackBull0412Param->m_motionIdBase +
                                     BlackBull0412Motion::BKBOSS2C_START);
        m_blackBull0412Param->m_damageDisabled = 1;
        m_blackBull0412Param->m_neckTrackEnabled = 0;
        m_blackBull0412Param->m_moveStopped = 1;
        m_blackBull0412Param->m_turnStopped = 1;
        m_blackBull0412Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackBull0412Param, BlackBull0412File::CAM_BKBOSS0412_START_CAMERA1_SNB, 0.0f, 0.0f,
            &g_zeroVector, &g_zeroRotation));
        m_blackBull0412Param->m_battleActive = 0;
        MessageManager::Instance()->EntryMessage(176, 0, 0, 0);
        CreateCsdOneShot("CsdFiles/BChara_BBull", "bchara", "open");
        m_blackBull0412Param->m_motionAttribute = 0;
    }

    virtual ~BlackBull0412ModeCtrlUnit_START() {
        m_blackBull0412Param->m_damageDisabled = 0;
        m_blackBull0412Param->m_neckTrackEnabled = 1;
        m_blackBull0412Param->m_moveStopped = 0;
        m_blackBull0412Param->m_turnStopped = 0;
        m_blackBull0412Param->m_battleActive = 1;
    }

    /* Vibrates the pad once when the variables' m_motionAttribute is set, and requests WAIT when
     * the motion ends, returning true then. */
    virtual bool Update(float arg) {
        if (m_blackBull0412Param->m_motionAttribute) {
            Vibration::Start(12, Vibration::PAD_ALL);
            m_blackBull0412Param->m_motionAttribute = 0;
        }
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
            return true;
        }
        return false;
    }
};
CHECK_SIZEOF(BlackBull0412ModeCtrlUnit_START, 0x20);

#endif
