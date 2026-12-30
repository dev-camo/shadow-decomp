#ifndef GAME_EGGMECAMODECTRLUNIT_H
#define GAME_EGGMECAMODECTRLUNIT_H

#include "Game/BossCtrlUnit.h"
#include "Game/BossEffectId.h"
#include "Game/BossFile.h"
#include "Game/CharInfo.h"
#include "Game/CommonEffectId.h"
#include "Game/CsdOneShot.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/PlayerManage.h"
#include "Game/PlayerUtility.h"
#include "Game/StageActionManager.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/SharedList.h"
#include "Game/ToRwV3d.h"
#include "Game/CollisionManager.h"
#include "Game/MotionUtility.h"
#include "Game/VibrationRequest.h"
#include "Game/Geometry.h"
#include "Game/SharedConstants.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rwcore.h"
#include "Game/EggMecaCtrlUnit.h"
#include "Game/EggMecaVarParam.h"
#include "Game/EnemyMotionEventArg.h"
#include "Game/GameState.h"
#include "Game/ScaledSinCos.h"
#include "Game/MotionControl.h"
#include "Game/MotionRange.h"
#include "Game/PlayerManager.h"
#include "Game/MessageManager.h"
#include <cmath>
#include <dolphin/types.h>
#include "layout_check.h"

/* The mode units of the Egg Mecha bosses (class names and bases from RTTI): the units that
 * EggMecaModeCtrlUnit::CreateUnit (EggMecaModeCtrlUnit.cpp) creates for the mode in
 * BossVarParam::m_mode. Their Update bodies request the next mode by storing its number in
 * BossVarParam::m_nextMode, which BossModeCtrlUnit::Update moves to m_mode and passes to
 * CreateUnit (see BossVarParam). All their methods are inline; the linker keeps the copies and
 * vtables of that file. The motions are numbered from the base id at BossVarParam::m_motionIdBase.
 * Non-virtual helper and member names and the behaviour descriptions below are inferred. */

class EggMecaModeCtrlUnit_WAIT : public EggMecaCtrlUnit {
  public:
    /* Blends to MOTION_WAIT and restarts the wait timer m_timer at m_params.waitTime. */
    EggMecaModeCtrlUnit_WAIT(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_timer(0.0f) {
        m_eggMecaParam->m_moveStopped = 1;
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_WAIT);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_turnStopped = 0;
        m_eggMecaParam->m_damageDisabled = 0;
        m_eggMecaParam->m_rollingUpper = 0;
        m_eggMecaParam->m_comboHits = 0;
        m_timer = m_eggMecaParam->m_params.waitTime;
        m_eggMecaParam->m_turnSpeedDegrees = m_eggMecaParam->m_params.turnSpeed;
    }
    virtual ~EggMecaModeCtrlUnit_WAIT() {}

    /* Does nothing while the player is dead (IsPlayerDead). Otherwise counts m_timer down to zero
     * and then picks the next mode by stage (g_gameState.currentStage.stageNumber): stage 310 in
     * ChooseNextMode310, stage 511 in ChooseNextMode511, and stage 411 here. In stage 411, while
     * the player is at or above m_params.outOfReachHeight, the boss moves (MODE_MOVE) at a distance
     * m_targetDistance of m_params.shootDistance or more and otherwise returns to MODE_WAIT unless
     * it is already there. Below that height, once m_timer is zero, it drops bombs (MODE_ATK_BOMB)
     * closer than m_params.dashDistance, shoots (MODE_ATK_SHOOT) at m_params.shootDistance or more
     * when m_ironBallReady is set, and otherwise moves (MODE_MOVE) at half health or more or jumps
     * (MODE_ATK_JUMP) below. */
    virtual bool Update(float arg) {
        boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
        boost::shared_ptr<CharInfo> playerInfo = player.lock();
        if (playerInfo && IsPlayerDead(playerInfo)) {
            return false;
        }
        m_timer -= g_gameState.frameTime.character.time;
        if (m_timer < 0.0f) {
            m_timer = 0.0f;
        }
        switch (g_gameState.currentStage.stageNumber) {
        case 310:
            ChooseNextMode310();
            break;
        case 411: {
            EggMecaVarParam *param = m_eggMecaParam;
            if (param->m_params.outOfReachHeight <= param->m_targetPosition.y) {
                if (param->m_targetDistance >= param->m_params.shootDistance) {
                    param->m_nextMode = EggMecaModeCtrlUnit::MODE_MOVE;
                } else if (param->m_mode != EggMecaModeCtrlUnit::MODE_WAIT) {
                    param->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
                }
            } else if (param->m_hp >= 0.5f * param->m_fullHp) {
                if (0.0f == m_timer) {
                    if (param->m_targetDistance < param->m_params.dashDistance) {
                        param->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_BOMB;
                    } else if (param->m_targetDistance >= param->m_params.shootDistance) {
                        if (param->m_ironBallReady) {
                            param->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_SHOOT;
                        }
                    } else {
                        param->m_nextMode = EggMecaModeCtrlUnit::MODE_MOVE;
                    }
                }
            } else if (0.0f == m_timer) {
                if (param->m_targetDistance < param->m_params.dashDistance) {
                    param->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_BOMB;
                } else if (param->m_targetDistance >= param->m_params.shootDistance) {
                    if (param->m_ironBallReady) {
                        param->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_SHOOT;
                    }
                } else {
                    param->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_JUMP;
                }
            }
            break;
        }
        case 511:
            ChooseNextMode511();
            break;
        }
        return false;
    }

    /* Stage 511 (behaviour from the body). m_messageTimer counts down to zero; at zero, unless the
     * boss faces m_targetAngle within half of m_params.frontAngle degrees, it queues message 0xD8
     * (MessageManager::EntryMessage) and m_messageTimer restarts at m_params.messageInterval. Once
     * m_timer is zero and the boss faces m_targetAngle within half of m_params.laserAngle degrees,
     * it fires the laser (MODE_ATK_LASER) at half health or more when IsLaserLineClear reports a
     * clear line, and below half health dashes (MODE_DASH) when closer than m_params.dashDistance
     * or without a clear line and fires otherwise. Returns false; WAIT::Update ignores the result
     * (bool return type inferred from the zero in r3). */
    bool ChooseNextMode511() {
        EggMecaVarParam *param = m_eggMecaParam;
        if (0.0f == param->m_messageTimer) {
            if (!IsTargetInFront()) {
                MessageManager::Instance()->EntryMessage(0xD8, 0, 0, 0);
                m_eggMecaParam->m_messageTimer = m_eggMecaParam->m_params.messageInterval;
            }
        } else {
            param->m_messageTimer -= g_gameState.frameTime.character.time;
            if (m_eggMecaParam->m_messageTimer < 0.0f) {
                m_eggMecaParam->m_messageTimer = 0.0f;
            }
        }
        if (0.0f == m_timer && IsTargetInLaserAngle()) {
            param = m_eggMecaParam;
            if (param->m_hp >= 0.5f * param->m_fullHp) {
                if (IsLaserLineClear()) {
                    m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_LASER;
                }
            } else if (param->m_targetDistance < param->m_params.dashDistance ||
                       !IsLaserLineClear()) {
                m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_DASH;
            } else {
                m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_LASER;
            }
        }
        return false;
    }

    /* Whether the segment from the midpoint of NODE_LASER0 and NODE_LASER1 to m_targetPosition
     * meets nothing, or meets it less than 10 units from m_targetPosition (the squared distance is
     * below 100; behaviour from the body). */
    bool IsLaserLineClear() {
        RwMatrix matrix;
        MotionTransform *transform =
            stMtnGetNodeTransform(m_eggMecaParam->m_motion, EggMecaCtrlUnit::NODE_LASER0);
        MotionMatrixToRwMatrix(&matrix, &transform->matrix);
        Vector3 midpoint(ToVector3(&matrix.pos));
        transform = stMtnGetNodeTransform(m_eggMecaParam->m_motion, EggMecaCtrlUnit::NODE_LASER1);
        MotionMatrixToRwMatrix(&matrix, &transform->matrix);
        midpoint += ToVector3(&matrix.pos);
        midpoint *= 0.5f;
        Sonicteam::System::Geometry::Line segment(midpoint, m_eggMecaParam->m_targetPosition);
        SonicteamUSA::System::Collision::CollisionResult *hit =
            CollisionManagerSingleton::Instance()->FindNearestHit(&segment, COLLISION_QUERY_LAND,
                                                                  CULLING_GROUP_ALL, 0, 0);
        if (hit == 0) {
            return true;
        }
        bool clear = false;
        if (hit->GetDetail() != 0) {
            Vector3 hitPosition(hit->GetDetail()->GetPoint());
            clear =
                Vector3(hitPosition - m_eggMecaParam->m_targetPosition).LengthSquared() < 100.0f;
        }
        delete hit;
        return clear;
    }

    /* Whether the boss faces m_targetAngle within half of m_params.laserAngle degrees. */
    bool IsTargetInLaserAngle() {
        return std::fabs(NormalizeAngle(m_eggMecaParam->m_targetAngle -
                                        m_eggMecaParam->m_charInfo->m_rotation.y)) <
               0.5f * m_eggMecaParam->m_params.laserAngle * (g_pi / 180.0f);
    }

    /* Whether the boss faces m_targetAngle within half of m_params.frontAngle degrees. */
    bool IsTargetInFront() {
        return std::fabs(NormalizeAngle(m_eggMecaParam->m_targetAngle -
                                        m_eggMecaParam->m_charInfo->m_rotation.y)) <
               0.5f * m_eggMecaParam->m_params.frontAngle * (g_pi / 180.0f);
    }

    /* Stage 310 (behaviour from the body): once m_timer is zero, dashes (MODE_DASH, keeping the
     * start position in m_dashStartPosition) when closer than m_params.dashDistance and facing
     * m_targetAngle within pi/8, shoots (MODE_ATK_SHOOT) at m_params.shootDistance or more when
     * m_ironBallReady is set, and otherwise moves (MODE_MOVE) at half health or more or rolls
     * (MODE_ATK_MOVE) below. Returns false; WAIT::Update ignores the result (bool return type
     * inferred from the zero in r3). */
    bool ChooseNextMode310() {
        if (m_eggMecaParam->m_hp >= 0.5f * m_eggMecaParam->m_fullHp) {
            if (0.0f == m_timer) {
                if (m_eggMecaParam->m_targetDistance < m_eggMecaParam->m_params.dashDistance &&
                    std::fabs(NormalizeAngle(m_eggMecaParam->m_targetAngle -
                                             m_eggMecaParam->m_charInfo->m_rotation.y)) <
                        0.125f * g_pi) {
                    m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_DASH;
                    m_eggMecaParam->m_dashStartPosition = m_eggMecaParam->m_charInfo->m_position;
                } else if (m_eggMecaParam->m_targetDistance >=
                           m_eggMecaParam->m_params.shootDistance) {
                    if (m_eggMecaParam->m_ironBallReady) {
                        m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_SHOOT;
                    }
                } else {
                    m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_MOVE;
                }
            }
        } else if (0.0f == m_timer) {
            if (m_eggMecaParam->m_targetDistance < m_eggMecaParam->m_params.dashDistance &&
                std::fabs(NormalizeAngle(m_eggMecaParam->m_targetAngle -
                                         m_eggMecaParam->m_charInfo->m_rotation.y)) <
                    0.125f * g_pi) {
                m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_DASH;
                m_eggMecaParam->m_dashStartPosition = m_eggMecaParam->m_charInfo->m_position;
            } else if (m_eggMecaParam->m_targetDistance >= m_eggMecaParam->m_params.shootDistance) {
                if (m_eggMecaParam->m_ironBallReady) {
                    m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_SHOOT;
                }
            } else {
                m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_MOVE;
            }
        }
        return false;
    }

    /* 0x0C */ float m_timer;
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_WAIT, 0x20);

class EggMecaModeCtrlUnit_EDIT : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_EDIT(EggMecaVarParam *param) : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_WAIT);
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 1;
    }
    virtual ~EggMecaModeCtrlUnit_EDIT() {}
    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_EDIT, 0x1C);

/* Waits after a hit: returns to MODE_WAIT once m_comboHits reaches m_params.maxComboHits,
 * m_totalDamage exceeds m_params.maxComboDamage, or m_time exceeds m_params.waitTime. */
class EggMecaModeCtrlUnit_GET_COMBO : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_GET_COMBO(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        m_eggMecaParam->m_moveStopped = 1;
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_WAIT);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_time = 0.0f;
    }
    virtual ~EggMecaModeCtrlUnit_GET_COMBO() {}
    virtual bool Update(float arg) {
        if (m_eggMecaParam->m_totalDamage > m_eggMecaParam->m_params.maxComboDamage) {
            m_eggMecaParam->m_damageDisabled = 1;
            m_eggMecaParam->m_comboHits = 0;
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
            return false;
        }
        if (m_eggMecaParam->m_comboHits >= m_eggMecaParam->m_params.maxComboHits) {
            m_eggMecaParam->m_damageDisabled = 1;
            m_eggMecaParam->m_comboHits = 0;
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
            return false;
        }
        m_time += arg;
        if (m_time > m_eggMecaParam->m_params.waitTime) {
            m_eggMecaParam->m_damageDisabled = 1;
            m_eggMecaParam->m_comboHits = 0;
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
        }
        return false;
    }

    /* 0x0C */ float m_time;
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_GET_COMBO, 0x20);

class EggMecaModeCtrlUnit_GET_ATK : public EggMecaCtrlUnit {
  public:
    /* Plays MOTION_DAMAGE from its start, blending into it unless it is already playing, turns on
     * damage-disable flag (BossVarParam::m_damageDisabled) and counts the hit in m_comboHits. */
    EggMecaModeCtrlUnit_GET_ATK(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        u16 motionId = m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_DAMAGE;
        u16 current = stMtnGetMotionId(m_eggMecaParam->m_motion, 0);
        if (motionId != current) {
            stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_PARA, -1, -1);
            stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                     m_eggMecaParam->m_motionIdBase +
                                         EggMecaModeCtrlUnit::MOTION_DAMAGE);
            stMtnRequestBlendRatio(m_eggMecaParam->m_motion, 0, 0.0f);
            stMtnRequestNodeBlendRatio(m_eggMecaParam->m_motion, 0, EggMecaCtrlUnit::NODE_COCKPIT,
                                       0.0f, 1.0f);
        } else {
            stMtnRequestCurrentFrame(m_eggMecaParam->m_motion, 0, 0.0f);
        }
        m_eggMecaParam->m_damageDisabled = 1;
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 1;
        m_eggMecaParam->m_comboHits++;
#ifndef SHADOW_MATCHING
        //! @bug The original never initializes m_time, yet the first Update adds to it because
        //! invincibility is now on (the load at USA (GUPE8P) 0x802A9F94). Builds without
        //! SHADOW_MATCHING start the timer at zero.
        m_time = 0.0f;
#endif
    }
    virtual ~EggMecaModeCtrlUnit_GET_ATK() {
        m_eggMecaParam->m_damageDisabled = 0;
    }

    /* While invincible, turns invincibility off once m_time passes m_params.hitInvincibleTime and
     * m_totalDamage is at most m_params.maxComboDamage. When the motion ends, requests
     * MODE_GET_COMBO; within its last 4 frames it hands over to node 0x1392 over a quarter of the
     * frames left. */
    virtual bool Update(float arg) {
        if (m_eggMecaParam->m_damageDisabled) {
            m_time += g_gameState.frameTime.play.time;
            if (m_time > m_eggMecaParam->m_params.hitInvincibleTime &&
                m_eggMecaParam->m_totalDamage <= m_eggMecaParam->m_params.maxComboDamage) {
                m_eggMecaParam->m_damageDisabled = 0;
            }
        }
        if (stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            stMtnAbortBlend(m_eggMecaParam->m_motion, 0);
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_GET_COMBO;
        } else {
            MotionRange range;
            stMtnGetRange(m_eggMecaParam->m_motion, 0, &range);
            if (range.currentFrame > range.endFrame - 4.0f) {
                stMtnRequestNodeBlendRatio(m_eggMecaParam->m_motion, 0, 0x1392, 0.0f,
                                           (range.endFrame - range.currentFrame) / 4.0f);
            }
        }
        return false;
    }

    /* 0x0C */ float m_time;
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_GET_ATK, 0x20);

class EggMecaModeCtrlUnit_MOVE : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_MOVE(EggMecaVarParam *param) : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_MOVE);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_moveStopped = 0;
        m_eggMecaParam->m_turnStopped = 0;
        m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
    }
    virtual ~EggMecaModeCtrlUnit_MOVE() {}
    virtual bool Update(float arg) {
        ChooseNextMode();
        return false;
    }

    /* In stage 411 with the player at or above m_params.outOfReachHeight, returns to MODE_WAIT
     * closer than m_params.dashDistance. Otherwise dashes (MODE_DASH, keeping the start position
     * in m_dashStartPosition) closer than m_params.dashDistance, and shoots (MODE_ATK_SHOOT) at
     * m_params.shootDistance or more when m_ironBallReady is set (behaviour from the body). */
    void ChooseNextMode() {
        if (g_gameState.currentStage.stageNumber == 411 &&
            m_eggMecaParam->m_params.outOfReachHeight <= m_eggMecaParam->m_targetPosition.y) {
            if (m_eggMecaParam->m_targetDistance < m_eggMecaParam->m_params.dashDistance) {
                m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
            }
        } else {
            EggMecaVarParam *param = m_eggMecaParam;
            if (param->m_targetDistance < param->m_params.dashDistance) {
                param->m_nextMode = EggMecaModeCtrlUnit::MODE_DASH;
                m_eggMecaParam->m_dashStartPosition = m_eggMecaParam->m_charInfo->m_position;
                return;
            }
            if (param->m_targetDistance >= param->m_params.shootDistance &&
                param->m_ironBallReady) {
                param->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_SHOOT;
            }
        }
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_MOVE, 0x1C);

class EggMecaModeCtrlUnit_DASH : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_DASH(EggMecaVarParam *param) : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_DASH);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_moveStopped = 0;
        m_eggMecaParam->m_turnStopped = 0;
        m_eggMecaParam->m_turnSpeedDegrees = m_eggMecaParam->m_params.dashTurnSpeed;
        m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
    }
    virtual ~EggMecaModeCtrlUnit_DASH() {}

    /* Drives the boss along its heading at m_params.dashAcceleration (IntegrateMotion with
     * m_params.dashDrag), checks for the end of the dash and plays SE_ZC047_ROLLERDASH_LP. */
    virtual bool Update(float arg) {
        Vector3 velocity(g_zeroVector);
        ScaledSinCos(&velocity.x, &velocity.z, m_eggMecaParam->m_charInfo->m_rotation.y,
                     -m_eggMecaParam->m_params.dashAcceleration);
        m_eggMecaParam->m_charInfo->m_velocity.y = 0.0f;
        IntegrateMotion(&m_eggMecaParam->m_charInfo->m_position,
                        &m_eggMecaParam->m_charInfo->m_velocity, &velocity,
                        m_eggMecaParam->m_params.dashDrag, g_gameState.frameTime.character.time);
        CheckDashEnd();
        AudioManager::Instance()->Play(SE_ZC047_ROLLERDASH_LP,
                                       &m_eggMecaParam->m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 5);
        return false;
    }

    /* Ends the dash with MODE_ATK_JUMP when m_targetPosition is within m_params.jumpLength plus
     * m_params.landingDistance and the boss faces m_targetAngle within half of m_params.jumpAngle
     * degrees, or when the boss has run m_params.dashDistance less that sum from
     * m_dashStartPosition (behaviour from the body). */
    void CheckDashEnd() {
        EggMecaVarParam *param = m_eggMecaParam;
        float reach = param->m_params.jumpLength + param->m_params.landingDistance;
        float turn =
            std::fabs(NormalizeAngle(param->m_targetAngle - param->m_charInfo->m_rotation.y));
        if ((m_eggMecaParam->m_targetPosition - m_eggMecaParam->m_charInfo->m_position)
                    .LengthSquared() <= reach * reach &&
            turn <= 0.5f * m_eggMecaParam->m_params.jumpAngle * (g_pi / 180.0f)) {
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_JUMP;
            return;
        }
        param = m_eggMecaParam;
        float limit = param->m_params.dashDistance - reach;
        if ((param->m_dashStartPosition - param->m_charInfo->m_position).LengthSquared() >=
            limit * limit) {
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_ATK_JUMP;
        }
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_DASH, 0x1C);

/* The hammer attack: MOTION_HAMMER, then MOTION_HAMMER_END, then MODE_WAIT. */
class EggMecaModeCtrlUnit_ATK_HAMMER : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_HAMMER(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion, m_eggMecaParam->m_motionIdBase +
                                                               EggMecaModeCtrlUnit::MOTION_HAMMER);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 1;
    }
    virtual ~EggMecaModeCtrlUnit_ATK_HAMMER() {}
    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            u16 current = stMtnGetMotionId(m_eggMecaParam->m_motion, 0);
            if (current ==
                (u16)(m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_HAMMER)) {
                stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                         m_eggMecaParam->m_motionIdBase +
                                             EggMecaModeCtrlUnit::MOTION_HAMMER_END);
            } else if (current == (u16)(m_eggMecaParam->m_motionIdBase +
                                        EggMecaModeCtrlUnit::MOTION_HAMMER_END)) {
                m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
            }
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_HAMMER, 0x1C);

/* The shooting attack: MOTION_SHOOT_START, MOTION_SHOOT and MOTION_SHOOT_END in turn, then
 * MODE_WAIT. */
class EggMecaModeCtrlUnit_ATK_SHOOT : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_SHOOT(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase +
                                     EggMecaModeCtrlUnit::MOTION_SHOOT_START);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 0;
        m_eggMecaParam->m_turnSpeedDegrees = m_eggMecaParam->m_params.shootTurnSpeed;
        AudioManager::Instance()->Play(SE_ZC054_HAMMER4, &m_eggMecaParam->m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    }
    virtual ~EggMecaModeCtrlUnit_ATK_SHOOT() {}

    /* At the end of MOTION_SHOOT_START starts MOTION_SHOOT, requests IronBall::STATE_THROW, plays
     * SE_ZC055_HAMMER5 and in stages 310 and 411 queues message 0xC0 or 0xCC
     * (MessageManager::EntryMessage); at the end of MOTION_SHOOT starts MOTION_SHOOT_END and plays
     * SE_ZC056_HAMMER6; at the end of any other motion requests MODE_WAIT. */
    virtual bool Update(float arg) {
        u16 current = stMtnGetMotionId(m_eggMecaParam->m_motion, 0);
        if (current ==
            (u16)(m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_SHOOT_START)) {
            if (stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                         m_eggMecaParam->m_motionIdBase +
                                             EggMecaModeCtrlUnit::MOTION_SHOOT);
                stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
                m_eggMecaParam->m_requestedIronBallState = EggMecaCtrlUnit_IronBall::STATE_THROW;
                AudioManager::Instance()->Play(SE_ZC055_HAMMER5,
                                               &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                m_eggMecaParam->m_turnStopped = 1;
                switch (g_gameState.currentStage.stageNumber) {
                case 310:
                    MessageManager::Instance()->EntryMessage(0xC0, 0, 0, 0);
                    break;
                case 411:
                    MessageManager::Instance()->EntryMessage(0xCC, 0, 0, 0);
                    break;
                case 511:
                    break;
                }
            }
        } else if (current ==
                   (u16)(m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_SHOOT)) {
            if (stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                         m_eggMecaParam->m_motionIdBase +
                                             EggMecaModeCtrlUnit::MOTION_SHOOT_END);
                stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
                m_eggMecaParam->m_turnStopped = 0;
                m_eggMecaParam->m_turnSpeedDegrees = m_eggMecaParam->m_params.turnSpeed;
                AudioManager::Instance()->Play(SE_ZC056_HAMMER6,
                                               &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        } else if (stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_SHOOT, 0x1C);

class EggMecaModeCtrlUnit_ATK_MOVE : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_MOVE(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase +
                                     EggMecaModeCtrlUnit::MOTION_ATK_MOVE);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 0;
        m_eggMecaParam->m_damageDisabled = 1;
        m_eggMecaParam->m_rollingUpper = 1;
        m_time = 0.0f;
        m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
    }
    virtual ~EggMecaModeCtrlUnit_ATK_MOVE() {}

    /* Requests MODE_WAIT once m_time reaches m_params.attackMoveTime. */
    virtual bool Update(float arg) {
        m_time += g_gameState.frameTime.character.time;
        if (m_time >= m_eggMecaParam->m_params.attackMoveTime) {
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
        }
        return false;
    }

    /* 0x0C */ float m_time;
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_MOVE, 0x20);

class EggMecaModeCtrlUnit_ATK_BOMB : public EggMecaCtrlUnit {
  public:
    /* Starts MOTION_HAMMER and launches m_params.bombCount bombs around the boss at even angles
     * from its heading, at the speed m_params.bombAngularSpeed below half health and 0 otherwise;
     * plays SE_ZC058_DEVIDE1 and queues message 0xCB (MessageManager::EntryMessage). */
    EggMecaModeCtrlUnit_ATK_BOMB(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion, m_eggMecaParam->m_motionIdBase +
                                                               EggMecaModeCtrlUnit::MOTION_HAMMER);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 0;
        m_eggMecaParam->m_turnSpeedDegrees = m_eggMecaParam->m_params.turnSpeed;
        if (m_eggMecaParam->m_params.bombCount > 0) {
            float speed;
            float step = 2.0f * g_pi / m_eggMecaParam->m_params.bombCount;
            if (m_eggMecaParam->m_hp < 0.5f * m_eggMecaParam->m_fullHp) {
                speed = m_eggMecaParam->m_params.bombAngularSpeed;
            } else {
                speed = 0.0f;
            }
            for (int i = 0; i < m_eggMecaParam->m_params.bombCount; i++) {
                m_eggMecaParam->m_ctrlUnits->PushBack(boost::shared_ptr<BossCtrlUnit>(
                    new EggMecaCtrlUnit_Bomb(m_eggMecaParam, m_eggMecaParam->m_charInfo->m_position,
                                             step * i + m_eggMecaParam->m_charInfo->m_rotation.y,
                                             speed)));
            }
        }
        AudioManager::Instance()->Play(SE_ZC058_DEVIDE1, &m_eggMecaParam->m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
        MessageManager::Instance()->EntryMessage(0xCB, 0, 0, 0);
    }
    virtual ~EggMecaModeCtrlUnit_ATK_BOMB() {}
    /* At the end of MOTION_HAMMER, start MOTION_HAMMER_END and play SE_ZC059_DEVIDE2. At the end of
     * any other motion, request MODE_WAIT. */
    virtual bool Update(float arg) {
        u16 current = stMtnGetMotionId(m_eggMecaParam->m_motion, 0);
        EggMecaVarParam *param = m_eggMecaParam;

        /* Matching workaround: start with the boss-relative motion number and add the
         * base to the 16-bit ID. A single initializer changes the comparison registers.
         * Revisit if the original boss motion interface is recovered. */
        u16 openingMotion = EggMecaModeCtrlUnit::MOTION_HAMMER;
        openingMotion += param->m_motionIdBase;

        if (current == openingMotion) {
            if (stMtnControlWorkFlag(param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                         m_eggMecaParam->m_motionIdBase +
                                             EggMecaModeCtrlUnit::MOTION_HAMMER_END);
                stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
                AudioManager::Instance()->Play(SE_ZC059_DEVIDE2,
                                               &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        } else if (stMtnControlWorkFlag(param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_BOMB, 0x1C);

/* The laser attack: MOTION_LASER_START, then MOTION_LASER while both lasers fire. */
class EggMecaModeCtrlUnit_ATK_LASER : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_LASER(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase +
                                     EggMecaModeCtrlUnit::MOTION_LASER_START);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 1;
        m_eggMecaParam->m_turnSpeedDegrees = m_eggMecaParam->m_params.laserReadyTurnSpeed;
    }
    virtual ~EggMecaModeCtrlUnit_ATK_LASER() {}

    /* At the end of MOTION_LASER_START, start MOTION_LASER, ask both lasers to charge
     * (m_requestedLaserStates) and play SE_ZC060_LASER1. During other motions, play SE_ZC061_LASER2
     * while the first laser fires and request MODE_WAIT when both lasers are off. */
    virtual bool Update(float arg) {
        u16 current = stMtnGetMotionId(m_eggMecaParam->m_motion, 0);
        EggMecaVarParam *param = m_eggMecaParam;

        /* Matching workaround: add the motion base as in ATK_BOMB::Update above. */
        u16 openingMotion = EggMecaModeCtrlUnit::MOTION_LASER_START;
        openingMotion += param->m_motionIdBase;

        if (current == openingMotion) {
            if (stMtnControlWorkFlag(param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                         m_eggMecaParam->m_motionIdBase +
                                             EggMecaModeCtrlUnit::MOTION_LASER);
                stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
                m_eggMecaParam->m_turnSpeedDegrees = m_eggMecaParam->m_params.laserTurnSpeed;
                m_eggMecaParam->m_requestedLaserStates[1] = EggMecaCtrlUnit_Laser::STATE_CHARGE;
                m_eggMecaParam->m_requestedLaserStates[0] = EggMecaCtrlUnit_Laser::STATE_CHARGE;
                AudioManager::Instance()->Play(SE_ZC060_LASER1,
                                               &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        } else if (param->m_laserStates[0] == EggMecaCtrlUnit_Laser::STATE_FIRE) {
            AudioManager::Instance()->Play(SE_ZC061_LASER2, &param->m_charInfo->m_position, this,
                                           SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
        } else if (param->m_laserStates[0] == EggMecaCtrlUnit_Laser::STATE_OFF &&
                   param->m_laserStates[1] == EggMecaCtrlUnit_Laser::STATE_OFF) {
            param->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_LASER, 0x1C);

class EggMecaModeCtrlUnit_ATK_JUMP : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_ATK_JUMP(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase +
                                     EggMecaModeCtrlUnit::MOTION_JUMP_START);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 1;
        // Case 411 has no break, so stage 411 requests message 0xD7 twice.
        switch (g_gameState.currentStage.stageNumber) {
        case 310:
            MessageManager::Instance()->EntryMessage(0xBF, 0, 0, 0);
            break;
        case 411:
            MessageManager::Instance()->EntryMessage(0xD7, 0, 0, 0);
        case 511:
            MessageManager::Instance()->EntryMessage(0xD7, 0, 0, 0);
            break;
        }
        AudioManager::Instance()->Play(SE_ZC051_HAMMER1, &m_eggMecaParam->m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
    }
    virtual ~EggMecaModeCtrlUnit_ATK_JUMP() {}

    /* MOTION_JUMP_START crouches; at its end the boss jumps (MOTION_JUMP) towards the player under
     * m_params.gravity. On landing it plays MOTION_LANDING, SE_ZC052_HAMMER2 and a rumble; the
     * landing motion adds a shock wave when m_motionAttribute asks for one and ends with
     * MODE_WAIT. */
    virtual bool Update(float arg) {
        u16 current = stMtnGetMotionId(m_eggMecaParam->m_motion, 0);
        EggMecaVarParam *param = m_eggMecaParam;
        if (current == (u16)(param->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_JUMP_START)) {
            if (stMtnControlWorkFlag(param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                param = m_eggMecaParam;
                if (CalcJumpVelocity(param->m_targetDistance - param->m_params.landingDistance,
                                     param->m_params.jumpHeight, param->m_charInfo->m_rotation.y,
                                     param->m_params.gravity, &param->m_charInfo->m_velocity)) {
                    stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS,
                                                -1, -1);
                    stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                             m_eggMecaParam->m_motionIdBase +
                                                 EggMecaModeCtrlUnit::MOTION_JUMP);
                    stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
                    m_eggMecaParam->m_charInfo->m_acceleration =
                        Vector3(0.0f, -m_eggMecaParam->m_params.gravity, 0.0f);
                    IntegrateMotion(&m_eggMecaParam->m_charInfo->m_position,
                                    &m_eggMecaParam->m_charInfo->m_velocity,
                                    &m_eggMecaParam->m_charInfo->m_acceleration, 0.0f,
                                    g_gameState.frameTime.character.time);
                }
            }
        } else if (current == (u16)(param->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_JUMP)) {
            IntegrateMotion(&param->m_charInfo->m_position, &param->m_charInfo->m_velocity,
                            &param->m_charInfo->m_acceleration, 0.0f,
                            g_gameState.frameTime.character.time);
            if (m_eggMecaParam->m_charInfo->m_position.y <= 0.0f) {
                m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
                m_eggMecaParam->m_charInfo->m_velocity.y = 0.0f;
                stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                         m_eggMecaParam->m_motionIdBase +
                                             EggMecaModeCtrlUnit::MOTION_LANDING);
                stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
                m_eggMecaParam->m_turnStopped = 0;
                m_eggMecaParam->m_turnSpeedDegrees = m_eggMecaParam->m_params.landingTurnSpeed;
                AudioManager::Instance()->Play(SE_ZC052_HAMMER2,
                                               &m_eggMecaParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
                Vibration::StartWithPos(8, &m_eggMecaParam->m_charInfo->m_position,
                                        Vibration::PAD_ALL);
            }
        } else {
            if (param->m_motionAttribute) {
                if (param->m_motionAttribute->kind == 1) {
                    m_eggMecaParam->m_ctrlUnits->PushBack(
                        boost::shared_ptr<BossCtrlUnit>(new EggMecaCtrlUnit_ShockWave(
                            m_eggMecaParam, EGG_MECA_EFFECT_EGGSHOCKWAVE_A)));
                    AudioManager::Instance()->Play(SE_ZC053_HAMMER3,
                                                   &m_eggMecaParam->m_charInfo->m_position, 0,
                                                   SE_OPTION_POSITION);
                }
                m_eggMecaParam->m_motionAttribute = 0;
            }
            if (stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
            }
        }
        return false;
    }

    /* Sets velocity for a jump of the given height that covers distance along angle under
     * gravity: the upward speed reaches height, and the horizontal speed is distance over the
     * later time the jump returns to the ground. Returns false without a positive flight time
     * (behaviour from the body). */
    bool CalcJumpVelocity(float distance, float height, float angle, float gravity,
                          Vector3 *velocity) {
        velocity->y = std::sqrt(2.0f * gravity * height);
        float root0;
        float root1;
        float time;
        if (SolveQuadratic(0.5f * -gravity, velocity->y, 0.0f, &root0, &root1)) {
            time = root0 > root1 ? root0 : root1;
        } else {
            return false;
        }
        if (time == 0.0f) {
            return false;
        }
        ScaledSinCos(&velocity->x, &velocity->z, angle, -(distance / time));
        return true;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_ATK_JUMP, 0x1C);

class EggMecaModeCtrlUnit_START : public EggMecaCtrlUnit {
  public:
    /* Plays MOTION_START with its camera motion, clears BossVarParam::m_battleActive, sets
     * m_auraVisible and passes the boss's CSD file with "bchara" and "open" to CreateCsdOneShot;
     * the destructor restores the three flags. */
    EggMecaModeCtrlUnit_START(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion, m_eggMecaParam->m_motionIdBase +
                                                               EggMecaModeCtrlUnit::MOTION_START);
        m_eggMecaParam->m_damageDisabled = 1;
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 1;
        m_eggMecaParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_eggMecaParam, EggMecaFile::CAM_EGGBOSS_START_CAMERA1_SNB, 0.5f, 0.5f));
        m_eggMecaParam->m_battleActive = 0;
        m_eggMecaParam->m_auraVisible = 1;
        CreateCsdOneShot("CsdFiles/BChara_EBreaker", "bchara", "open");
    }
    virtual ~EggMecaModeCtrlUnit_START() {
        m_eggMecaParam->m_damageDisabled = 0;
        m_eggMecaParam->m_battleActive = 1;
        m_eggMecaParam->m_auraVisible = 0;
    }

    /* Requests MODE_WAIT at the end of the opening motion. */
    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_START, 0x1C);

/* The half-health event: the motion m_params.belowHalfMotion with camera motion
 * m_params.belowHalfCameraMotion, then MOTION_WAIT, then MODE_WAIT. */
class EggMecaModeCtrlUnit_BELOW_HALF : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_BELOW_HALF(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 20.0f);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                 m_eggMecaParam->m_motionIdBase +
                                     m_eggMecaParam->m_params.belowHalfMotion);
        m_eggMecaParam->m_damageDisabled = 1;
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 1;
        m_eggMecaParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_eggMecaParam, m_eggMecaParam->m_params.belowHalfCameraMotion, 0.0f, 0.0f));
        m_eggMecaParam->m_battleActive = 0;
        m_eggMecaParam->m_auraVisible = 1;
        m_eggMecaParam->m_attacksCanceled = 1;
        switch (g_gameState.currentStage.stageNumber) {
        case 310:
            MessageManager::Instance()->EntryMessage(0xBD, 0, 0, 0);
            break;
        case 411:
            MessageManager::Instance()->EntryMessage(0xC9, 0, 0, 0);
            break;
        case 511:
            MessageManager::Instance()->EntryMessage(0xD5, 0, 0, 0);
            break;
        }
    }
    virtual ~EggMecaModeCtrlUnit_BELOW_HALF() {
        m_eggMecaParam->m_damageDisabled = 0;
        m_eggMecaParam->m_battleActive = 1;
        m_eggMecaParam->m_auraVisible = 0;
        m_eggMecaParam->m_attacksCanceled = 0;
    }

    /* At the end of the event motion starts MOTION_WAIT and puts the boss on the ground below
     * node 0xD48; at the end of MOTION_WAIT requests MODE_WAIT. */
    virtual bool Update(float arg) {
        u16 eventMotion = m_eggMecaParam->m_motionIdBase + m_eggMecaParam->m_params.belowHalfMotion;
        if (eventMotion == stMtnGetMotionId(m_eggMecaParam->m_motion, 0)) {
            if (stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                stMtnRequestSingleMotion(m_eggMecaParam->m_motion,
                                         m_eggMecaParam->m_motionIdBase +
                                             EggMecaModeCtrlUnit::MOTION_WAIT);
                RwMatrix matrix;
                MotionTransform *transform = stMtnGetNodeTransform(m_eggMecaParam->m_motion, 0xD48);
                MotionMatrixToRwMatrix(&matrix, &transform->matrix);
                m_eggMecaParam->m_charInfo->m_position.x = matrix.pos.x;
                m_eggMecaParam->m_charInfo->m_position.y = 0.0f;
                m_eggMecaParam->m_charInfo->m_position.z = matrix.pos.z;
            }
        } else {
            u16 landingMotion = m_eggMecaParam->m_motionIdBase + EggMecaModeCtrlUnit::MOTION_WAIT;
            if (landingMotion == stMtnGetMotionId(m_eggMecaParam->m_motion, 0) &&
                stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_WAIT;
            }
        }
        return false;
    }
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_BELOW_HALF, 0x1C);

/* The defeat: MOTION_DEATH with its camera motion. */
class EggMecaModeCtrlUnit_DEATH : public EggMecaCtrlUnit {
  public:
    EggMecaModeCtrlUnit_DEATH(EggMecaVarParam *param)
        : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_finished(false) {
        stMtnPrepareBlendWithTarget(m_eggMecaParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_eggMecaParam->m_motion, 0, 10.0f);
        stMtnRequestSingleMotion(m_eggMecaParam->m_motion, m_eggMecaParam->m_motionIdBase +
                                                               EggMecaModeCtrlUnit::MOTION_DEATH);
        m_eggMecaParam->m_damageDisabled = 1;
        m_eggMecaParam->m_moveStopped = 1;
        m_eggMecaParam->m_turnStopped = 1;
        m_eggMecaParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_eggMecaParam, EggMecaFile::CAM_EGGBOSS_DEAD_CAMERA1_SNB, 1.0f, 1.0f));
        m_eggMecaParam->m_battleActive = 0;
        m_eggMecaParam->m_auraVisible = 1;
        m_eggMecaParam->m_attacksCanceled = 1;
        switch (g_gameState.currentStage.stageNumber) {
        case 310:
            MessageManager::Instance()->EntryMessage(0xBE, 0, 0, 0);
            break;
        case 411:
            MessageManager::Instance()->EntryMessage(0xCA, 0, 0, 0);
            break;
        case 511:
            MessageManager::Instance()->EntryMessage(0xD6, 0, 0, 0);
            break;
        }
        //! @bug COMMON_EFFECT_BOSS_END is an effect of the common file, but this asks the file of
        //! the boss (enemy/boss/Boss0310.one), which has no number above 32. So nothing is created,
        //! and m_effect stays empty.
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<Effect::System::EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo),
            COMMON_EFFECT_BOSS_END);

        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());
        if (effect) {
            Matrix34 matrix;
            MotionTransform *transform = stMtnGetNodeTransform(m_eggMecaParam->m_motion, 40);
            MotionMatrixToMatrix34(&matrix, &transform->matrix);
            effect->SetBaseMatrix(matrix);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
    }
    virtual ~EggMecaModeCtrlUnit_DEATH() {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }

    /* When a motion event payload is pending (EggMecaVarParam::m_motionAttribute), makes the pads
     * vibrate and clears it; once at the end of the motion, requests StageAction::Goal. */
    virtual bool Update(float arg) {
        if (m_eggMecaParam->m_motionAttribute) {
            Vibration::Start(8, Vibration::PAD_ALL);
            m_eggMecaParam->m_motionAttribute = 0;
        }
        if (!m_finished &&
            stMtnControlWorkFlag(m_eggMecaParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
            m_finished = true;
        }
        return false;
    }

    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x14 */ bool m_finished; /* set by Update after the request (name inferred) */
};
CHECK_SIZEOF(EggMecaModeCtrlUnit_DEATH, 0x28);

#endif
