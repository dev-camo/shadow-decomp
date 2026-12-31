#ifndef GAME_BOSS_HEAVYDOG_HEAVYDOG0410MODECTRLUNIT_H
#define GAME_BOSS_HEAVYDOG_HEAVYDOG0410MODECTRLUNIT_H

#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/GameInfo/CsdOneShot.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Boss/HeavyDog/HeavyDog0410CtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDogCtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Common/MessageManager.h"
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Motion/MotionRange.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <cmath>

/* The units that HeavyDog0410ModeCtrlUnit (HeavyDog0410CtrlUnit.h) creates, one for each mode of
 * the HEAVY_DOG_0410 boss (class names and bases from RTTI). The units request the next mode by
 * storing it in BossVarParam::m_nextMode, which BossModeCtrlUnit::Update moves to m_mode and passes
 * to CreateUnit (see BossVarParam; the word "mode" is inferred from the class names). All methods
 * of the mode units are inline: the copies the linker keeps are those of
 * HeavyDog0410ModeCtrlUnit.cpp, which follow CreateUnit. Each unit uses the variables through
 * m_heavyDog0410Param; the parameter types are inferred from the boss task, which passes its
 * HeavyDog0410VarParam. */

class HeavyDog0410ModeCtrlUnit_WAIT : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_WAIT(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_heavyDog0410Param->m_moveStopped = 0;
        m_heavyDog0410Param->m_turnStopped = 0;
    }

    virtual ~HeavyDog0410ModeCtrlUnit_WAIT() {}

    virtual bool Update(float arg) {
        if (m_heavyDog0410Param->m_energy >= m_heavyDog0410Param->m_maxEnergy) {
            m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_CHASE;
        } else {
            m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_ESCAPE;
        }
        AudioManager::Instance()->Play(SE_ZD063_HDSTARTMOVING,
                                       &m_heavyDog0410Param->m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_WAIT, 0x20);

class HeavyDog0410ModeCtrlUnit_EDIT : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_EDIT(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_heavyDog0410Param->m_moveStopped = 1;
        m_heavyDog0410Param->m_turnStopped = 1;
    }

    virtual ~HeavyDog0410ModeCtrlUnit_EDIT() {
        m_heavyDog0410Param->m_moveStopped = 0;
        m_heavyDog0410Param->m_turnStopped = 0;
    }

    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_EDIT, 0x20);

class HeavyDog0410ModeCtrlUnit_CHASE : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_CHASE(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_heavyDog0410Param->m_moveStopped = 0;
        m_heavyDog0410Param->m_turnStopped = 0;
        m_timer = 0.0f;
    }

    virtual ~HeavyDog0410ModeCtrlUnit_CHASE() {}

    virtual bool Update(float arg) {
        m_timer += arg;

        Vector3 direction(g_zeroVector);
        if (m_heavyDog0410Param->m_targetAngle > 0.5f * g_pi) {
            direction.x = -1.0f;
            direction.z = 1.0f;
        } else if (m_heavyDog0410Param->m_targetAngle > 0.0f) {
            direction.x = -1.0f;
            direction.z = -1.0f;
        } else if (m_heavyDog0410Param->m_targetAngle > 0.5f * -g_pi) {
            direction.x = 1.0f;
            direction.z = -1.0f;
        } else {
            direction.x = 1.0f;
            direction.z = 1.0f;
        }
        direction *= m_heavyDog0410Param->m_params.chaseStepDistance;
        m_heavyDog0410Param->m_destination =
            m_heavyDog0410Param->m_charInfo->m_position + direction;

        if (m_timer > 1.5f && m_heavyDog0410Param->m_targetDistance <
                                  m_heavyDog0410Param->m_params.barrierRadius - 30.0f) {
            m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_ATK_BARRIER;
        }
        m_heavyDog0410Param->m_launchers[m_heavyDog0410Param->m_selectedLauncher].fireRequested = 1;
        return false;
    }

    /* Update adds its argument to it and compares the sum with 1.5 (name inferred). */
    /* 0x10 */ float m_timer;
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_CHASE, 0x24);

class HeavyDog0410ModeCtrlUnit_ESCAPE : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_ESCAPE(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_heavyDog0410Param->m_moveStopped = 0;
        m_heavyDog0410Param->m_turnStopped = 0;
    }

    virtual ~HeavyDog0410ModeCtrlUnit_ESCAPE() {}

    virtual bool Update(float arg) {
        Vector3 target;
        Vector3 offset;
        Vector3 cornerOffset;
        Vector3 corners[4] = {
            Vector3(300.0f, 0.0f, 300.0f),
            Vector3(300.0f, 0.0f, -300.0f),
            Vector3(-300.0f, 0.0f, -300.0f),
            Vector3(-300.0f, 0.0f, 300.0f),
        };
        int chosen = -1;
        int nearest = -1;
        float bestDot;
        float nearestDistance = 10000.0f;
        int i;

        for (i = 0; i < 4; i++) {
            offset = corners[i] - m_heavyDog0410Param->m_playerPosition;
            offset.y = 0.0f;
            float distance = offset.Length();
            if (distance < nearestDistance) {
                nearest = i;
                nearestDistance = distance;
            }
        }

        bestDot = -1.0f;
        for (i = 0; i < 4; i++) {
            if (i != nearest) {
                offset = m_heavyDog0410Param->m_charInfo->m_position -
                         m_heavyDog0410Param->m_playerPosition;
                offset.y = 0.0f;
                offset.Normalize();
                cornerOffset = corners[i] - m_heavyDog0410Param->m_playerPosition;
                cornerOffset.y = 0.0f;
                cornerOffset.Normalize();
                float dot = Dot(offset, cornerOffset);
                if (dot > bestDot) {
                    chosen = i;
                    bestDot = dot;
                }
            }
        }

        if (chosen != -1) {
            target = corners[chosen];
            offset = target - m_heavyDog0410Param->m_charInfo->m_position;
            offset.y = 0.0f;
            float angle = std::atan2(-offset.x, -offset.z);

            /* From here to the store in m_destination, the steps of CHASE's Update with another
             * angle and distance. They are written out in both places, as is the creation of the
             * mine below (the steps of ATK_MINE's constructor): an inline function holding either
             * block, which uses the inline vector operators, stays an out-of-line call under the
             * one-level inlining this code is built with, and the original makes no call there. */
            Vector3 direction(g_zeroVector);
            if (angle > 0.5f * g_pi) {
                direction.x = -1.0f;
                direction.z = 1.0f;
            } else if (angle > 0.0f) {
                direction.x = -1.0f;
                direction.z = -1.0f;
            } else if (angle > 0.5f * -g_pi) {
                direction.x = 1.0f;
                direction.z = -1.0f;
            } else {
                direction.x = 1.0f;
                direction.z = 1.0f;
            }
            direction *= m_heavyDog0410Param->m_params.escapeStepDistance;
            m_heavyDog0410Param->m_destination =
                m_heavyDog0410Param->m_charInfo->m_position + direction;
        }

        if (m_heavyDog0410Param->m_energy >= m_heavyDog0410Param->m_maxEnergy) {
            m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
            MessageManager::Instance()->EntryMessage(228, 0, 0, 0);
        }

        if (m_heavyDog0410Param->m_targetDistance < m_heavyDog0410Param->m_params.barrierRadius) {
            if (m_heavyDog0410Param->m_travelDistance > m_heavyDog0410Param->m_mineDropDistance) {
                Matrix34 matrix;
                MotionTransform *transform =
                    stMtnGetNodeTransform(m_heavyDog0410Param->m_motion, 4500);
                MotionMatrixToMatrix34(&matrix, &transform->matrix);
                Vector3 nodePosition4500 = GetTranslation(&matrix);
                transform = stMtnGetNodeTransform(m_heavyDog0410Param->m_motion, 4010);
                MotionMatrixToMatrix34(&matrix, &transform->matrix);
                Vector3 nodePosition4010 = GetTranslation(&matrix);
                Vector3 minePoint = m_heavyDog0410Param->m_playerPosition - nodePosition4010;
                minePoint = minePoint.Normalized() * m_heavyDog0410Param->m_mineTargetDistance +
                            nodePosition4010;
                Vector3 mineVector = m_heavyDog0410Param->m_playerPosition - nodePosition4010;
                mineVector.y = 0.0f;
                mineVector = mineVector.Normalized() * m_heavyDog0410Param->m_mineHorizontalSpeed;
                mineVector.y = m_heavyDog0410Param->m_mineVerticalSpeed;
                mineVector += m_heavyDog0410Param->m_velocity;
                m_heavyDog0410Param->AddCtrlUnit(new HeavyDog0410CtrlUnit_Mine(
                    m_heavyDog0410Param, &nodePosition4500, &mineVector, &minePoint));
                m_heavyDog0410Param->m_travelDistance = 0.0f;
            }
        } else {
            m_heavyDog0410Param->m_launchers[m_heavyDog0410Param->m_selectedLauncher]
                .fireRequested = 1;
        }
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_ESCAPE, 0x20);

class HeavyDog0410ModeCtrlUnit_GET_ATK : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_GET_ATK(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_heavyDog0410Param->m_damageDisabled = 1;
        m_heavyDog0410Param->m_moveStopped = 1;
        m_heavyDog0410Param->m_comboHits++;
        m_timer = 0.0f;
    }

    virtual ~HeavyDog0410ModeCtrlUnit_GET_ATK() {
        m_heavyDog0410Param->m_damageDisabled = 0;
    }

    virtual bool Update(float arg) {
        if (m_heavyDog0410Param->m_damageDisabled != 0) {
            m_timer += g_gameState.frameTime.play.time;
            if (m_timer > m_heavyDog0410Param->m_params.hitInvincibleTime) {
                m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
            }
        }
        return false;
    }

    /* Update adds g_gameState.frameTime.play.time to it while the variables' m_damageDisabled is
     * set (name inferred). */
    /* 0x10 */ float m_timer;
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_GET_ATK, 0x24);

class HeavyDog0410ModeCtrlUnit_START : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_START(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        stMtnRequestSingleMotion(m_heavyDog0410Param->m_motion,
                                 m_heavyDog0410Param->m_motionIdBase +
                                     HeavyDog0410Motion::BOSSHEAVYDOG0410_START);
        m_heavyDog0410Param->m_charInfo->m_position = g_zeroVector;
        m_heavyDog0410Param->m_charInfo->m_rotation = g_zeroRotation;
        m_heavyDog0410Param->m_damageDisabled = 1;
        m_heavyDog0410Param->m_moveStopped = 1;
        m_heavyDog0410Param->m_turnStopped = 1;
        m_heavyDog0410Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_heavyDog0410Param, HeavyDog0410File::CAM_HEAVYDOG_START_CAMERA1_SNB, 0.0f, 0.0f,
            &g_zeroVector, &g_zeroRotation));
        m_heavyDog0410Param->m_battleActive = 0;
        MessageManager::Instance()->EntryMessage(223, 0, 0, 0);
        CreateCsdOneShot("CsdFiles/BChara_HDog", "bchara", "open");
    }

    virtual ~HeavyDog0410ModeCtrlUnit_START() {
        stMtnRequestSingleMotion(m_heavyDog0410Param->m_motion,
                                 m_heavyDog0410Param->m_motionIdBase +
                                     HeavyDog0410Motion::BOSSHEAVYDOG0410);
        m_heavyDog0410Param->m_damageDisabled = 0;
        m_heavyDog0410Param->m_battleActive = 1;
    }

    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_heavyDog0410Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_START, 0x20);

class HeavyDog0410ModeCtrlUnit_BELOW_HALF : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_BELOW_HALF(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        stMtnRequestSingleMotion(m_heavyDog0410Param->m_motion,
                                 m_heavyDog0410Param->m_motionIdBase +
                                     HeavyDog0410Motion::BOSSHEAVYDOG0410_DAMAGE);
        m_heavyDog0410Param->m_damageDisabled = 1;
        m_heavyDog0410Param->m_moveStopped = 1;
        m_heavyDog0410Param->m_turnStopped = 1;
        m_heavyDog0410Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_heavyDog0410Param, HeavyDog0410File::CAM_HEAVYDOG0410_DAMAGE_CAMERA1_SNB, 0.0f,
            0.0f));
        m_heavyDog0410Param->m_battleActive = 0;
        MessageManager::Instance()->EntryMessage(225, 0, 0, 0);
        Vibration::Start(12, Vibration::PAD_ALL);
    }

    virtual ~HeavyDog0410ModeCtrlUnit_BELOW_HALF() {
        stMtnRequestSingleMotion(m_heavyDog0410Param->m_motion,
                                 m_heavyDog0410Param->m_motionIdBase +
                                     HeavyDog0410Motion::BOSSHEAVYDOG0410);
        m_heavyDog0410Param->m_damageDisabled = 0;
        m_heavyDog0410Param->m_battleActive = 1;
        m_heavyDog0410Param->m_maxEnergy *= 0.5f;
        m_heavyDog0410Param->m_energy = m_heavyDog0410Param->m_maxEnergy;
    }

    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_heavyDog0410Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_BELOW_HALF, 0x20);

class HeavyDog0410ModeCtrlUnit_DESTROY : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_DESTROY(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_goalRequested = 0;
        stMtnRequestSingleMotion(m_heavyDog0410Param->m_motion,
                                 m_heavyDog0410Param->m_motionIdBase +
                                     HeavyDog0410Motion::BOSSHEAVYDOG0410_END);
        m_heavyDog0410Param->m_charInfo->m_position = g_zeroVector;
        m_heavyDog0410Param->m_charInfo->m_rotation = g_zeroRotation;
        m_heavyDog0410Param->m_damageDisabled = 1;
        m_heavyDog0410Param->m_moveStopped = 1;
        m_heavyDog0410Param->m_turnStopped = 1;
        m_heavyDog0410Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_heavyDog0410Param, HeavyDog0410File::CAM_HEAVYDOG_END_CAMERA1_SNB, 0.0f, 0.0f,
            &m_heavyDog0410Param->m_charInfo->m_position,
            &m_heavyDog0410Param->m_charInfo->m_rotation));
        m_heavyDog0410Param->m_battleActive = 0;
        MessageManager::Instance()->EntryMessage(226, 0, 0, 0);
        m_heavyDog0410Param->AddCtrlUnit(new HeavyDogCtrlUnit_DestroyEffect(m_heavyDog0410Param));
        Vibration::Start(7, Vibration::PAD_ALL);
    }

    virtual ~HeavyDog0410ModeCtrlUnit_DESTROY() {
        boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }

    virtual bool Update(float arg) {
        if (m_goalRequested == 0) {
            MotionRange range;
            stMtnGetRange(m_heavyDog0410Param->m_motion, 0, &range);
            if (range.currentFrame > range.endFrame - 60.0f) {
                StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
                m_goalRequested = 1;
            }
        }
        return false;
    }

    /* Nothing in this file assigns it; the destructor requests a stop of the effect it refers to,
     * if any (name inferred). */
    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Update sets it when it requests StageAction::Goal, and does nothing more while it is set
     * (name inferred). */
    /* 0x18 */ u8 m_goalRequested;
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_DESTROY, 0x2C);

class HeavyDog0410ModeCtrlUnit_ATK_ROCKET : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_ATK_ROCKET(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_heavyDog0410Param->m_launchers[m_heavyDog0410Param->m_selectedLauncher].fireRequested = 1;
    }

    virtual ~HeavyDog0410ModeCtrlUnit_ATK_ROCKET() {}

    virtual bool Update(float arg) {
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_ATK_ROCKET, 0x20);

class HeavyDog0410ModeCtrlUnit_ATK_BARRIER : public HeavyDog0410CtrlUnit {
  public:
    /* Values stored in m_state (names inferred from Update; m_state stays s32 because the PS2
     * release accesses it as a four-byte word). */
    enum State { STATE_WAIT = 0, STATE_ACTIVE = 1 };

    HeavyDog0410ModeCtrlUnit_ATK_BARRIER(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_heavyDog0410Param->m_moveStopped = 0;
        m_heavyDog0410Param->m_turnStopped = 1;
        m_timer = 0.0f;
        MessageManager::Instance()->EntryMessage(229, 0, 0, 0);
        m_heavyDog0410Param->m_energy = m_heavyDog0410Param->m_maxEnergy + 1.0f;
        m_state = STATE_WAIT;
    }

    virtual ~HeavyDog0410ModeCtrlUnit_ATK_BARRIER() {
        m_heavyDog0410Param->m_energy = 0.0f;
    }

    virtual bool Update(float arg) {
        m_heavyDog0410Param->m_destination = m_heavyDog0410Param->m_charInfo->m_position;
        m_timer += arg;

        switch (m_state) {
        case STATE_WAIT:
            if (m_timer > 1.5f && m_heavyDog0410Param->m_velocity.Length() <
                                      m_heavyDog0410Param->m_params.moveSpeedThreshold) {
                Vector3 position(m_heavyDog0410Param->m_charInfo->m_position);
                if (m_heavyDog0410Param->m_playerPosition.y > 40.0f) {
                    position.y = 0.5f * m_heavyDog0410Param->m_params.barrierHeight + 40.0f;
                } else {
                    position.y = 0.5f * m_heavyDog0410Param->m_params.barrierHeight;
                }
                m_heavyDog0410Param->AddCtrlUnit(
                    new HeavyDogCtrlUnit_Barrier(m_heavyDog0410Param, &position, true));
                m_heavyDog0410Param->m_energy = -1.0f;
                m_state = STATE_ACTIVE;
                m_timer = 0.0f;
            }
            break;
        case STATE_ACTIVE:
            m_heavyDog0410Param->m_travelDistance = 0.0f;
            if (m_timer > m_heavyDog0410Param->m_params.barrierDuration) {
                MessageManager::Instance()->EntryMessage(227, 0, 0, 0);
                m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
            }
            break;
        }
        return false;
    }

    /* 0x10 */ s32 m_state; /* current state (State; name inferred) */
    /* Update adds its argument to it and compares the sum with 1.5 and m_params.barrierDuration; it
     * restarts from 0 when the state changes to STATE_ACTIVE (name inferred). */
    /* 0x14 */ float m_timer;
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_ATK_BARRIER, 0x28);

class HeavyDog0410ModeCtrlUnit_ATK_MINE : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_ATK_MINE(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        /* The mine's arguments (local names inferred): arg1 is nodePosition4500, the translation
         * of the motion's node 4500; arg3 is minePoint, the point m_mineTargetDistance from node
         * 4010's translation towards m_playerPosition; arg2 is mineVector, the horizontal
         * direction from node 4010 towards m_playerPosition scaled by m_mineHorizontalSpeed, with
         * m_mineVerticalSpeed as its y, plus m_velocity. Vector3::Normalized gives the zero vector
         * for a difference shorter than 1e-6, so minePoint is then node 4010's translation and
         * mineVector has no horizontal part before m_velocity is added. */
        Matrix34 matrix;
        MotionTransform *transform = stMtnGetNodeTransform(m_heavyDog0410Param->m_motion, 4500);
        MotionMatrixToMatrix34(&matrix, &transform->matrix);
        Vector3 nodePosition4500 = GetTranslation(&matrix);
        transform = stMtnGetNodeTransform(m_heavyDog0410Param->m_motion, 4010);
        MotionMatrixToMatrix34(&matrix, &transform->matrix);
        Vector3 nodePosition4010 = GetTranslation(&matrix);
        Vector3 minePoint = m_heavyDog0410Param->m_playerPosition - nodePosition4010;
        minePoint =
            minePoint.Normalized() * m_heavyDog0410Param->m_mineTargetDistance + nodePosition4010;
        Vector3 mineVector = m_heavyDog0410Param->m_playerPosition - nodePosition4010;
        mineVector.y = 0.0f;
        mineVector = mineVector.Normalized() * m_heavyDog0410Param->m_mineHorizontalSpeed;
        mineVector.y = m_heavyDog0410Param->m_mineVerticalSpeed;
        mineVector += m_heavyDog0410Param->m_velocity;
        m_heavyDog0410Param->AddCtrlUnit(new HeavyDog0410CtrlUnit_Mine(
            m_heavyDog0410Param, &nodePosition4500, &mineVector, &minePoint));
    }

    virtual ~HeavyDog0410ModeCtrlUnit_ATK_MINE() {}

    virtual bool Update(float arg) {
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_ATK_MINE, 0x20);

class HeavyDog0410ModeCtrlUnit_MOVETEST : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_MOVETEST(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {}
    virtual ~HeavyDog0410ModeCtrlUnit_MOVETEST() {}

    virtual bool Update(float arg) {
        m_heavyDog0410Param->m_destination = m_heavyDog0410Param->m_targetPosition;
        m_heavyDog0410Param->m_destination.y = 0.0f;
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_MOVETEST, 0x20);

#endif
