#ifndef GAME_BOSS_BLACKBULL_BLACKBULL0210MODECTRLUNIT_H
#define GAME_BOSS_BLACKBULL_BLACKBULL0210MODECTRLUNIT_H

#include "Game/Boss/BlackBull/BlackBull0210CtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBullCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/GameInfo/CsdOneShot.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Gadget/Common/SetControl.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Common/MessageManager.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <cmath>

/* The units that the BLACK_BULL_0210 boss's mode unit (BlackBull0210ModeCtrlUnit, declared in
 * BlackBull0210CtrlUnit.h) creates, one for each mode (class names and bases from RTTI). As for
 * the other bosses, a unit requests the next mode by storing a BlackBullCtrlUnit::Mode value in
 * BossVarParam::m_nextMode, and BlackBull0210ModeCtrlUnit::CreateUnit maps it to a unit (WAIT for
 * MODE_NONE, MODE_WAIT, MODE_ATK_CHARGE, or any other unhandled value). The mode units'
 * constructors are inline: the copies the linker keeps are those of BlackBull0210ModeCtrlUnit.cpp,
 * which follow CreateUnit. */

/* Eight points on a square around the origin (x and z of 0 or +-680, y 0), indexed 0..7 in
 * 45-degree steps starting from +z toward +x, -z and -x; defined in BlackBull0210ModeCtrlUnit.cpp
 * (name inferred). WAIT, CHASE and ESCAPE store the index in the variables' m_waypointIndex and
 * copy the point to m_goalPosition, with the height of m_homePosition. */
extern const Vector3 g_blackBull0210Waypoints[8];

/* Above half health, rounds the boss's position angle around the origin (m_orbitAngle + g_pi,
 * starting from +z toward +x, since m_orbitAngle is the angle from the boss toward the origin) to
 * the nearest 45-degree waypoint index; at or below half health, picks the corner waypoint of the
 * boss's quadrant. Also resets the counter that GET_COMBO and GET_ATK compare (m_comboHits).
 * Update counts m_waitTimer down. */
class BlackBull0210ModeCtrlUnit_WAIT : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_WAIT(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param), m_waitTimer(0.0f) {
        m_blackBull0210Param->m_moveStopped = 0;
        m_blackBull0210Param->m_turnStopped = 0;
        m_blackBull0210Param->m_faceVelocity = 0;
        m_blackBull0210Param->m_damageDisabled = 0;
        m_blackBull0210Param->m_comboHits = 0;
        if (!m_blackBull0210Param->m_skipWaitDelay) {
            m_waitTimer = m_blackBull0210Param->m_params.waitTime;
        }
        m_blackBull0210Param->m_skipWaitDelay = 0;

        int point;
        if (m_blackBull0210Param->m_hp / m_blackBull0210Param->m_fullHp <= 0.5f) {
            /* The quarter the boss is in, then the corner point inside it. */
            point = static_cast<int>((m_blackBull0210Param->m_orbitAngle + g_pi) / (g_pi / 2.0f));
            point = point * 2 + 1;
        } else {
            point = static_cast<int>((m_blackBull0210Param->m_orbitAngle + 1.125f * g_pi) /
                                     (g_pi / 4.0f));
        }
        if (point < 0) {
            point += 8;
        } else if (point >= 8) {
            point -= 8;
        }
        m_blackBull0210Param->m_waypointIndex = point;
        m_blackBull0210Param->m_goalPosition = g_blackBull0210Waypoints[point];
        m_blackBull0210Param->m_goalPosition.y = m_blackBull0210Param->m_homePosition.y;
    }
    virtual ~BlackBull0210ModeCtrlUnit_WAIT();
    virtual bool Update(float arg);

    /* Set from m_params.waitTime unless m_skipWaitDelay is set (CHASE, ESCAPE, and START set it
     * when they request WAIT); Update subtracts the frame time, and only once it reaches 0 does it
     * request ATK_WAVERING or ATK_BREATH (ATK_CLOSERANGE does not wait for it; name inferred). */
    /* 0x10 */ float m_waitTimer;
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_WAIT, 0x24);

class BlackBull0210ModeCtrlUnit_EDIT : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_EDIT(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_FLY);
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
    }
    virtual ~BlackBull0210ModeCtrlUnit_EDIT();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_EDIT, 0x20);

/* CHASE and ESCAPE start from m_waypointIndex or, when it is -1, always from the 45-degree
 * rounded position angle (even at or below half health), then step the index by 1 in the
 * direction of the turn from m_orbitAngle to m_targetOrbitAngle (CHASE with the turn, ESCAPE
 * against it), or by 2 when at or below half health and the starting index equals the boss's
 * quadrant corner index. They also end the event that WAIT started (m_activeEventId). */
class BlackBull0210ModeCtrlUnit_CHASE : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_CHASE(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        m_blackBull0210Param->m_moveStopped = 0;
        m_blackBull0210Param->m_turnStopped = 0;
        m_blackBull0210Param->m_faceVelocity = 1;

        float turn = m_blackBull0210Param->m_targetOrbitAngle - m_blackBull0210Param->m_orbitAngle;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }

        int point;
        if (m_blackBull0210Param->m_waypointIndex != -1) {
            point = m_blackBull0210Param->m_waypointIndex;
        } else {
            point = static_cast<int>((m_blackBull0210Param->m_orbitAngle + 1.125f * g_pi) /
                                     (g_pi / 4.0f));
            if (point < 0) {
                point += 8;
            } else if (point >= 8) {
                point -= 8;
            }
        }
        if (m_blackBull0210Param->m_hp / m_blackBull0210Param->m_fullHp <= 0.5f) {
            int corner =
                static_cast<int>((m_blackBull0210Param->m_orbitAngle + g_pi) / (g_pi / 2.0f)) * 2 +
                1;
            if (corner < 0) {
                corner += 8;
            } else if (corner >= 8) {
                corner -= 8;
            }
            if (point != corner) {
                point += turn > 0.0f ? 1 : -1;
            } else {
                point += turn > 0.0f ? 2 : -2;
            }
        } else {
            point += turn > 0.0f ? 1 : -1;
        }
        if (point < 0) {
            point += 8;
        } else if (point >= 8) {
            point -= 8;
        }
        m_blackBull0210Param->m_waypointIndex = point;
        m_blackBull0210Param->m_goalPosition = g_blackBull0210Waypoints[point];
        m_blackBull0210Param->m_goalPosition.y = m_blackBull0210Param->m_homePosition.y;

        if (m_blackBull0210Param->m_activeEventId != -1) {
            SetControl::Sleep(m_blackBull0210Param->m_activeEventId);
            m_blackBull0210Param->m_activeEventId = -1;
        }
    }
    virtual ~BlackBull0210ModeCtrlUnit_CHASE();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_CHASE, 0x20);

class BlackBull0210ModeCtrlUnit_ESCAPE : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_ESCAPE(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        m_blackBull0210Param->m_moveStopped = 0;
        m_blackBull0210Param->m_turnStopped = 0;
        m_blackBull0210Param->m_faceVelocity = 1;
        m_blackBull0210Param->m_neckTrackEnabled = 0;

        float turn = m_blackBull0210Param->m_targetOrbitAngle - m_blackBull0210Param->m_orbitAngle;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }

        int point;
        if (m_blackBull0210Param->m_waypointIndex != -1) {
            point = m_blackBull0210Param->m_waypointIndex;
        } else {
            point = static_cast<int>((m_blackBull0210Param->m_orbitAngle + 1.125f * g_pi) /
                                     (g_pi / 4.0f));
            if (point < 0) {
                point += 8;
            } else if (point >= 8) {
                point -= 8;
            }
        }
        if (m_blackBull0210Param->m_hp / m_blackBull0210Param->m_fullHp <= 0.5f) {
            int corner =
                static_cast<int>((m_blackBull0210Param->m_orbitAngle + g_pi) / (g_pi / 2.0f)) * 2 +
                1;
            if (corner < 0) {
                corner += 8;
            } else if (corner >= 8) {
                corner -= 8;
            }
            if (point != corner) {
                point += turn > 0.0f ? -1 : 1;
            } else {
                point += turn > 0.0f ? -2 : 2;
            }
        } else {
            point += turn > 0.0f ? -1 : 1;
        }
        if (point < 0) {
            point += 8;
        } else if (point >= 8) {
            point -= 8;
        }
        m_blackBull0210Param->m_waypointIndex = point;
        m_blackBull0210Param->m_goalPosition = g_blackBull0210Waypoints[point];
        m_blackBull0210Param->m_goalPosition.y = m_blackBull0210Param->m_homePosition.y;

        if (m_blackBull0210Param->m_activeEventId != -1) {
            SetControl::Sleep(m_blackBull0210Param->m_activeEventId);
            m_blackBull0210Param->m_activeEventId = -1;
        }
    }
    virtual ~BlackBull0210ModeCtrlUnit_ESCAPE();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_ESCAPE, 0x20);

/* Adds the dizzy unit only when none is running (m_dizzyActive). */
class BlackBull0210ModeCtrlUnit_DIZZY : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_DIZZY(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_KO);
        stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 10.0f);
        if (!m_blackBull0210Param->m_dizzyActive) {
            m_blackBull0210Param->AddCtrlUnit(new BlackBullCtrlUnit_Dizzy(m_blackBull0210Param));
            m_blackBull0210Param->m_dizzyActive = 1;
            m_blackBull0210Param->m_dizzyFinished = 0;
        }
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
    }
    virtual ~BlackBull0210ModeCtrlUnit_DIZZY();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_DIZZY, 0x20);

class BlackBull0210ModeCtrlUnit_GET_COMBO : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_GET_COMBO(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 0;
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_FLY);
        stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 10.0f);
    }
    virtual ~BlackBull0210ModeCtrlUnit_GET_COMBO();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_GET_COMBO, 0x20);

/* Starts BKBOSS2C_HIT from its first frame, blending into it unless it is already playing, and
 * counts the hit in m_comboHits. */
class BlackBull0210ModeCtrlUnit_GET_ATK : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_GET_ATK(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        u16 motionId = m_blackBull0210Param->m_motionIdBase + BlackBull0210Motion::BKBOSS2C_HIT;
        u16 current = stMtnGetMotionId(m_blackBull0210Param->m_motion, 0);
        if (motionId != current) {
            stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_PARA, -1,
                                        -1);
            stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                     m_blackBull0210Param->m_motionIdBase +
                                         BlackBull0210Motion::BKBOSS2C_HIT);
            stMtnRequestBlendRatio(m_blackBull0210Param->m_motion, 0, 0.0f);
            stMtnRequestNodeBlendRatio(m_blackBull0210Param->m_motion, 0, 5010, 0.0f, 1.0f);
        } else {
            stMtnRequestCurrentFrame(m_blackBull0210Param->m_motion, 0, 0.0f);
        }
        m_blackBull0210Param->m_damageDisabled = 1;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->m_comboHits++;
        //! @bug m_time is not set here, but Update adds to it while the variables' m_damageDisabled
        //! is set, which this constructor does: the first updates add the frame time to whatever
        //! the allocation held.
#ifndef SHADOW_MATCHING
        m_time = 0.0f;
#endif
    }
    virtual ~BlackBull0210ModeCtrlUnit_GET_ATK();
    virtual bool Update(float arg);

    /* The time since the mode started, counted while the variables' m_damageDisabled is set (name
     * inferred). */
    /* 0x10 */ float m_time;
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_GET_ATK, 0x24);

class BlackBull0210ModeCtrlUnit_BELOW_HALF : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_BELOW_HALF(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 20.0f);
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_DAMAGE);
        m_blackBull0210Param->m_damageDisabled = 1;
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackBull0210Param, BlackBull0210File::CAM_BKBOSS_DAMAGE_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackBull0210Param->m_battleActive = 0;
        Vibration::Start(12, Vibration::PAD_ALL);
    }
    virtual ~BlackBull0210ModeCtrlUnit_BELOW_HALF();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_BELOW_HALF, 0x20);

class BlackBull0210ModeCtrlUnit_DEATH : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_DEATH(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param), m_goalRequested(0) {
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_DEAD);
        m_blackBull0210Param->m_charInfo->m_position.y = 80.0f;
        m_blackBull0210Param->m_damageDisabled = 1;
        m_blackBull0210Param->m_eyeTrackEnabled = 0;
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackBull0210Param, BlackBull0210File::CAM_BKBOSS_DEAD_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackBull0210Param->m_battleActive = 0;
        m_blackBull0210Param->m_motionAttribute = 0;
        MessageManager::Instance()->EntryMessage(167, 2, 0, 0);
        Vibration::Start(7, Vibration::PAD_ALL);
    }
    virtual ~BlackBull0210ModeCtrlUnit_DEATH();
    virtual bool Update(float arg);

    /* Effect created when m_motionAttribute is set; the destructor requests its stop (name
     * inferred). */
    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Update sets it when it requests StageAction::Goal, and requests nothing while it is set (name
     * inferred). */
    /* 0x18 */ u8 m_goalRequested;
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_DEATH, 0x2C);

class BlackBull0210ModeCtrlUnit_ATK_BREATH : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_ATK_BREATH(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_FIREA);
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->m_motionAttribute = 0;
    }
    virtual ~BlackBull0210ModeCtrlUnit_ATK_BREATH();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_ATK_BREATH, 0x20);

/* ATK_WAVERING and ATK_CLOSERANGE start the same motion; WAVERING also clears its shot count. */
class BlackBull0210ModeCtrlUnit_ATK_WAVERING : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_ATK_WAVERING(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_FIREB);
        m_blackBull0210Param->m_eyeTrackEnabled = 0;
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 0;
        m_shotCount = 0;
        m_blackBull0210Param->m_motionAttribute = 0;
    }
    virtual ~BlackBull0210ModeCtrlUnit_ATK_WAVERING();
    virtual bool Update(float arg);

    /* Fireballs fired so far; Update restarts the motion until reaching m_params.waveringShotCount
     * (name inferred). */
    /* 0x10 */ s32 m_shotCount;
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_ATK_WAVERING, 0x24);

class BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_FIREB);
        m_blackBull0210Param->m_eyeTrackEnabled = 0;
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 0;
        m_blackBull0210Param->m_motionAttribute = 0;
    }
    virtual ~BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE, 0x20);

class BlackBull0210ModeCtrlUnit_START : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_START(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                 m_blackBull0210Param->m_motionIdBase +
                                     BlackBull0210Motion::BKBOSS2C_START);
        m_blackBull0210Param->m_damageDisabled = 1;
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackBull0210Param, BlackBull0210File::CAM_BKBOSS_START_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackBull0210Param->m_battleActive = 0;
        MessageManager::Instance()->EntryMessage(164, 0, 0, 0);
        CreateCsdOneShot("CsdFiles/BChara_BBull", "bchara", "open");
        m_blackBull0210Param->m_motionAttribute = 0;
    }
    virtual ~BlackBull0210ModeCtrlUnit_START();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_START, 0x20);

class BlackBull0210ModeCtrlUnit_MOVETEST : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_MOVETEST(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {}
    virtual ~BlackBull0210ModeCtrlUnit_MOVETEST();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_MOVETEST, 0x20);

#endif
