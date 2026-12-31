/* BlackDoomModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_DOOM boss, and
 * the units it creates for each mode, BlackDoomModeCtrlUnit_WAIT to _MOVETEST (see
 * BlackDoomModeCtrlUnit.h). File name inferred from the classes. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BlackDoom/BlackDoomModeCtrlUnitModes.h"
#include "Game/Boss/BlackDoom/BlackDoomCtrlUnit.h"
#include "Game/Boss/BlackDoom/BlackDoomVarParam.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Random.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;

BlackDoomModeCtrlUnit_MOVETEST::~BlackDoomModeCtrlUnit_MOVETEST() {}

/* Releases the first alter ego slot once, sets the alter ego count from the settings when they
 * give one, and requests MODE_WAIT at once. */
bool BlackDoomModeCtrlUnit_MOVETEST::Update(float arg) {
    m_blackDoomParam->m_moveAcceleration = m_blackDoomParam->m_params.moveAcceleration;
    if (m_blackDoomParam->m_activeAlterEgoCount == 0 &&
        m_blackDoomParam->m_alterEgos[0].m_state == BlackDoomAlterEgoSlot::STATE_IDLE) {
        m_blackDoomParam->m_alterEgos[0].m_state = BlackDoomAlterEgoSlot::STATE_SPAWN;
        if (m_blackDoomParam->m_params.alterEgoCountOverride >= 0) {
            m_blackDoomParam->m_targetAlterEgoCount =
                m_blackDoomParam->m_params.alterEgoCountOverride;
        }
    }
    m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
    return false;
}

BlackDoomModeCtrlUnit_DEATH::~BlackDoomModeCtrlUnit_DEATH() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool BlackDoomModeCtrlUnit_DEATH::Update(float arg) {
    if (!m_goalRequested) {
        MotionRange range;
        stMtnGetRange(m_blackDoomParam->m_motion, 0, &range);
        if (range.currentFrame > range.endFrame - 60.0f) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
            m_goalRequested = 1;
        }
    }
    return false;
}

BlackDoomModeCtrlUnit_BELOW_HALF::~BlackDoomModeCtrlUnit_BELOW_HALF() {
    m_blackDoomParam->m_damageDisabled = 0;
    m_blackDoomParam->m_battleActive = 1;
}

/* Blends from BLACKDOOM_DAMAGE to BLACKDOOM_STAND when the first ends, and requests MODE_WAIT when
 * the second ends. */
bool BlackDoomModeCtrlUnit_BELOW_HALF::Update(float arg) {
    u16 motionId = m_blackDoomParam->m_motionIdBase + BlackDoomMotion::BLACKDOOM_DAMAGE;
    u16 current = stMtnGetMotionId(m_blackDoomParam->m_motion, 0);
    if (motionId == current) {
        if (stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 20.0f);
            stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                     m_blackDoomParam->m_motionIdBase +
                                         BlackDoomMotion::BLACKDOOM_STAND);
        }
    } else {
        motionId = m_blackDoomParam->m_motionIdBase + BlackDoomMotion::BLACKDOOM_STAND;
        current = stMtnGetMotionId(m_blackDoomParam->m_motion, 0);
        if (motionId == current &&
            stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 6, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
        }
    }
    return false;
}

BlackDoomModeCtrlUnit_START::~BlackDoomModeCtrlUnit_START() {
    m_blackDoomParam->m_damageDisabled = 0;
    m_blackDoomParam->m_battleActive = 1;
}

bool BlackDoomModeCtrlUnit_START::Update(float arg) {
    if (stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackDoomModeCtrlUnit_ATK_BOOMERANG::~BlackDoomModeCtrlUnit_ATK_BOOMERANG() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
    m_blackDoomParam->m_sinceAttackTime = 0.0f;
}

/* Keeps the effect above the boss. When the motion event arrives, throws a boomerang from below
 * the boss's height towards m_targetPosition (on the ground plane, at the speed in the settings)
 * and stops the effect; requests MODE_GET_COMBO when the motion ends. */
bool BlackDoomModeCtrlUnit_ATK_BOOMERANG::Update(float arg) {
    m_effectPosition = m_blackDoomParam->m_charInfo->m_position;
    m_effectPosition.y = 5.0f + (100.0f + m_blackDoomParam->m_homePosition.y);
    if (m_blackDoomParam->m_motionAttribute) {
        Vector3 position(m_blackDoomParam->m_charInfo->m_position);
        position.y = m_blackDoomParam->m_homePosition.y - 35.0f;
        Vector3 velocity(m_blackDoomParam->m_targetPosition - position);
        velocity.y = 0.0f;
        velocity = velocity.Normalized() * m_blackDoomParam->m_params.boomerangSpeed;
        m_blackDoomParam->AddCtrlUnit(
            new BlackDoomCtrlUnit_Boomerang(m_blackDoomParam, &position, &velocity));
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
        m_blackDoomParam->m_motionAttribute = 0;
        m_blackDoomParam->m_damageDisabled = 0;
    }
    if (stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_GET_COMBO;
    }
    return false;
}

BlackDoomModeCtrlUnit_ATK_METEOR::~BlackDoomModeCtrlUnit_ATK_METEOR() {
    boost::shared_ptr<EffectElement> effect;
    for (int i = 0; i < 5; i++) {
        effect = m_effects[i].lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }
    m_blackDoomParam->m_sinceAttackTime = 0.0f;
}

/* A motion event of kind 1 lights the point it names; one of kind 2 starts the drop. Then every
 * interval from the settings a meteor falls from a random point towards m_targetPosition, until
 * none is left, when it requests MODE_GET_COMBO. */
bool BlackDoomModeCtrlUnit_ATK_METEOR::Update(float arg) {
    m_time -= arg;
    UpdatePoints();
    if (m_charging) {
        AudioManager::Instance()->Play(SE_ZG049_BLACKHOLE_LP,
                                       &m_blackDoomParam->m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    }
    if (!m_dropping) {
        const EnemyMotionAttribute *event = m_blackDoomParam->m_motionAttribute;
        if (event) {
            if (event->kind == 1) {
                /* The event's point index is used unchecked: the motion data must give 0 to 4. */
                int point = event->parameter;
                boost::shared_ptr<EffectElement> effect;
                m_effects[point] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->m_effectLaunchInfo),
                    BLACK_DOOM_EFFECT_BLACK_HOLE);
                effect = m_effects[point].lock();
                if (effect) {
                    effect->SetTranslationSource(&m_points[point]);
                    effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
                }
                m_charging = true;
            } else if (event->kind == EnemyMotionAttribute::ATTACK) {
                m_dropping = true;
                m_blackDoomParam->m_damageDisabled = 0;
            }
            m_blackDoomParam->m_motionAttribute = 0;
        }
    }
    if (m_dropping && m_time < 0.0f) {
        if (m_remaining == 0) {
            m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_GET_COMBO;
            return false;
        }
        Vector3 velocity(m_blackDoomParam->m_targetPosition - m_points[m_point]);
        velocity = velocity.Normalized() * m_blackDoomParam->m_params.meteorSpeed;
        m_blackDoomParam->AddCtrlUnit(
            new BlackDoomCtrlUnit_Meteor(m_blackDoomParam, &m_points[m_point], &velocity));
        m_remaining--;
        //! @bug As in the constructor, a result of 1.0f gives point 5, past m_points; builds
        //! without SHADOW_MATCHING keep the last point.
        m_point = static_cast<int>(5.0f * RandomFloat());
#ifndef SHADOW_MATCHING
        if (m_point > 4) {
            m_point = 4;
        }
#endif
        m_time = m_blackDoomParam->m_params.meteorDropInterval;
    }
    stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ);
    return false;
}

BlackDoomModeCtrlUnit_ATK_DISK::~BlackDoomModeCtrlUnit_ATK_DISK() {
    boost::shared_ptr<EffectElement> effect;
    for (int i = 0; i < 2; i++) {
        effect = m_effects[i].lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }
    m_blackDoomParam->m_sinceAttackTime = 0.0f;
}

/* When the motion event arrives, throws a disk from the current hand towards m_targetPosition
 * (on the ground plane, at the speed in the settings) and switches hands; while disks are left it
 * restarts the throw motion. Requests MODE_GET_COMBO when the motion ends. */
bool BlackDoomModeCtrlUnit_ATK_DISK::Update(float arg) {
    UpdateHands();
    AudioManager::Instance()->Play(SE_ZG049_BLACKHOLE_LP, &m_blackDoomParam->m_charInfo->m_position,
                                   this, SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    if (m_blackDoomParam->m_motionAttribute) {
        Vector3 velocity(m_blackDoomParam->m_targetPosition - m_hands[m_hand]);
        velocity.y = 0.0f;
        velocity = velocity.Normalized() * m_blackDoomParam->m_params.diskSpeed;
        m_blackDoomParam->AddCtrlUnit(
            new BlackDoomCtrlUnit_Disk(m_blackDoomParam, &m_hands[m_hand], &velocity));
        m_remaining--;
        m_blackDoomParam->m_motionAttribute = 0;
        m_hand = m_hand == 0 ? 1 : 0;
        if (m_remaining != 0) {
            MotionRange range;
            stMtnGetRange(m_blackDoomParam->m_motion, 0, &range);
            float blend = m_blackDoomParam->m_params.diskThrowRewindFrames;
            if (blend > m_blackDoomParam->m_params.diskThrowMaxBlendFrames) {
                blend = m_blackDoomParam->m_params.diskThrowMaxBlendFrames;
            }
            float start = range.currentFrame - m_blackDoomParam->m_params.diskThrowRewindFrames;
            stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, blend);
            stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                     m_blackDoomParam->m_motionIdBase +
                                         BlackDoomMotion::BLACKDOOM_ATTACKA);
            if (start > 0.0f) {
                stMtnRequestCurrentFrame(m_blackDoomParam->m_motion, 0, start);
            }
        }
        m_blackDoomParam->m_damageDisabled = 0;
    }
    if (stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_GET_COMBO;
    }
    return false;
}

BlackDoomModeCtrlUnit_ATK_READY::~BlackDoomModeCtrlUnit_ATK_READY() {}

/* STATE_WAIT_FADE_IN waits for the variables' m_alpha to reach 1. When m_activeAlterEgoCount is
 * zero and the first alter ego slot is idle, it releases that slot and sets the alter ego count
 * m_targetAlterEgoCount: from the settings when they give one (m_attackWait keeps its value),
 * otherwise from the boss's health, with the wait m_attackWait from the settings. At a quarter of
 * the health or less the count keeps its value unless it is above 6; then it is capped at 6 and
 * the wait is raised to at least 1 instead of being taken from the settings. STATE_WAIT_ALTER_EGOS
 * waits until m_activeAlterEgoCount reaches the count. STATE_SELECT_ATTACK starts with m_time at
 * the wait, so the first choice is immediate. Each choice picks an attack at random among those
 * not chosen since the flags were last cleared (MODE_ATK_DISK, MODE_ATK_METEOR and
 * MODE_ATK_BOOMERANG). When the count is not zero and the first alter ego slot is waiting
 * (STATE_FOLLOW), the attack goes to the last waiting slot; otherwise the boss requests it for
 * itself, counts it in m_targetAlterEgoCount and shortens the wait by 0.2. When the draw rounds to
 * 1 no attack is chosen: the boss path then requests MODE_NONE, and the alter-ego path changes no
 * slot. */
bool BlackDoomModeCtrlUnit_ATK_READY::Update(float arg) {
    switch (m_state) {
    case STATE_WAIT_FADE_IN:
        if (m_blackDoomParam->m_alpha < 1.0f) {
            break;
        }
        if (m_blackDoomParam->m_activeAlterEgoCount == 0 &&
            m_blackDoomParam->m_alterEgos[0].m_state == BlackDoomAlterEgoSlot::STATE_IDLE) {
            m_blackDoomParam->m_alterEgos[0].m_state = BlackDoomAlterEgoSlot::STATE_SPAWN;
            if (m_blackDoomParam->m_params.alterEgoCountOverride >= 0) {
                m_blackDoomParam->m_targetAlterEgoCount =
                    m_blackDoomParam->m_params.alterEgoCountOverride;
            } else {
                /* m_fullHp is assumed nonzero: the division is not guarded. */
                float health = m_blackDoomParam->m_hp / m_blackDoomParam->m_fullHp;
                if (health > 0.75f) {
                    m_blackDoomParam->m_targetAlterEgoCount = 0;
                    m_blackDoomParam->m_attackWait = m_blackDoomParam->m_params.attackSelectWait;
                } else if (health > 0.5f) {
                    m_blackDoomParam->m_targetAlterEgoCount = 1;
                    m_blackDoomParam->m_attackWait = m_blackDoomParam->m_params.attackSelectWait;
                } else if (health > 0.25f) {
                    m_blackDoomParam->m_targetAlterEgoCount = 2;
                    m_blackDoomParam->m_attackWait = m_blackDoomParam->m_params.attackSelectWait;
                } else if (m_blackDoomParam->m_targetAlterEgoCount > 6) {
                    m_blackDoomParam->m_targetAlterEgoCount = 6;
                    if (m_blackDoomParam->m_attackWait < 1.0f) {
                        m_blackDoomParam->m_attackWait = 1.0f;
                    }
                } else {
                    m_blackDoomParam->m_attackWait = m_blackDoomParam->m_params.attackSelectWait;
                }
            }
        }
        if (m_blackDoomParam->m_targetAlterEgoCount == 0) {
            m_state = STATE_SELECT_ATTACK;
            m_time = m_blackDoomParam->m_attackWait;
        } else {
            m_state = STATE_WAIT_ALTER_EGOS;
        }
        break;
    case STATE_WAIT_ALTER_EGOS:
        if (m_blackDoomParam->m_activeAlterEgoCount >= m_blackDoomParam->m_targetAlterEgoCount) {
            m_state = STATE_SELECT_ATTACK;
            m_time = m_blackDoomParam->m_attackWait;
        }
        break;
    case STATE_SELECT_ATTACK:
        m_time += arg;
        if (m_time < m_blackDoomParam->m_attackWait) {
            break;
        }
        {
            int i;
            int available = 0;
            m_time = 0.0f;
            for (i = 0; i < 3; i++) {
                if (!m_blackDoomParam->m_attackUsed[i]) {
                    available++;
                }
            }
            if (available == 0) {
                available = 3;
                m_blackDoomParam->m_attackUsed[2] = 0;
                m_blackDoomParam->m_attackUsed[1] = 0;
                m_blackDoomParam->m_attackUsed[0] = 0;
            }
            /* RandomFloat() can round to 1.0f. Then choice equals available and no attack is
             * chosen: the boss path below requests MODE_NONE and the alter-ego path changes no slot
             * (unchecked in the original). */
            int choice = static_cast<int>(available * RandomFloat());
            int skipped;
            int mode = BlackDoomCtrlUnit::MODE_NONE;
            for (i = 0, skipped = 0; i < 3; i++) {
                if (!m_blackDoomParam->m_attackUsed[i]) {
                    if (skipped == choice) {
                        switch (i) {
                        case 0:
                            mode = BlackDoomCtrlUnit::MODE_ATK_DISK;
                            break;
                        case 1:
                            mode = BlackDoomCtrlUnit::MODE_ATK_METEOR;
                            break;
                        case 2:
                            mode = BlackDoomCtrlUnit::MODE_ATK_BOOMERANG;
                            break;
                        }
                        m_blackDoomParam->m_attackUsed[i] = 1;
                        break;
                    }
                    skipped++;
                }
            }
            if (m_blackDoomParam->m_targetAlterEgoCount != 0 &&
                m_blackDoomParam->m_alterEgos[0].m_state == BlackDoomAlterEgoSlot::STATE_FOLLOW) {
                /* The count is assumed to be at most the 10 slots: it is capped at 6 only in the
                 * low-health case of STATE_WAIT_FADE_IN, and the choices below increment it
                 * unchecked. */
                for (i = m_blackDoomParam->m_targetAlterEgoCount - 1; i >= 0; i--) {
                    if (m_blackDoomParam->m_alterEgos[i].m_state ==
                        BlackDoomAlterEgoSlot::STATE_FOLLOW) {
                        switch (mode) {
                        case BlackDoomCtrlUnit::MODE_ATK_DISK:
                            m_blackDoomParam->m_alterEgos[i].m_state =
                                BlackDoomAlterEgoSlot::STATE_ATK_DISK;
                            break;
                        case BlackDoomCtrlUnit::MODE_ATK_METEOR:
                            m_blackDoomParam->m_alterEgos[i].m_state =
                                BlackDoomAlterEgoSlot::STATE_ATK_METEOR;
                            break;
                        case BlackDoomCtrlUnit::MODE_ATK_BOOMERANG:
                            m_blackDoomParam->m_alterEgos[i].m_state =
                                BlackDoomAlterEgoSlot::STATE_ATK_BOOMERANG;
                            break;
                        }
                        break;
                    }
                }
            } else {
                m_blackDoomParam->m_nextMode = mode;
                m_blackDoomParam->m_targetAlterEgoCount++;
                m_blackDoomParam->m_attackWait -= 0.2f;
            }
        }
        break;
    }
    return false;
}

BlackDoomModeCtrlUnit_GET_ATK::~BlackDoomModeCtrlUnit_GET_ATK() {
    m_blackDoomParam->m_damageDisabled = 0;
}

/* While the variables' m_damageDisabled is set, counts the time and clears it once the time passes
 * hitInvincibleTime and both m_comboDamage and m_sinceAttackTime are within their limits. Requests
 * MODE_GET_COMBO when the motion ends; near its end it slows the motion down. */
bool BlackDoomModeCtrlUnit_GET_ATK::Update(float arg) {
    if (m_blackDoomParam->m_damageDisabled) {
        m_time += g_gameState.frameTime.play.time;
        if (m_time > m_blackDoomParam->m_params.hitInvincibleTime &&
            m_blackDoomParam->m_comboDamage <= m_blackDoomParam->m_params.maxComboDamage &&
            m_blackDoomParam->m_sinceAttackTime <= m_blackDoomParam->m_params.maxComboTime) {
            m_blackDoomParam->m_damageDisabled = 0;
        }
    }
    if (stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        stMtnAbortBlend(m_blackDoomParam->m_motion, 0);
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_GET_COMBO;
    } else {
        MotionRange range;
        stMtnGetRange(m_blackDoomParam->m_motion, 0, &range);
        if (range.currentFrame > range.endFrame - 4.0f) {
            stMtnRequestNodeBlendRatio(m_blackDoomParam->m_motion, 0, 5010, 0.0f,
                                       (range.endFrame - range.currentFrame) / 4.0f);
        }
    }
    return false;
}

BlackDoomModeCtrlUnit_GET_COMBO::~BlackDoomModeCtrlUnit_GET_COMBO() {}

/* Requests MODE_WAIT (with the variables' m_damageDisabled and m_fadeOut set, playing
 * SE_ZG046_BDMOVE1 unless m_fadeOut already was) once m_comboDamage or m_sinceAttackTime passes its
 * limit in the settings, or m_comboHits reaches its limit. */
bool BlackDoomModeCtrlUnit_GET_COMBO::Update(float arg) {
    if (m_blackDoomParam->m_comboDamage > m_blackDoomParam->m_params.maxComboDamage) {
        m_blackDoomParam->m_damageDisabled = 1;
        if (!m_blackDoomParam->m_fadeOut) {
            AudioManager::Instance()->Play(
                SE_ZG046_BDMOVE1, &m_blackDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        m_blackDoomParam->m_fadeOut = 1;
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
        return false;
    }
    if (m_blackDoomParam->m_comboHits >= m_blackDoomParam->m_params.maxComboHits) {
        m_blackDoomParam->m_damageDisabled = 1;
        if (!m_blackDoomParam->m_fadeOut) {
            AudioManager::Instance()->Play(
                SE_ZG046_BDMOVE1, &m_blackDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        m_blackDoomParam->m_fadeOut = 1;
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
        return false;
    }
    if (m_blackDoomParam->m_sinceAttackTime > m_blackDoomParam->m_params.maxComboTime) {
        m_blackDoomParam->m_damageDisabled = 1;
        if (!m_blackDoomParam->m_fadeOut) {
            AudioManager::Instance()->Play(
                SE_ZG046_BDMOVE1, &m_blackDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        m_blackDoomParam->m_fadeOut = 1;
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackDoomModeCtrlUnit_EDIT::~BlackDoomModeCtrlUnit_EDIT() {}

bool BlackDoomModeCtrlUnit_EDIT::Update(float arg) {
    return false;
}

BlackDoomModeCtrlUnit_WAIT::~BlackDoomModeCtrlUnit_WAIT() {}

/* Requests MODE_ATK_READY after the wait in the settings, scaled by the variables'
 * m_damageWaitScale and m_healthWaitScale, while m_activeAlterEgoCount is zero. */
bool BlackDoomModeCtrlUnit_WAIT::Update(float arg) {
    m_time += arg;
    float wait = m_blackDoomParam->m_params.waitTime;
    wait *= m_blackDoomParam->m_damageWaitScale;
    wait *= m_blackDoomParam->m_healthWaitScale;
    if (m_time < wait) {
        return false;
    }
    if (m_blackDoomParam->m_activeAlterEgoCount == 0) {
        m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_ATK_READY;
    }
    return false;
}

BossCtrlUnit *BlackDoomModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    /* MODE_NONE, MODE_WAIT and any number outside the enumeration give WAIT. */
    case MODE_NONE:
    case MODE_WAIT:
    default:
        return new BlackDoomModeCtrlUnit_WAIT(m_blackDoomParam);
    case MODE_EDIT:
        return new BlackDoomModeCtrlUnit_EDIT(m_blackDoomParam);
    case MODE_GET_COMBO:
        return new BlackDoomModeCtrlUnit_GET_COMBO(m_blackDoomParam);
    case MODE_GET_ATK:
        return new BlackDoomModeCtrlUnit_GET_ATK(m_blackDoomParam);
    case MODE_ATK_READY:
        return new BlackDoomModeCtrlUnit_ATK_READY(m_blackDoomParam);
    case MODE_ATK_DISK:
        return new BlackDoomModeCtrlUnit_ATK_DISK(m_blackDoomParam);
    case MODE_ATK_METEOR:
        return new BlackDoomModeCtrlUnit_ATK_METEOR(m_blackDoomParam);
    case MODE_ATK_BOOMERANG:
        return new BlackDoomModeCtrlUnit_ATK_BOOMERANG(m_blackDoomParam);
    case MODE_START:
        return new BlackDoomModeCtrlUnit_START(m_blackDoomParam);
    case MODE_BELOW_HALF:
        return new BlackDoomModeCtrlUnit_BELOW_HALF(m_blackDoomParam);
    case MODE_DEATH:
        return new BlackDoomModeCtrlUnit_DEATH(m_blackDoomParam);
    case MODE_MOVETEST:
        return new BlackDoomModeCtrlUnit_MOVETEST(m_blackDoomParam);
    }
}

BlackDoomModeCtrlUnit::~BlackDoomModeCtrlUnit() {}

bool BlackDoomModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
