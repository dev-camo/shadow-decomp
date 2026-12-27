#ifndef GAME_BLACKBULL0210MODECTRLUNIT_H
#define GAME_BLACKBULL0210MODECTRLUNIT_H

#include "Game/BlackBull0210CtrlUnit.h"
#include "Game/BlackBullCtrlUnit.h"
#include "Game/BossCtrlUnit.h"
#include "Game/CsdOneShot.h"
#include "Game/EffectElement.h"
#include "Game/SharedConstants.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/SetControl.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"
#include "Game/UnkManager_80109D64.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <cmath>

/* The units that the BLACK_BULL_0210 boss's mode unit (BlackBull0210ModeCtrlUnit, declared in
 * BlackBull0210CtrlUnit.h) creates, one for each mode (class names and bases from RTTI). As for
 * the other bosses, a unit requests the next mode by storing it in BossVarParam::field_0x14, and
 * BlackBull0210ModeCtrlUnit::CreateUnit maps it to a unit: 1 EDIT, 3 CHASE, 4 ESCAPE, 5 DIZZY,
 * 6 GET_COMBO, 7 GET_ATK, 8 BELOW_HALF, 9 DEATH, 10 ATK_BREATH, 11 ATK_WAVERING,
 * 13 ATK_CLOSERANGE, 14 START, 15 MOVETEST, and WAIT for any other value. The mode units'
 * constructors are inline: the copies the linker keeps are those of BlackBull0210ModeCtrlUnit.cpp,
 * which follow CreateUnit. */

/* Eight points on a square around the origin (x and z of 0 or +-680, y 0), indexed by the angle
 * around the origin in steps of 45 degrees starting from +z; defined in
 * BlackBull0210ModeCtrlUnit.cpp. WAIT, CHASE and ESCAPE store the index in the variables'
 * m_waypointIndex and copy the point to m_goalPosition, with the height of m_homePosition. */
extern Vector3 lbl_80583CC8[8];

/* Picks the point opposite the boss's current angle (m_orbitAngle), or, at or below half health,
 * the corner of the quarter it is in, and resets the counter that GET_COMBO and GET_ATK compare
 * (m_comboHits). Update counts m_waitTimer down. */
class BlackBull0210ModeCtrlUnit_WAIT : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_WAIT(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param), m_waitTimer(0.0f) {
        m_blackBull0210Param->m_moveStopped = 0;
        m_blackBull0210Param->m_turnStopped = 0;
        m_blackBull0210Param->m_faceVelocity = 0;
        m_blackBull0210Param->field_0x18 = 0;
        m_blackBull0210Param->m_comboHits = 0;
        if (!m_blackBull0210Param->m_skipWaitDelay) {
            m_waitTimer = m_blackBull0210Param->m_params.waitTime;
        }
        m_blackBull0210Param->m_skipWaitDelay = 0;

        int point;
        if (m_blackBull0210Param->field_0x24 / m_blackBull0210Param->field_0x8 <= 0.5f) {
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
        m_blackBull0210Param->m_goalPosition = lbl_80583CC8[point];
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
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 5);
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
    }
    virtual ~BlackBull0210ModeCtrlUnit_EDIT();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_EDIT, 0x20);

/* CHASE and ESCAPE move the point index one step (two at a corner at or below half health) in the
 * direction of the turn from the boss's angle to m_targetOrbitAngle, CHASE with the turn and ESCAPE
 * against it, starting from the stored index or, when there is none (-1), from the point
 * opposite the boss. They also end the event that WAIT started (m_activeEventId). */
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
        if (m_blackBull0210Param->field_0x24 / m_blackBull0210Param->field_0x8 <= 0.5f) {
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
        m_blackBull0210Param->m_goalPosition = lbl_80583CC8[point];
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
        if (m_blackBull0210Param->field_0x24 / m_blackBull0210Param->field_0x8 <= 0.5f) {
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
        m_blackBull0210Param->m_goalPosition = lbl_80583CC8[point];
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
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 13);
        stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 10.0f);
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
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 5);
        stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 10.0f);
    }
    virtual ~BlackBull0210ModeCtrlUnit_GET_COMBO();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_GET_COMBO, 0x20);

/* Starts motion 6 from its first frame, blending into it unless it is already playing, and
 * counts the hit in m_comboHits. */
class BlackBull0210ModeCtrlUnit_GET_ATK : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_GET_ATK(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        u16 motionId = m_blackBull0210Param->field_0x44 + 6;
        u16 current = stMtnGetMotionId(m_blackBull0210Param->field_0x3C, 0);
        if (motionId != current) {
            stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_PARA,
                                        -1, -1);
            stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                     m_blackBull0210Param->field_0x44 + 6);
            stMtnRequestBlendRatio(m_blackBull0210Param->field_0x3C, 0, 0.0f);
            stMtnRequestNodeBlendRatio(m_blackBull0210Param->field_0x3C, 0, 5010, 0.0f, 1.0f);
        } else {
            stMtnRequestCurrentFrame(m_blackBull0210Param->field_0x3C, 0, 0.0f);
        }
        m_blackBull0210Param->field_0x18 = 1;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->m_comboHits++;
        //! @bug m_time is not set here, but Update adds to it while the variables' field_0x18
        //! is set, which this constructor does: the first updates add the frame time to whatever
        //! the allocation held.
#ifndef SHADOW_MATCHING
        m_time = 0.0f;
#endif
    }
    virtual ~BlackBull0210ModeCtrlUnit_GET_ATK();
    virtual bool Update(float arg);

    /* The time since the mode started, counted while the variables' field_0x18 is set (name
     * inferred). */
    /* 0x10 */ float m_time;
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_GET_ATK, 0x24);

class BlackBull0210ModeCtrlUnit_BELOW_HALF : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_BELOW_HALF(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 20.0f);
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 1);
        m_blackBull0210Param->field_0x18 = 1;
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->AddCtrlUnit(
            new BossCtrlUnit_PlayCameraMotion(m_blackBull0210Param, 7, 0.0f, 0.0f));
        m_blackBull0210Param->field_0x1A = 0;
        fn_8034DF48(12, -2);
    }
    virtual ~BlackBull0210ModeCtrlUnit_BELOW_HALF();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_BELOW_HALF, 0x20);

class BlackBull0210ModeCtrlUnit_DEATH : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_DEATH(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param), m_goalRequested(0) {
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 2);
        m_blackBull0210Param->m_charInfo->m_position.y = 80.0f;
        m_blackBull0210Param->field_0x18 = 1;
        m_blackBull0210Param->m_eyeTrackEnabled = 0;
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->AddCtrlUnit(
            new BossCtrlUnit_PlayCameraMotion(m_blackBull0210Param, 8, 0.0f, 0.0f));
        m_blackBull0210Param->field_0x1A = 0;
        m_blackBull0210Param->m_motionAttribute = 0;
        UnkManager_80109D64::Instance()->EntryMessage(167, 2, 0, 0);
        fn_8034DF48(7, -2);
    }
    virtual ~BlackBull0210ModeCtrlUnit_DEATH();
    virtual bool Update(float arg);

    /* Effect created when m_motionAttribute is set; the destructor requests its stop (name
     * inferred). */
    /* 0x10 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Update sets it when calling fn_80175EEC, and skips the call while set (name inferred). */
    /* 0x18 */ u8 m_goalRequested;
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_DEATH, 0x2C);

class BlackBull0210ModeCtrlUnit_ATK_BREATH : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_ATK_BREATH(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 3);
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
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 4);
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
        stMtnPrepareBlendWithTarget(m_blackBull0210Param->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                    -1);
        stMtnRequestBlendFrame(m_blackBull0210Param->field_0x3C, 0, 10.0f);
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 4);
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
        stMtnRequestSingleMotion(m_blackBull0210Param->field_0x3C,
                                 m_blackBull0210Param->field_0x44 + 10);
        m_blackBull0210Param->field_0x18 = 1;
        m_blackBull0210Param->m_neckTrackEnabled = 0;
        m_blackBull0210Param->m_moveStopped = 1;
        m_blackBull0210Param->m_turnStopped = 1;
        m_blackBull0210Param->AddCtrlUnit(
            new BossCtrlUnit_PlayCameraMotion(m_blackBull0210Param, 6, 0.0f, 0.0f));
        m_blackBull0210Param->field_0x1A = 0;
        UnkManager_80109D64::Instance()->EntryMessage(164, 0, 0, 0);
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
