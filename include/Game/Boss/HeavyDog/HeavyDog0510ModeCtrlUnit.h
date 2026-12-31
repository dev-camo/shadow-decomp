#ifndef GAME_BOSS_HEAVYDOG_HEAVYDOG0510MODECTRLUNIT_H
#define GAME_BOSS_HEAVYDOG_HEAVYDOG0510MODECTRLUNIT_H

#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/GameInfo/CsdOneShot.h"
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/Boss/HeavyDog/HeavyDog0510CtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDog0510VarParam.h"
#include "Game/Boss/HeavyDog/HeavyDogCtrlUnit.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Math/Random.h"
#include "Game/Common/MessageManager.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The mode units of the HEAVY_DOG_0510 boss (class names and bases from RTTI): the units that
 * HeavyDog0510ModeCtrlUnit::CreateUnit (HeavyDog0510ModeCtrlUnit.cpp) creates for the mode in
 * BossVarParam::m_mode. Their Update bodies request the next mode by storing its number in
 * BossVarParam::m_nextMode, which BossModeCtrlUnit::Update moves to m_mode and passes to
 * CreateUnit (see BossVarParam). The number selects a CreateUnit case or the default: MODE_WAIT,
 * which several units request, has no case and gives WAIT. All their methods are inline; the
 * linker keeps the copies and vtables of that file.
 * The meanings of the modes are unknown beyond the class names, and the behaviour descriptions
 * below are inferred. */

class HeavyDog0510ModeCtrlUnit_WAIT : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_WAIT(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        m_heavyDog0510Param->m_moveStopped = 0;
        m_heavyDog0510Param->m_turnStopped = 0;
    }

    virtual ~HeavyDog0510ModeCtrlUnit_WAIT() {}

    virtual bool Update(float arg) {
        if (m_heavyDog0510Param->m_energy >= m_heavyDog0510Param->m_maxEnergy) {
            m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_CHASE;
        } else {
            m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_ESCAPE;
        }
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_WAIT, 0x20);

class HeavyDog0510ModeCtrlUnit_EDIT : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_EDIT(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        m_heavyDog0510Param->m_moveStopped = 1;
    }

    virtual ~HeavyDog0510ModeCtrlUnit_EDIT() {
        m_heavyDog0510Param->m_moveStopped = 0;
    }

    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_EDIT, 0x20);

class HeavyDog0510ModeCtrlUnit_CHASE : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_CHASE(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        m_heavyDog0510Param->m_moveStopped = 0;
        m_heavyDog0510Param->m_turnStopped = 0;
        m_timer = 0.0f;
        m_bombCount = 0;
    }

    virtual ~HeavyDog0510ModeCtrlUnit_CHASE() {}

    virtual bool Update(float arg) {
        m_timer += arg;

        m_heavyDog0510Param->m_destination.y = m_heavyDog0510Param->m_targetPosition.y;
        if (m_heavyDog0510Param->m_destination.y < 0.0f) {
            m_heavyDog0510Param->m_destination.y = 0.0f;
        } else if (m_heavyDog0510Param->m_destination.y > 200.0f) {
            m_heavyDog0510Param->m_destination.y = 200.0f;
        }

        if (m_heavyDog0510Param->m_targetPosition.Length() < 10.0f) {
            m_heavyDog0510Param->m_destOrbitAngle = m_heavyDog0510Param->m_targetOrbitAngle + g_pi;
        } else {
            m_heavyDog0510Param->m_destOrbitAngle = m_heavyDog0510Param->m_targetOrbitAngle;
        }

        if (m_heavyDog0510Param->m_targetDistance <
                m_heavyDog0510Param->m_params.barrierRadius - 30.0f &&
            m_heavyDog0510Param->m_targetHeightDiff <
                m_heavyDog0510Param->m_params.arrivalDistance) {
            m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_ATK_BARRIER;
        }

        if (m_heavyDog0510Param->m_targetPosition.y < -52.0f) {
            if (m_timer > m_heavyDog0510Param->m_bombInterval) {
                /* The same bomb as in HeavyDog0510ModeCtrlUnit_ATK_MINE's constructor. */
                Matrix34 matrix;
                MotionTransform *transform =
                    stMtnGetNodeTransform(m_heavyDog0510Param->m_motion, 0x1194);

                MotionMatrixToMatrix34(&matrix, &transform->matrix);
                Vector3 position(GetTranslation(&matrix));
                Vector3 velocity(g_zeroVector - m_heavyDog0510Param->m_charInfo->m_position);
                velocity.y = 0.0f;
                velocity = velocity.Normalized() * m_heavyDog0510Param->m_bombSpeed;

                Vector3 offset(m_heavyDog0510Param->m_bombSpread * RandomFloat(), 0.0f, 0.0f);
                matrix = g_identityMatrix;
                matrix.RotateY(g_pi * RandomFloat());
                offset = matrix.TransformPoint(offset);
                velocity += offset;

                m_heavyDog0510Param->AddCtrlUnit(
                    new HeavyDog0510CtrlUnit_Bomb(m_heavyDog0510Param, &position, &velocity));

                if (++m_bombCount >= m_heavyDog0510Param->m_bombBatchCount) {
                    m_bombCount = 0;
                    m_timer = 0.0f;
                } else {
                    m_timer = m_heavyDog0510Param->m_bombInterval - 0.1f;
                }
            }
        } else {
            m_heavyDog0510Param->m_launchers[m_heavyDog0510Param->m_selectedLauncher]
                .fireRequested = 1;
        }
        return false;
    }

    /* 0x10 */ float m_timer; /* cleared by the constructor; Update adds its argument (inferred) */
    /* Cleared by the constructor (name inferred). Update's count of bomb creation attempts in the
     * current batch: incremented after each attempt, even when Bomb allocation fails, and cleared
     * (with m_timer) when it reaches or exceeds m_bombBatchCount. */
    /* 0x14 */ s32 m_bombCount;
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_CHASE, 0x28);

class HeavyDog0510ModeCtrlUnit_ESCAPE : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_ESCAPE(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        m_heavyDog0510Param->m_moveStopped = 0;
        m_heavyDog0510Param->m_turnStopped = 0;
        m_heavyDog0510Param->m_destOrbitAngle = m_heavyDog0510Param->m_targetOrbitAngle + g_pi;
        m_heavyDog0510Param->m_damaged = 0;
        m_timer = 0.0f;
        m_bombCount = 0;
    }

    virtual ~HeavyDog0510ModeCtrlUnit_ESCAPE() {}

    virtual bool Update(float arg) {
        m_timer += arg;

        m_heavyDog0510Param->m_destination.y = m_heavyDog0510Param->m_targetPosition.y;
        if (m_heavyDog0510Param->m_destination.y < 0.0f) {
            m_heavyDog0510Param->m_destination.y = 0.0f;
        } else if (m_heavyDog0510Param->m_destination.y > 180.0f) {
            m_heavyDog0510Param->m_destination.y = 180.0f;
        }

        if (m_heavyDog0510Param->m_damaged) {
            m_heavyDog0510Param->m_destOrbitAngle = m_heavyDog0510Param->m_targetOrbitAngle + g_pi;
            m_heavyDog0510Param->m_damaged = 0;
        }

        if (m_heavyDog0510Param->m_energy >= m_heavyDog0510Param->m_maxEnergy) {
            m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
            MessageManager::Instance()->EntryMessage(0xF1, 0, 0, 0);
        }

        if (m_heavyDog0510Param->m_targetPosition.y < -52.0f) {
            if (m_timer > m_heavyDog0510Param->m_bombInterval) {
                /* The same bomb as in HeavyDog0510ModeCtrlUnit_ATK_MINE's constructor. */
                Matrix34 matrix;
                MotionTransform *transform =
                    stMtnGetNodeTransform(m_heavyDog0510Param->m_motion, 0x1194);

                MotionMatrixToMatrix34(&matrix, &transform->matrix);
                Vector3 position(GetTranslation(&matrix));
                Vector3 velocity(g_zeroVector - m_heavyDog0510Param->m_charInfo->m_position);
                velocity.y = 0.0f;
                velocity = velocity.Normalized() * m_heavyDog0510Param->m_bombSpeed;

                Vector3 offset(m_heavyDog0510Param->m_bombSpread * RandomFloat(), 0.0f, 0.0f);
                matrix = g_identityMatrix;
                matrix.RotateY(g_pi * RandomFloat());
                offset = matrix.TransformPoint(offset);
                velocity += offset;

                m_heavyDog0510Param->AddCtrlUnit(
                    new HeavyDog0510CtrlUnit_Bomb(m_heavyDog0510Param, &position, &velocity));

                if (++m_bombCount >= m_heavyDog0510Param->m_bombBatchCount) {
                    m_bombCount = 0;
                    m_timer = 0.0f;
                } else {
                    m_timer = m_heavyDog0510Param->m_bombInterval - 0.1f;
                }
            }
        } else {
            m_heavyDog0510Param->m_launchers[m_heavyDog0510Param->m_selectedLauncher]
                .fireRequested = 1;
        }
        return false;
    }

    /* 0x10 */ float m_timer;   /* as in HeavyDog0510ModeCtrlUnit_CHASE (name inferred) */
    /* 0x14 */ s32 m_bombCount; /* as in HeavyDog0510ModeCtrlUnit_CHASE (name inferred) */
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_ESCAPE, 0x28);

class HeavyDog0510ModeCtrlUnit_GET_ATK : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_GET_ATK(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        m_heavyDog0510Param->m_damageDisabled = 1;
        m_heavyDog0510Param->m_moveStopped = 1;
        m_heavyDog0510Param->m_comboHits++;
        m_timer = 0.0f;
    }

    virtual ~HeavyDog0510ModeCtrlUnit_GET_ATK() {
        m_heavyDog0510Param->m_damageDisabled = 0;
    }

    virtual bool Update(float arg) {
        if (m_heavyDog0510Param->m_damageDisabled) {
            m_timer += g_gameState.frameTime.play.time;
            if (m_timer > m_heavyDog0510Param->m_params.hitInvincibleTime) {
                m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
            }
        }
        return false;
    }

    /* Cleared by the constructor; Update adds g_gameState.frameTime.play.time while
     * BossVarParam::m_damageDisabled is set (name inferred). */
    /* 0x10 */ float m_timer;
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_GET_ATK, 0x24);

class HeavyDog0510ModeCtrlUnit_START : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_START(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        stMtnRequestSingleMotion(m_heavyDog0510Param->m_motion,
                                 m_heavyDog0510Param->m_motionIdBase +
                                     HeavyDog0510Motion::BOSSHEAVYDOG0510_START);
        m_heavyDog0510Param->m_charInfo->m_position = g_zeroVector;
        m_heavyDog0510Param->m_charInfo->m_rotation = g_zeroRotation;
        m_heavyDog0510Param->m_damageDisabled = 1;
        m_heavyDog0510Param->m_moveStopped = 1;
        m_heavyDog0510Param->m_turnStopped = 1;
        m_heavyDog0510Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_heavyDog0510Param, HeavyDog0510File::CAM_HEAVYDOG0510_START_CAMERA1_SNB, 0.0f, 0.0f,
            &g_zeroVector, &g_zeroRotation));
        m_heavyDog0510Param->m_battleActive = 0;
        MessageManager::Instance()->EntryMessage(0xEC, 0, 0, 0);
        CreateCsdOneShot("CsdFiles/BChara_BFalcon", "bchara", "open");
    }

    virtual ~HeavyDog0510ModeCtrlUnit_START() {
        stMtnPrepareBlendWithTarget(m_heavyDog0510Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_heavyDog0510Param->m_motion, 0, 20.0f);
        stMtnRequestSingleMotion(m_heavyDog0510Param->m_motion,
                                 m_heavyDog0510Param->m_motionIdBase +
                                     HeavyDog0510Motion::BOSSHEAVYDOG0510);
        m_heavyDog0510Param->m_damageDisabled = 0;
        m_heavyDog0510Param->m_battleActive = 1;
    }

    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_heavyDog0510Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_START, 0x20);

class HeavyDog0510ModeCtrlUnit_BELOW_HALF : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_BELOW_HALF(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        stMtnRequestSingleMotion(m_heavyDog0510Param->m_motion,
                                 m_heavyDog0510Param->m_motionIdBase +
                                     HeavyDog0510Motion::BOSSHEAVYDOG0510_DAMAGE);
        m_heavyDog0510Param->m_damageDisabled = 1;
        m_heavyDog0510Param->m_moveStopped = 1;
        m_heavyDog0510Param->m_turnStopped = 1;
        m_heavyDog0510Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_heavyDog0510Param, HeavyDog0510File::CAM_HEAVYDOG0510_DAMAGE_CAMERA1_SNB, 0.0f,
            0.0f));
        m_heavyDog0510Param->m_battleActive = 0;
        MessageManager::Instance()->EntryMessage(0xEE, 0, 0, 0);
        Vibration::Start(12, Vibration::PAD_ALL);
    }

    virtual ~HeavyDog0510ModeCtrlUnit_BELOW_HALF() {
        stMtnPrepareBlendWithTarget(m_heavyDog0510Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_heavyDog0510Param->m_motion, 0, 40.0f);
        stMtnRequestSingleMotion(m_heavyDog0510Param->m_motion,
                                 m_heavyDog0510Param->m_motionIdBase +
                                     HeavyDog0510Motion::BOSSHEAVYDOG0510);
        m_heavyDog0510Param->m_damageDisabled = 0;
        m_heavyDog0510Param->m_battleActive = 1;
    }

    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_heavyDog0510Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_BELOW_HALF, 0x20);

class HeavyDog0510ModeCtrlUnit_DESTROY : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_DESTROY(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        m_goalRequested = false;
        stMtnRequestSingleMotion(m_heavyDog0510Param->m_motion,
                                 m_heavyDog0510Param->m_motionIdBase +
                                     HeavyDog0510Motion::BOSSHEAVYDOG0510_END);
        m_heavyDog0510Param->m_charInfo->m_position = g_zeroVector;
        m_heavyDog0510Param->m_charInfo->m_rotation = g_zeroRotation;
        m_heavyDog0510Param->m_damageDisabled = 1;
        m_heavyDog0510Param->m_moveStopped = 1;
        m_heavyDog0510Param->m_turnStopped = 1;
        m_heavyDog0510Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_heavyDog0510Param, HeavyDog0510File::CAM_HEAVYDOG0510_END_CAMERA1_SNB, 0.0f, 0.0f,
            &g_zeroVector, &g_zeroRotation));
        m_heavyDog0510Param->m_battleActive = 0;
        MessageManager::Instance()->EntryMessage(0xEF, 0, 0, 0);
        m_heavyDog0510Param->AddCtrlUnit(new HeavyDogCtrlUnit_DestroyEffect(m_heavyDog0510Param));
        Vibration::Start(7, Vibration::PAD_ALL);
    }

    virtual ~HeavyDog0510ModeCtrlUnit_DESTROY() {}

    virtual bool Update(float arg) {
        if (!m_goalRequested) {
            MotionRange range;

            stMtnGetRange(m_heavyDog0510Param->m_motion, 0, &range);
            if (range.currentFrame > range.endFrame - 60.0f) {
                StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
                m_goalRequested = true;
            }
        }
        return false;
    }

    /* Cleared by the constructor; set when Update requests StageAction::Goal (name inferred). */
    /* 0x10 */ bool m_goalRequested;
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_DESTROY, 0x24);

class HeavyDog0510ModeCtrlUnit_ATK_ROCKET : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_ATK_ROCKET(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        m_heavyDog0510Param->m_launchers[m_heavyDog0510Param->m_selectedLauncher].fireRequested = 1;
    }

    virtual ~HeavyDog0510ModeCtrlUnit_ATK_ROCKET() {}

    virtual bool Update(float arg) {
        m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_ATK_ROCKET, 0x20);

class HeavyDog0510ModeCtrlUnit_ATK_BARRIER : public HeavyDog0510CtrlUnit {
  public:
    /* Values stored in m_state (names inferred from Update; m_state stays s32 because the PS2
     * release accesses it as a four-byte word). */
    enum State { STATE_WAIT = 0, STATE_ACTIVE = 1 };

    HeavyDog0510ModeCtrlUnit_ATK_BARRIER(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        m_heavyDog0510Param->m_moveStopped = 0;
        m_heavyDog0510Param->m_turnStopped = 1;
        m_timer = 0.0f;
        MessageManager::Instance()->EntryMessage(0xF2, 0, 0, 0);
        m_heavyDog0510Param->m_energy = m_heavyDog0510Param->m_maxEnergy + 1.0f;
        m_state = STATE_WAIT;
    }

    virtual ~HeavyDog0510ModeCtrlUnit_ATK_BARRIER() {
        m_heavyDog0510Param->m_energy = 0.0f;
    }

    virtual bool Update(float arg) {
        m_heavyDog0510Param->m_destination.y = m_heavyDog0510Param->m_charInfo->m_position.y;
        m_heavyDog0510Param->m_destOrbitAngle = m_heavyDog0510Param->m_orbitAngle;
        m_timer += arg;

        switch (m_state) {
        case STATE_WAIT:
            if (m_timer > 1.5f && m_heavyDog0510Param->m_velocity.Length() <
                                      m_heavyDog0510Param->m_params.moveSpeedThreshold) {
                Vector3 position(m_heavyDog0510Param->m_charInfo->m_position);
                position.y += 0.5f * m_heavyDog0510Param->m_params.barrierHeight;
                m_heavyDog0510Param->AddCtrlUnit(
                    new HeavyDogCtrlUnit_Barrier(m_heavyDog0510Param, &position, false));
                m_heavyDog0510Param->m_energy = -1.0f;
                m_state = STATE_ACTIVE;
                m_timer = 0.0f;
            }
            break;
        case STATE_ACTIVE:
            if (m_timer > m_heavyDog0510Param->m_params.barrierDuration) {
                MessageManager::Instance()->EntryMessage(0xF0, 0, 0, 0);
                m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
            }
            break;
        }
        return false;
    }

    /* 0x10 */ float m_timer; /* cleared by the constructor; Update adds its argument (inferred) */
    /* 0x14 */ s32 m_state;   /* current state (State); cleared to STATE_WAIT (inferred) */
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_ATK_BARRIER, 0x28);

class HeavyDog0510ModeCtrlUnit_ATK_MINE : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_ATK_MINE(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
        /* Creates a HeavyDog0510CtrlUnit_Bomb and hands it to AddCtrlUnit (as null when the
         * allocation fails). Its position is the translation of the matrix that
         * MotionMatrixToMatrix34 makes from the transform of node 0x1194 of the boss's motion. Its
         * velocity (name inferred) is the direction from the boss's position to the origin without
         * the y component, normalised by Vector3::Normalized and scaled by m_bombSpeed, plus
         * (m_bombSpread times a random factor, 0, 0) turned about the y axis by pi times another
         * random factor (behaviour inferred). HeavyDog0510ModeCtrlUnit_CHASE and
         * HeavyDog0510ModeCtrlUnit_ESCAPE repeat these statements: an inline function holding them
         * is not expanded, as it calls other inline functions, whereas the original has the code in
         * place in all three functions. */
        Matrix34 matrix;
        MotionTransform *transform = stMtnGetNodeTransform(m_heavyDog0510Param->m_motion, 0x1194);

        MotionMatrixToMatrix34(&matrix, &transform->matrix);
        Vector3 position(GetTranslation(&matrix));
        Vector3 velocity(g_zeroVector - m_heavyDog0510Param->m_charInfo->m_position);
        velocity.y = 0.0f;
        velocity = velocity.Normalized() * m_heavyDog0510Param->m_bombSpeed;

        Vector3 offset(m_heavyDog0510Param->m_bombSpread * RandomFloat(), 0.0f, 0.0f);
        matrix = g_identityMatrix;
        matrix.RotateY(g_pi * RandomFloat());
        offset = matrix.TransformPoint(offset);
        velocity += offset;

        m_heavyDog0510Param->AddCtrlUnit(
            new HeavyDog0510CtrlUnit_Bomb(m_heavyDog0510Param, &position, &velocity));
    }

    virtual ~HeavyDog0510ModeCtrlUnit_ATK_MINE() {}

    virtual bool Update(float arg) {
        m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_ATK_MINE, 0x20);

class HeavyDog0510ModeCtrlUnit_MOVETEST : public HeavyDog0510CtrlUnit {
  public:
    HeavyDog0510ModeCtrlUnit_MOVETEST(HeavyDog0510VarParam *param)
        : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {}

    virtual ~HeavyDog0510ModeCtrlUnit_MOVETEST() {}

    virtual bool Update(float arg) {
        m_heavyDog0510Param->m_destination.y = m_heavyDog0510Param->m_targetPosition.y;
        m_heavyDog0510Param->m_destOrbitAngle = m_heavyDog0510Param->m_targetOrbitAngle;
        m_heavyDog0510Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(HeavyDog0510ModeCtrlUnit_MOVETEST, 0x20);

#endif
