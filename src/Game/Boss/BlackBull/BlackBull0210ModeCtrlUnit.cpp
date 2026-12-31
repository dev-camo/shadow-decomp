/* BlackBull0210ModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_BULL_0210
 * boss, and the units it creates for each mode, BlackBull0210ModeCtrlUnit_WAIT to _MOVETEST (see
 * BlackBull0210ModeCtrlUnit.h). File name inferred from the classes. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BlackBull/BlackBull0210ModeCtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBull0210CtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBullCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Gadget/Common/SetControl.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Common/MessageManager.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;

Vector3 g_blackBull0210Waypoints[8] = {
    Vector3(0.0f, 0.0f, 680.0f),    Vector3(680.0f, 0.0f, 680.0f),  Vector3(680.0f, 0.0f, 0.0f),
    Vector3(680.0f, 0.0f, -680.0f), Vector3(0.0f, 0.0f, -680.0f),   Vector3(-680.0f, 0.0f, -680.0f),
    Vector3(-680.0f, 0.0f, 0.0f),   Vector3(-680.0f, 0.0f, 680.0f),
};

BlackBull0210ModeCtrlUnit_MOVETEST::~BlackBull0210ModeCtrlUnit_MOVETEST() {}

bool BlackBull0210ModeCtrlUnit_MOVETEST::Update(float arg) {
    m_blackBull0210Param->m_goalPosition = m_blackBull0210Param->m_targetPosition;
    m_blackBull0210Param->m_goalPosition.y = m_blackBull0210Param->m_homePosition.y;
    m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    return false;
}

BlackBull0210ModeCtrlUnit_START::~BlackBull0210ModeCtrlUnit_START() {
    m_blackBull0210Param->m_damageDisabled = 0;
    m_blackBull0210Param->m_neckTrackEnabled = 1;
    m_blackBull0210Param->m_battleActive = 1;
}

/* Vibrates the pad once when the variables' m_motionAttribute is set, and requests WAIT when the
 * motion ends. */
bool BlackBull0210ModeCtrlUnit_START::Update(float arg) {
    if (m_blackBull0210Param->m_motionAttribute) {
        Vibration::Start(12, Vibration::PAD_ALL);
        m_blackBull0210Param->m_motionAttribute = 0;
    }
    if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        m_blackBull0210Param->m_skipWaitDelay = 1;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE::~BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE() {
    m_blackBull0210Param->m_eyeTrackEnabled = 1;
    m_blackBull0210Param->m_neckTrackEnabled = 1;
}

/* When the variables' m_motionAttribute is set, fires a fireball (KIND_WAVE_RING) straight down
 * from the translation of model frame 5030 at the speed in m_params.fireBallSpeed. Requests WAIT
 * when the motion ends. */
bool BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE::Update(float arg) {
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
    if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_ATK_WAVERING::~BlackBull0210ModeCtrlUnit_ATK_WAVERING() {
    m_blackBull0210Param->m_eyeTrackEnabled = 1;
    m_blackBull0210Param->m_neckTrackEnabled = 1;
}

/* When the variables' m_motionAttribute is set, fires a fireball (KIND_WAVE_RING_WALLS) from the
 * translation of model frame 5030 towards a point 80 units below the boss's position, at
 * m_params.fireBallSpeed, and restarts the motion (blending over m_params.waveringBlendFrames
 * frames) until m_params.waveringShotCount fireballs are out. Requests WAIT when the motion ends.
 */
bool BlackBull0210ModeCtrlUnit_ATK_WAVERING::Update(float arg) {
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
            stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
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
    if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_ATK_BREATH::~BlackBull0210ModeCtrlUnit_ATK_BREATH() {}

/* When the variables' m_motionAttribute is set, fires a fireball (KIND_EXPLOSION) from the
 * translation of model frame 5030 along its z axis (the negated third column of its matrix), at the
 * speed in m_params.fireBallSpeed. Requests WAIT when the motion ends. */
bool BlackBull0210ModeCtrlUnit_ATK_BREATH::Update(float arg) {
    if (m_blackBull0210Param->m_motionAttribute) {
        MotionTransform *transform = stMtnGetNodeTransform(m_blackBull0210Param->m_motion, 5030);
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
    if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_DEATH::~BlackBull0210ModeCtrlUnit_DEATH() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* When m_motionAttribute is set, creates the effect of the variables' launch info at the boss's
 * position on the ground. Once within 60 frames of the motion's end, requests StageAction::Goal,
 * just once. */
bool BlackBull0210ModeCtrlUnit_DEATH::Update(float arg) {
    if (m_blackBull0210Param->m_motionAttribute) {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_blackBull0210Param->m_effectLaunchInfo),
            BLACK_BULL_EFFECT_DEAD);
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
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

BlackBull0210ModeCtrlUnit_BELOW_HALF::~BlackBull0210ModeCtrlUnit_BELOW_HALF() {
    m_blackBull0210Param->m_damageDisabled = 0;
    m_blackBull0210Param->m_neckTrackEnabled = 1;
    m_blackBull0210Param->m_battleActive = 1;
    MessageManager::Instance()->Enable();
    MessageManager::Instance()->EntryMessage(166, 2, 0, 0);
    MessageManager::Instance()->Disable();
}

/* Blends from BKBOSS2C_DAMAGE into BKBOSS2C_FLY when the first ends, and requests ESCAPE when the
 * second ends. */
bool BlackBull0210ModeCtrlUnit_BELOW_HALF::Update(float arg) {
    u16 motionId = m_blackBull0210Param->m_motionIdBase + BlackBull0210Motion::BKBOSS2C_DAMAGE;
    u16 current = stMtnGetMotionId(m_blackBull0210Param->m_motion, 0);
    if (motionId == current) {
        if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            stMtnPrepareBlendWithTarget(m_blackBull0210Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestBlendFrame(m_blackBull0210Param->m_motion, 0, 20.0f);
            stMtnRequestSingleMotion(m_blackBull0210Param->m_motion,
                                     m_blackBull0210Param->m_motionIdBase +
                                         BlackBull0210Motion::BKBOSS2C_FLY);
        }
    } else {
        motionId = m_blackBull0210Param->m_motionIdBase + BlackBull0210Motion::BKBOSS2C_FLY;
        current = stMtnGetMotionId(m_blackBull0210Param->m_motion, 0);
        if (motionId == current && stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 6,
                                                        ST_MTN_FLAG_CTRL_READ) != 0) {
            m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
        }
    }
    return false;
}

/* Plays voice 169 (at or below half health) or 168 when the hit count reached the limit in
 * m_params.maxComboHits and no dizzy unit runs, then clears the variables' m_damageDisabled; does
 * nothing when it is clear. */
BlackBull0210ModeCtrlUnit_GET_ATK::~BlackBull0210ModeCtrlUnit_GET_ATK() {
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
 * m_damageDisabled and plays the voice of the destructor. When the motion ends, requests DIZZY once
 * the hit count reached m_params.maxComboHits, GET_COMBO before; near its end it slows the motion
 * down. */
bool BlackBull0210ModeCtrlUnit_GET_ATK::Update(float arg) {
    if (m_blackBull0210Param->m_damageDisabled) {
        m_time += g_gameState.frameTime.play.time;
        if (m_time > m_blackBull0210Param->m_params.hitInvincibleTime &&
            m_blackBull0210Param->m_comboDamage <= m_blackBull0210Param->m_params.maxComboDamage) {
            m_blackBull0210Param->m_damageDisabled = 0;
            if (!m_blackBull0210Param->m_dizzyActive &&
                m_blackBull0210Param->m_comboHits >= m_blackBull0210Param->m_params.maxComboHits) {
                if (m_blackBull0210Param->m_hp / m_blackBull0210Param->m_fullHp <= 0.5f) {
                    MessageManager::Instance()->EntryMessage(169, 2, 0, 0);
                } else {
                    MessageManager::Instance()->EntryMessage(168, 2, 0, 0);
                }
            }
        }
    }
    if (stMtnControlWorkFlag(m_blackBull0210Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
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

BlackBull0210ModeCtrlUnit_GET_COMBO::~BlackBull0210ModeCtrlUnit_GET_COMBO() {}

/* Requests ESCAPE (with the variables' m_damageDisabled set and the hit count cleared) once
 * m_comboDamage passes m_params.maxComboDamage or the hit count reaches m_params.maxComboHits, or
 * (clearing only the hit count) when m_playerOnGround is set. */
bool BlackBull0210ModeCtrlUnit_GET_COMBO::Update(float arg) {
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

BlackBull0210ModeCtrlUnit_DIZZY::~BlackBull0210ModeCtrlUnit_DIZZY() {
    m_blackBull0210Param->m_neckTrackEnabled = 1;
}

/* Requests ESCAPE (with the variables' m_damageDisabled set and the hit count cleared) once the
 * dizzy unit has finished (m_dizzyFinished). */
bool BlackBull0210ModeCtrlUnit_DIZZY::Update(float arg) {
    if (m_blackBull0210Param->m_dizzyFinished) {
        m_blackBull0210Param->m_damageDisabled = 1;
        m_blackBull0210Param->m_comboHits = 0;
        m_blackBull0210Param->m_dizzyActive = 0;
        m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_ESCAPE::~BlackBull0210ModeCtrlUnit_ESCAPE() {
    m_blackBull0210Param->m_neckTrackEnabled = 1;
}

/* Clears the damage accumulators m_comboDamage and m_weaponDamage and requests WAIT (with
 * m_skipWaitDelay set) once the distance to the point (m_goalDistance) is below
 * m_params.arrivalDistance. */
bool BlackBull0210ModeCtrlUnit_ESCAPE::Update(float arg) {
    m_blackBull0210Param->m_comboDamage = 0.0f;
    m_blackBull0210Param->m_weaponDamage = 0.0f;
    if (m_blackBull0210Param->m_goalDistance < m_blackBull0210Param->m_params.arrivalDistance) {
        m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        m_blackBull0210Param->m_skipWaitDelay = 1;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_CHASE::~BlackBull0210ModeCtrlUnit_CHASE() {}

/* Requests WAIT (with m_skipWaitDelay set) once the distance to the point (m_goalDistance) is below
 * m_params.arrivalDistance. */
bool BlackBull0210ModeCtrlUnit_CHASE::Update(float arg) {
    if (m_blackBull0210Param->m_goalDistance < m_blackBull0210Param->m_params.arrivalDistance) {
        m_blackBull0210Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        m_blackBull0210Param->m_skipWaitDelay = 1;
    }
    return false;
}

BlackBull0210ModeCtrlUnit_EDIT::~BlackBull0210ModeCtrlUnit_EDIT() {}

bool BlackBull0210ModeCtrlUnit_EDIT::Update(float arg) {
    return false;
}

BlackBull0210ModeCtrlUnit_WAIT::~BlackBull0210ModeCtrlUnit_WAIT() {}

/* Chooses the next mode: ESCAPE when accumulated damage passed its limit (m_comboDamage above
 * m_params.maxComboDamage, or m_weaponDamage above 0); nothing more until m_playerOnGround is set;
 * ATK_CLOSERANGE when m_targetDistance is below m_params.closeRangeDistance; CHASE when the turn to
 * m_targetOrbitAngle exceeds 90 degrees at or below half health or 45 degrees otherwise. Once the
 * boss faces its target within m_params.turnMotionAngle degrees (m_remainingTurn), it starts event
 * 2 * (point + 1), one less when turning left, ending another one first (m_activeEventId keeps the
 * running event, -1 when none), and when m_waitTimer has run out it attacks: ATK_WAVERING at or
 * below half health, ATK_BREATH otherwise. */
bool BlackBull0210ModeCtrlUnit_WAIT::Update(float arg) {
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

/* Modes 1, 3 to 11 and 13 to 15 select a unit; any other value, including MODE_NONE, MODE_WAIT
 * and MODE_ATK_CHARGE, gives WAIT. */
BossCtrlUnit *BlackBull0210ModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    default:
        return new BlackBull0210ModeCtrlUnit_WAIT(m_blackBull0210Param);
    case MODE_EDIT:
        return new BlackBull0210ModeCtrlUnit_EDIT(m_blackBull0210Param);
    case MODE_CHASE:
        return new BlackBull0210ModeCtrlUnit_CHASE(m_blackBull0210Param);
    case MODE_ESCAPE:
        return new BlackBull0210ModeCtrlUnit_ESCAPE(m_blackBull0210Param);
    case MODE_DIZZY:
        return new BlackBull0210ModeCtrlUnit_DIZZY(m_blackBull0210Param);
    case MODE_GET_COMBO:
        return new BlackBull0210ModeCtrlUnit_GET_COMBO(m_blackBull0210Param);
    case MODE_GET_ATK:
        return new BlackBull0210ModeCtrlUnit_GET_ATK(m_blackBull0210Param);
    case MODE_BELOW_HALF:
        return new BlackBull0210ModeCtrlUnit_BELOW_HALF(m_blackBull0210Param);
    case MODE_DEATH:
        return new BlackBull0210ModeCtrlUnit_DEATH(m_blackBull0210Param);
    case MODE_ATK_BREATH:
        return new BlackBull0210ModeCtrlUnit_ATK_BREATH(m_blackBull0210Param);
    case MODE_ATK_WAVERING:
        return new BlackBull0210ModeCtrlUnit_ATK_WAVERING(m_blackBull0210Param);
    case MODE_ATK_CLOSERANGE:
        return new BlackBull0210ModeCtrlUnit_ATK_CLOSERANGE(m_blackBull0210Param);
    case MODE_START:
        return new BlackBull0210ModeCtrlUnit_START(m_blackBull0210Param);
    case MODE_MOVETEST:
        return new BlackBull0210ModeCtrlUnit_MOVETEST(m_blackBull0210Param);
    }
}

BlackBull0210ModeCtrlUnit::~BlackBull0210ModeCtrlUnit() {}

bool BlackBull0210ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
