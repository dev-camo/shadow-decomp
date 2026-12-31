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
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The units that HeavyDog0410ModeCtrlUnit (HeavyDog0410CtrlUnit.h) creates, one for each mode of
 * the HEAVY_DOG_0410 boss (class names and bases from RTTI). The units request the next mode by
 * storing it in BossVarParam::m_nextMode, which BossModeCtrlUnit::Update moves to m_mode and
 * passes to CreateUnit (see BossVarParam; the word "mode" is inferred from the class names). The
 * mode units' constructors are inline: the copies the linker keeps are those of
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
    virtual ~HeavyDog0410ModeCtrlUnit_WAIT();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_WAIT, 0x20);

class HeavyDog0410ModeCtrlUnit_EDIT : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_EDIT(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {
        m_heavyDog0410Param->m_moveStopped = 1;
        m_heavyDog0410Param->m_turnStopped = 1;
    }
    virtual ~HeavyDog0410ModeCtrlUnit_EDIT();
    virtual bool Update(float arg);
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
    virtual ~HeavyDog0410ModeCtrlUnit_CHASE();
    virtual bool Update(float arg);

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
    virtual ~HeavyDog0410ModeCtrlUnit_ESCAPE();
    virtual bool Update(float arg);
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
    virtual ~HeavyDog0410ModeCtrlUnit_GET_ATK();
    virtual bool Update(float arg);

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
    virtual ~HeavyDog0410ModeCtrlUnit_START();
    virtual bool Update(float arg);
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
    virtual ~HeavyDog0410ModeCtrlUnit_BELOW_HALF();
    virtual bool Update(float arg);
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
    virtual ~HeavyDog0410ModeCtrlUnit_DESTROY();
    virtual bool Update(float arg);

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
    virtual ~HeavyDog0410ModeCtrlUnit_ATK_ROCKET();
    virtual bool Update(float arg);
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
    virtual ~HeavyDog0410ModeCtrlUnit_ATK_BARRIER();
    virtual bool Update(float arg);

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
    virtual ~HeavyDog0410ModeCtrlUnit_ATK_MINE();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_ATK_MINE, 0x20);

class HeavyDog0410ModeCtrlUnit_MOVETEST : public HeavyDog0410CtrlUnit {
  public:
    HeavyDog0410ModeCtrlUnit_MOVETEST(HeavyDog0410VarParam *param)
        : BossCtrlUnit(param), HeavyDog0410CtrlUnit(param) {}
    virtual ~HeavyDog0410ModeCtrlUnit_MOVETEST();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(HeavyDog0410ModeCtrlUnit_MOVETEST, 0x20);

#endif
