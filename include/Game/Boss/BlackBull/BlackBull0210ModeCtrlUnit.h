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
#include "Game/Boss/BossEffectId.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Motion/MotionRange.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <cmath>

/* The units that the BLACK_BULL_0210 boss's mode unit (BlackBull0210ModeCtrlUnit, declared in
 * BlackBull0210CtrlUnit.h) creates, one for each mode (class names and bases from RTTI). As for the
 * other bosses, a unit requests the next mode by storing a BlackBullCtrlUnit::Mode value in
 * BossVarParam::m_nextMode, and BlackBull0210ModeCtrlUnit::CreateUnit maps it to a unit (WAIT for
 * MODE_NONE, MODE_WAIT, MODE_ATK_CHARGE, or any other unhandled value). All methods of the mode
 * units are inline: the copies the linker keeps are those of BlackBull0210ModeCtrlUnit.cpp, which
 * follow CreateUnit. */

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

    virtual ~BlackBull0210ModeCtrlUnit_WAIT() {}

    /* Chooses the next mode: ESCAPE when accumulated damage passed its limit (m_comboDamage above
     * m_params.maxComboDamage, or m_weaponDamage above 0); nothing more until m_playerOnGround is
     * set; ATK_CLOSERANGE when m_targetDistance is below m_params.closeRangeDistance; CHASE when
     * the turn to m_targetOrbitAngle exceeds 90 degrees at or below half health or 45 degrees
     * otherwise. Once the boss faces its target within m_params.turnMotionAngle degrees
     * (m_remainingTurn), it starts event 2 * (point + 1), one less when turning left, ending
     * another one first (m_activeEventId keeps the running event, -1 when none), and when
     * m_waitTimer has run out it attacks: ATK_WAVERING at or below half health, ATK_BREATH
     * otherwise. */
    virtual bool Update(float arg) {
        m_waitTimer -= arg;
        if (m_waitTimer < 0.0f) {
            m_waitTimer = 0.0f;
        }

        float turn = m_blackBull0210Param->m_targetOrbitAngle - m_blackBull0210Param->m_orbitAngle;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }

        if (m_blackBull0210Param->m_comboDamage > m_blackBull0210Param->m_params.maxComboDamage ||
            m_blackBull0210Param->m_weaponDamage > 0.0f) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
            return false;
        }
        if (!m_blackBull0210Param->m_playerOnGround) {
            return false;
        }
        if (m_blackBull0210Param->m_targetDistance <
            m_blackBull0210Param->m_params.closeRangeDistance) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_CLOSERANGE;
            return false;
        }
        if (m_blackBull0210Param->m_hp / m_blackBull0210Param->m_fullHp <= 0.5f) {
            if (std::fabs(turn) > 0.5f * g_pi) {
                m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_CHASE;
                return false;
            }
        } else {
            if (std::fabs(turn) > 0.25f * g_pi) {
                m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_CHASE;
                return false;
            }
        }
        float absAngle = std::fabs(m_blackBull0210Param->m_remainingTurn);
        if (absAngle * (180.0f / g_pi) > m_blackBull0210Param->m_params.turnMotionAngle) {
            return false;
        }

        int event = (m_blackBull0210Param->m_waypointIndex + 1) * 2;
        if (turn < 0.0f) {
            event--;
        }
        if (m_blackBull0210Param->m_activeEventId != -1 &&
            m_blackBull0210Param->m_activeEventId != event) {
            SetControl::Sleep(m_blackBull0210Param->m_activeEventId);
            m_blackBull0210Param->m_activeEventId = -1;
        }
        if (m_blackBull0210Param->m_activeEventId == -1) {
            SetControl::Wakeup(event);
            m_blackBull0210Param->m_activeEventId = event;
        }

        if (m_waitTimer > 0.0f) {
            return false;
        }
        if (m_blackBull0210Param->m_hp / m_blackBull0210Param->m_fullHp <= 0.5f) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_WAVERING;
        } else {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_BREATH;
        }
        return false;
    }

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

    virtual ~BlackBull0210ModeCtrlUnit_EDIT() {}

    virtual bool Update(float arg) {
        return false;
    }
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

    virtual ~BlackBull0210ModeCtrlUnit_CHASE() {}

    /* Requests WAIT (with m_skipWaitDelay set) once the distance to the point (m_goalDistance) is
     * below m_params.arrivalDistance. */
    virtual bool Update(float arg) {
        if (m_blackBull0210Param->m_goalDistance < m_blackBull0210Param->m_params.arrivalDistance) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
            m_blackBull0210Param->m_skipWaitDelay = 1;
        }
        return false;
    }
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

    virtual ~BlackBull0210ModeCtrlUnit_ESCAPE() {
        m_blackBull0210Param->m_neckTrackEnabled = 1;
    }

    /* Clears the damage accumulators m_comboDamage and m_weaponDamage and requests WAIT (with
     * m_skipWaitDelay set) once the distance to the point (m_goalDistance) is below
     * m_params.arrivalDistance. */
    virtual bool Update(float arg) {
        m_blackBull0210Param->m_comboDamage = 0.0f;
        m_blackBull0210Param->m_weaponDamage = 0.0f;
        if (m_blackBull0210Param->m_goalDistance < m_blackBull0210Param->m_params.arrivalDistance) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
            m_blackBull0210Param->m_skipWaitDelay = 1;
        }
        return false;
    }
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

    virtual ~BlackBull0210ModeCtrlUnit_DIZZY() {
        m_blackBull0210Param->m_neckTrackEnabled = 1;
    }

    /* Requests ESCAPE (with the variables' m_damageDisabled set and the hit count cleared) once the
     * dizzy unit has finished (m_dizzyFinished). */
    virtual bool Update(float arg) {
        if (m_blackBull0210Param->m_dizzyFinished) {
            m_blackBull0210Param->m_damageDisabled = 1;
            m_blackBull0210Param->m_comboHits = 0;
            m_blackBull0210Param->m_dizzyActive = 0;
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
        }
        return false;
    }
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

    virtual ~BlackBull0210ModeCtrlUnit_GET_COMBO() {}

    /* Requests ESCAPE (with the variables' m_damageDisabled set and the hit count cleared) once
     * m_comboDamage passes m_params.maxComboDamage or the hit count reaches m_params.maxComboHits,
     * or (clearing only the hit count) when m_playerOnGround is set. */
    virtual bool Update(float arg) {
        if (m_blackBull0210Param->m_comboDamage > m_blackBull0210Param->m_params.maxComboDamage) {
            m_blackBull0210Param->m_damageDisabled = 1;
            m_blackBull0210Param->m_comboHits = 0;
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
            return false;
        }
        if (m_blackBull0210Param->m_comboHits >= m_blackBull0210Param->m_params.maxComboHits) {
            m_blackBull0210Param->m_damageDisabled = 1;
            m_blackBull0210Param->m_comboHits = 0;
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
            return false;
        }
        if (m_blackBull0210Param->m_playerOnGround) {
            m_blackBull0210Param->m_comboHits = 0;
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
        }
        return false;
    }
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

    /* Plays voice 169 (at or below half health) or 168 when the hit count reached the limit in
     * m_params.maxComboHits and no dizzy unit runs, then clears the variables' m_damageDisabled;
     * does nothing when it is clear. */
    virtual ~BlackBull0210ModeCtrlUnit_GET_ATK() {
        if (m_blackBull0210Param->m_damageDisabled) {
            if (!m_blackBull0210Param->m_dizzyActive &&
                m_blackBull0210Param->m_comboHits >= m_blackBull0210Param->m_params.maxComboHits) {
                if (m_blackBull0210Param->m_hp / m_blackBull0210Param->m_fullHp <= 0.5f) {
                    MessageManager::Instance()->EntryMessage(169, 2, 0, 0);
                } else {
                    MessageManager::Instance()->EntryMessage(168, 2, 0, 0);
                }
            }
            m_blackBull0210Param->m_damageDisabled = 0;
        }
    }

    /* While the variables' m_damageDisabled is set, counts the time and, once it passes
     * m_params.hitInvincibleTime with m_comboDamage within m_params.maxComboDamage, clears
     * m_damageDisabled and plays the voice of the destructor. When the motion ends, requests DIZZY
     * once the hit count reached m_params.maxComboHits, GET_COMBO before; near its end it slows the
     * motion down. */
    virtual bool Update(float arg) {
        if (m_blackBull0210Param->m_damageDisabled) {
            m_time += g_gameState.frameTime.play.time;
            if (m_time > m_blackBull0210Param->m_params.hitInvincibleTime &&
                m_blackBull0210Param->m_comboDamage <=
                    m_blackBull0210Param->m_params.maxComboDamage) {
                m_blackBull0210Param->m_damageDisabled = 0;
                if (!m_blackBull0210Param->m_dizzyActive &&
                    m_blackBull0210Param->m_comboHits >=
                        m_blackBull0210Param->m_params.maxComboHits) {
                    if (m_blackBull0210Param->m_hp / m_blackBull0210Param->m_fullHp <= 0.5f) {
                        MessageManager::Instance()->EntryMessage(169, 2, 0, 0);
                    } else {
                        MessageManager::Instance()->EntryMessage(168, 2, 0, 0);
                    }
                }
            }
        }
        if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            stMtnAbortBlend(m_blackBull0210Param->m_motion, 0);
            if (m_blackBull0210Param->m_comboHits >= m_blackBull0210Param->m_params.maxComboHits) {
                m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_DIZZY;
            } else {
                m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_GET_COMBO;
            }
        } else {
            MotionRange range;
            stMtnGetRange(m_blackBull0210Param->m_motion, 0, &range);
            if (range.currentFrame > range.endFrame - 4.0f) {
                stMtnRequestNodeBlendRatio(m_blackBull0210Param->m_motion, 0, 5010, 0.0f,
                                           (range.endFrame - range.currentFrame) / 4.0f);
            }
        }
        return false;
    }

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

    virtual ~BlackBull0210ModeCtrlUnit_BELOW_HALF() {
        m_blackBull0210Param->m_damageDisabled = 0;
        m_blackBull0210Param->m_neckTrackEnabled = 1;
        m_blackBull0210Param->m_battleActive = 1;
        MessageManager::Instance()->Enable();
        MessageManager::Instance()->EntryMessage(166, 2, 0, 0);
        MessageManager::Instance()->Disable();
    }

    /* Blends from BKBOSS2C_DAMAGE into BKBOSS2C_FLY when the first ends, and requests ESCAPE when
     * the second ends. */
    virtual bool Update(float arg) {
        u16 motionId = m_blackBull0210Param->m_motionIdBase + BlackBull0210Motion::BKBOSS2C_DAMAGE;
        if (motionId == stMtnGetMotionId(m_blackBull0210Param->m_motion, 0)) {
            if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
                stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS,
                                            -1, -1);
                stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 20.0f);
                stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                         m_blackBull0210Param->m_motionIdBase +
                                             BlackBull0210Motion::BKBOSS2C_FLY);
            }
        } else {
            motionId = m_blackBull0210Param->m_motionIdBase + BlackBull0210Motion::BKBOSS2C_FLY;
            if (motionId == stMtnGetMotionId(m_blackBull0210Param->m_motion, 0) &&
                stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 6, ST_MTN_FLAG_CTRL_READ) !=
                    0) {
                m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
            }
        }
        return false;
    }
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

    virtual ~BlackBull0210ModeCtrlUnit_DEATH() {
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
        if (m_blackBull0210Param->m_motionAttribute) {
            m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                    m_blackBull0210Param->m_effectLaunchInfo),
                BLACK_BULL_EFFECT_DEAD);
            boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
            if (effect) {
                Vector3 position(m_blackBull0210Param->m_charInfo->m_position);
                position.y = 0.0f;
                effect->SetBasePosition(position);
                effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
            }
            m_blackBull0210Param->m_motionAttribute = 0;
        }
        if (m_goalRequested == 0) {
            MotionRange range;
            stMtnGetRange(m_blackBull0210Param->m_motion, 0, &range);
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

    virtual ~BlackBull0210ModeCtrlUnit_ATK_BREATH() {}

    /* When the variables' m_motionAttribute is set, fires a fireball (KIND_EXPLOSION) from the
     * translation of model frame 5030 along its z axis (the negated third column of its matrix), at
     * the speed in m_params.fireBallSpeed. Requests WAIT when the motion ends. */
    virtual bool Update(float arg) {
        if (m_blackBull0210Param->m_motionAttribute) {
            MotionTransform *transform =
                stMtnGetNodeTransform(m_blackBull0210Param->m_motion, 5030);
            Vector3 translation;
            MotionMatrixGetTranslation(&translation, &transform->matrix);
            Vector3 position;
            MotionVectorToVector3(&position, &translation);
            Vector3 velocity(transform->matrix.values[0][2], transform->matrix.values[1][2],
                             transform->matrix.values[2][2]);
            velocity = -velocity;
            velocity.Normalize();
            velocity *= m_blackBull0210Param->m_params.fireBallSpeed;
            m_blackBull0210Param->AddCtrlUnit(
                new BlackBullCtrlUnit_FireBall(m_blackBull0210Param, &position, &velocity,
                                               BlackBullCtrlUnit_FireBall::KIND_EXPLOSION));
            m_blackBull0210Param->m_motionAttribute = 0;
        }
        if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
        return false;
    }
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

    virtual ~BlackBull0210ModeCtrlUnit_ATK_WAVERING() {
        m_blackBull0210Param->m_eyeTrackEnabled = 1;
        m_blackBull0210Param->m_neckTrackEnabled = 1;
    }

    /* When the variables' m_motionAttribute is set, fires a fireball (KIND_WAVE_RING_WALLS) from
     * the translation of model frame 5030 towards a point 80 units below the boss's position, at
     * m_params.fireBallSpeed, and restarts the motion (blending over m_params.waveringBlendFrames
     * frames) until m_params.waveringShotCount fireballs are out. Requests WAIT when the motion
     * ends. */
    virtual bool Update(float arg) {
        if (m_blackBull0210Param->m_motionAttribute) {
            Vector3 translation;
            MotionMatrixGetTranslation(
                &translation, &stMtnGetNodeTransform(m_blackBull0210Param->m_motion, 5030)->matrix);
            Vector3 position;
            MotionVectorToVector3(&position, &translation);
            Vector3 velocity(m_blackBull0210Param->m_charInfo->m_position);
            velocity.y -= 80.0f;
            velocity -= position;
            velocity.Normalize();
            velocity *= m_blackBull0210Param->m_params.fireBallSpeed;
            m_blackBull0210Param->AddCtrlUnit(
                new BlackBullCtrlUnit_FireBall(m_blackBull0210Param, &position, &velocity,
                                               BlackBullCtrlUnit_FireBall::KIND_WAVE_RING_WALLS));
            m_shotCount++;
            m_blackBull0210Param->m_motionAttribute = 0;
            if (m_shotCount < m_blackBull0210Param->m_params.waveringShotCount) {
                MotionRange range;
                stMtnGetRange(m_blackBull0210Param->m_motion, 0, &range);
                stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS,
                                            -1, -1);
                stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0,
                                       m_blackBull0210Param->m_params.waveringBlendFrames);
                stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                         m_blackBull0210Param->m_motionIdBase +
                                             BlackBull0210Motion::BKBOSS2C_FIREB);
                stMtnRequestCurrentFrame(m_blackBull0210Param->m_motion, 0,
                                         range.currentFrame -
                                             m_blackBull0210Param->m_params.waveringBlendFrames);
                return false;
            }
        }
        if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
        return false;
    }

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

    virtual ~BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE() {
        m_blackBull0210Param->m_eyeTrackEnabled = 1;
        m_blackBull0210Param->m_neckTrackEnabled = 1;
    }

    /* When the variables' m_motionAttribute is set, fires a fireball (KIND_WAVE_RING) straight down
     * from the translation of model frame 5030 at the speed in m_params.fireBallSpeed. Requests
     * WAIT when the motion ends. */
    virtual bool Update(float arg) {
        if (m_blackBull0210Param->m_motionAttribute) {
            Vector3 translation;
            MotionMatrixGetTranslation(
                &translation, &stMtnGetNodeTransform(m_blackBull0210Param->m_motion, 5030)->matrix);
            Vector3 position;
            MotionVectorToVector3(&position, &translation);
            Vector3 velocity(0.0f, -1.0f, 0.0f);
            velocity *= m_blackBull0210Param->m_params.fireBallSpeed;
            m_blackBull0210Param->AddCtrlUnit(
                new BlackBullCtrlUnit_FireBall(m_blackBull0210Param, &position, &velocity,
                                               BlackBullCtrlUnit_FireBall::KIND_WAVE_RING));
            m_blackBull0210Param->m_motionAttribute = 0;
        }
        if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
        return false;
    }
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

    virtual ~BlackBull0210ModeCtrlUnit_START() {
        m_blackBull0210Param->m_damageDisabled = 0;
        m_blackBull0210Param->m_neckTrackEnabled = 1;
        m_blackBull0210Param->m_battleActive = 1;
    }

    /* Vibrates the pad once when the variables' m_motionAttribute is set, and requests WAIT when
     * the motion ends. */
    virtual bool Update(float arg) {
        if (m_blackBull0210Param->m_motionAttribute) {
            Vibration::Start(12, Vibration::PAD_ALL);
            m_blackBull0210Param->m_motionAttribute = 0;
        }
        if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
            m_blackBull0210Param->m_skipWaitDelay = 1;
        }
        return false;
    }
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_START, 0x20);

class BlackBull0210ModeCtrlUnit_MOVETEST : public BlackBull0210CtrlUnit {
  public:
    BlackBull0210ModeCtrlUnit_MOVETEST(BlackBull0210VarParam *param)
        : BossCtrlUnit(param), BlackBull0210CtrlUnit(param) {}
    virtual ~BlackBull0210ModeCtrlUnit_MOVETEST() {}

    virtual bool Update(float arg) {
        m_blackBull0210Param->m_goalPosition = m_blackBull0210Param->m_targetPosition;
        m_blackBull0210Param->m_goalPosition.y = m_blackBull0210Param->m_homePosition.y;
        m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        return false;
    }
};
CHECK_SIZEOF(BlackBull0210ModeCtrlUnit_MOVETEST, 0x20);

#endif
