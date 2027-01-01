#ifndef GAME_BOSS_BLACKDOOM_BLACKDOOMMODECTRLUNITMODES_H
#define GAME_BOSS_BLACKDOOM_BLACKDOOMMODECTRLUNITMODES_H

#include "Game/Boss/BlackDoom/BlackDoomModeCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/GameInfo/CsdOneShot.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/GameState/GameState.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Math/Random.h"
#include "Game/Common/MessageManager.h"
#include "Game/Boss/BlackDoom/BlackDoomCtrlUnit.h"
#include "Game/Boss/BlackDoom/BlackDoomVarParam.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Motion/MotionRange.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* Header name inferred: only the mode-unit file uses these classes, so they are kept apart from
 * BlackDoomModeCtrlUnit.h, which the BLACK_DOOM unit includes for the inline constructor. */

/* The units that BlackDoomModeCtrlUnit::CreateUnit creates, one for each mode (class names and
 * bases from RTTI). As for the other bosses, a unit requests the next mode by storing a
 * BlackDoomCtrlUnit::Mode value in BossVarParam::m_nextMode (see BossVarParam; the word "mode" is
 * inferred from the class names). All their methods are inline: the copies the linker keeps follow
 * CreateUnit in the mode-unit file. The motions are numbered from the base id at
 * BossVarParam::m_motionIdBase: a unit passes that word plus a BlackDoomMotion::Id as a 16-bit
 * motion id. Several constructors also play a voice line chosen by the stage number (the three
 * Black Doom stages 610, 616 and 617). */

class BlackDoomModeCtrlUnit_WAIT : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_WAIT(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_time(0.0f) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_turnStopped = 0;
        m_blackDoomParam->m_comboHits = 0;
        m_time = 0.0f;
        m_blackDoomParam->m_moveAcceleration = m_blackDoomParam->m_params.moveAcceleration;
    }

    virtual ~BlackDoomModeCtrlUnit_WAIT() {}

    /* Requests MODE_ATK_READY after the wait in the settings, scaled by the variables'
     * m_damageWaitScale and m_healthWaitScale, while m_activeAlterEgoCount is zero. */
    virtual bool Update(float arg) {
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

    /* The time spent in this mode (name inferred). */
    /* 0x0C */ float m_time;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_WAIT, 0x20);

class BlackDoomModeCtrlUnit_EDIT : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_EDIT(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_STAND);
        m_blackDoomParam->m_moveStopped = 1;
        m_blackDoomParam->m_turnStopped = 1;
    }

    virtual ~BlackDoomModeCtrlUnit_EDIT() {}

    virtual bool Update(float arg) {
        return false;
    }
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_EDIT, 0x1C);

class BlackDoomModeCtrlUnit_GET_COMBO : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_GET_COMBO(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_STAND);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 30.0f);
    }

    virtual ~BlackDoomModeCtrlUnit_GET_COMBO() {}

    /* Requests MODE_WAIT (with the variables' m_damageDisabled and m_fadeOut set, playing
     * SE_ZG046_BDMOVE1 unless m_fadeOut already was) once m_comboDamage or m_sinceAttackTime passes
     * its limit in the settings, or m_comboHits reaches its limit. */
    virtual bool Update(float arg) {
        if (m_blackDoomParam->m_comboDamage > m_blackDoomParam->m_params.maxComboDamage) {
            m_blackDoomParam->m_damageDisabled = 1;
            if (!m_blackDoomParam->m_fadeOut) {
                AudioManager::Instance()->Play(SE_ZG046_BDMOVE1,
                                               &m_blackDoomParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
            m_blackDoomParam->m_fadeOut = 1;
            m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
            return false;
        }
        if (m_blackDoomParam->m_comboHits >= m_blackDoomParam->m_params.maxComboHits) {
            m_blackDoomParam->m_damageDisabled = 1;
            if (!m_blackDoomParam->m_fadeOut) {
                AudioManager::Instance()->Play(SE_ZG046_BDMOVE1,
                                               &m_blackDoomParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
            m_blackDoomParam->m_fadeOut = 1;
            m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
            return false;
        }
        if (m_blackDoomParam->m_sinceAttackTime > m_blackDoomParam->m_params.maxComboTime) {
            m_blackDoomParam->m_damageDisabled = 1;
            if (!m_blackDoomParam->m_fadeOut) {
                AudioManager::Instance()->Play(SE_ZG046_BDMOVE1,
                                               &m_blackDoomParam->m_charInfo->m_position, 0,
                                               SE_OPTION_POSITION);
            }
            m_blackDoomParam->m_fadeOut = 1;
            m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_GET_COMBO, 0x1C);

class BlackDoomModeCtrlUnit_GET_ATK : public BlackDoomCtrlUnit {
  public:
    /* Starts BLACKDOOM_HIT from its first frame, blending into it unless it is already playing. */
    BlackDoomModeCtrlUnit_GET_ATK(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        u16 motionId = m_blackDoomParam->m_motionIdBase + BlackDoomMotion::BLACKDOOM_HIT;
        u16 current = stMtnGetMotionId(m_blackDoomParam->m_motion, 0);
        if (motionId != current) {
            stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_PARA, -1, -1);
            stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                     m_blackDoomParam->m_motionIdBase +
                                         BlackDoomMotion::BLACKDOOM_HIT);
            stMtnRequestBlendRatio(m_blackDoomParam->m_motion, 0, 0.0f);
            stMtnRequestNodeBlendRatio(m_blackDoomParam->m_motion, 0, 30, 0.0f, 1.0f);
        } else {
            stMtnRequestCurrentFrame(m_blackDoomParam->m_motion, 0, 0.0f);
        }
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        m_blackDoomParam->m_turnStopped = 0;
        m_blackDoomParam->m_comboHits++;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            AudioManager::Instance()->PlaySerif(0xC0D, 0, -1);
            break;
        case 616:
            AudioManager::Instance()->PlaySerif(0xC83, 0, -1);
            break;
        case 617:
            AudioManager::Instance()->PlaySerif(0xC95, 0, -1);
            break;
        }
        //! @bug m_time is not set here, but Update adds to it while the variables' m_damageDisabled
        //! is set, which this constructor does: the first updates add the frame time to whatever
        //! the allocation held.
#ifndef SHADOW_MATCHING
        m_time = 0.0f;
#endif
    }

    virtual ~BlackDoomModeCtrlUnit_GET_ATK() {
        m_blackDoomParam->m_damageDisabled = 0;
    }

    /* While the variables' m_damageDisabled is set, counts the time and clears it once the time
     * passes hitInvincibleTime and both m_comboDamage and m_sinceAttackTime are within their
     * limits. Requests MODE_GET_COMBO when the motion ends; near its end it slows the motion
     * down. */
    virtual bool Update(float arg) {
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

    /* The time since the mode started, counted while the variables' m_damageDisabled is set (name
     * inferred). */
    /* 0x0C */ float m_time;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_GET_ATK, 0x20);

/* Chooses the next attack after a wait (behaviour from Update). */
class BlackDoomModeCtrlUnit_ATK_READY : public BlackDoomCtrlUnit {
  public:
    /* Mode states stored in m_state (names inferred from Update; m_state stays s32 because the PS2
     * release SLUS-21261 accesses it as a four-byte word at 0x567318, 0x5697C4, 0x56984C,
     * 0x569A40, and 0x569A58). */
    enum State { STATE_WAIT_FADE_IN = 0, STATE_WAIT_ALTER_EGOS = 1, STATE_SELECT_ATTACK = 2 };

    BlackDoomModeCtrlUnit_ATK_READY(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_STAND);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 10.0f);
        if (m_blackDoomParam->m_fadeOut) {
            AudioManager::Instance()->Play(
                SE_ZG047_BDMOVE2, &m_blackDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
        }
        m_blackDoomParam->m_fadeOut = 0;
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_turnStopped = 0;
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveAcceleration = m_blackDoomParam->m_params.moveAcceleration;
        m_blackDoomParam->m_comboDamage = 0.0f;
        m_state = STATE_WAIT_FADE_IN;
    }

    virtual ~BlackDoomModeCtrlUnit_ATK_READY() {}

    /* STATE_WAIT_FADE_IN waits for the variables' m_alpha to reach 1. When m_activeAlterEgoCount is
     * zero and the first alter ego slot is idle, it releases that slot and sets the alter ego count
     * m_targetAlterEgoCount: from the settings when they give one (m_attackWait keeps its value),
     * otherwise from the boss's health, with the wait m_attackWait from the settings. At a quarter
     * of the health or less the count keeps its value unless it is above 6; then it is capped at 6
     * and the wait is raised to at least 1 instead of being taken from the settings.
     * STATE_WAIT_ALTER_EGOS waits until m_activeAlterEgoCount reaches the count.
     * STATE_SELECT_ATTACK starts with m_time at the wait, so the first choice is immediate. Each
     * choice picks an attack at random among those not chosen since the flags were last cleared
     * (MODE_ATK_DISK, MODE_ATK_METEOR and MODE_ATK_BOOMERANG). When the count is not zero and the
     * first alter ego slot is waiting (STATE_FOLLOW), the attack goes to the last waiting slot;
     * otherwise the boss requests it for itself, counts it in m_targetAlterEgoCount and shortens
     * the wait by 0.2. When the draw rounds to 1 no attack is chosen: the boss path then requests
     * MODE_NONE, and the alter-ego path changes no slot. */
    virtual bool Update(float arg) {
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
                        m_blackDoomParam->m_attackWait =
                            m_blackDoomParam->m_params.attackSelectWait;
                    } else if (health > 0.5f) {
                        m_blackDoomParam->m_targetAlterEgoCount = 1;
                        m_blackDoomParam->m_attackWait =
                            m_blackDoomParam->m_params.attackSelectWait;
                    } else if (health > 0.25f) {
                        m_blackDoomParam->m_targetAlterEgoCount = 2;
                        m_blackDoomParam->m_attackWait =
                            m_blackDoomParam->m_params.attackSelectWait;
                    } else if (m_blackDoomParam->m_targetAlterEgoCount > 6) {
                        m_blackDoomParam->m_targetAlterEgoCount = 6;
                        if (m_blackDoomParam->m_attackWait < 1.0f) {
                            m_blackDoomParam->m_attackWait = 1.0f;
                        }
                    } else {
                        m_blackDoomParam->m_attackWait =
                            m_blackDoomParam->m_params.attackSelectWait;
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
            if (m_blackDoomParam->m_activeAlterEgoCount >=
                m_blackDoomParam->m_targetAlterEgoCount) {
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
                 * chosen: the boss path below requests MODE_NONE and the alter-ego path changes no
                 * slot (unchecked in the original). */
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
                    m_blackDoomParam->m_alterEgos[0].m_state ==
                        BlackDoomAlterEgoSlot::STATE_FOLLOW) {
                    /* The count is assumed to be at most the 10 slots: it is capped at 6 only in
                     * the low-health case of STATE_WAIT_FADE_IN, and the choices below increment it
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

    /* The time waited in STATE_SELECT_ATTACK (name inferred). Set to the variables' m_attackWait
     * when STATE_SELECT_ATTACK begins and counted up from there; not set by the constructor
     * (Update writes it before it reads it). */
    /* 0x0C */ float m_time;
    /* Current mode state (State; see Update). */
    /* 0x10 */ s32 m_state;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_ATK_READY, 0x24);

/* Throws two disks, one from each hand, when the motion event at the variables' m_motionAttribute
 * arrives (behaviour from Update; member names inferred). */
class BlackDoomModeCtrlUnit_ATK_DISK : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_ATK_DISK(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        m_blackDoomParam->m_turnStopped = 0;
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                 m_blackDoomParam->m_motionIdBase +
                                     BlackDoomMotion::BLACKDOOM_ATTACKA);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 10.0f);
        UpdateHands();
        boost::shared_ptr<Effect::System::EffectElement> effect;
        for (int i = 0; i < 2; i++) {
            m_effects[i] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                    m_blackDoomParam->m_effectLaunchInfo),
                BLACK_DOOM_EFFECT_BLACK_HOLE);
            effect = m_effects[i].lock();
            if (effect) {
                effect->SetTranslationSource(&m_hands[i]);
                effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
            }
        }
        m_blackDoomParam->m_motionAttribute = 0;
        m_remaining = 2;
        //! @bug RandomFloat() can round to 1.0f, giving hand 2, past m_hands: the original does
        //! not check it. Builds without SHADOW_MATCHING keep the last hand instead.
        m_hand = static_cast<int>(2.0f * RandomFloat());
#ifndef SHADOW_MATCHING
        if (m_hand > 1) {
            m_hand = 1;
        }
#endif
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(255, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(373, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(387, 0, 0, 0);
            break;
        }
    }

    virtual ~BlackDoomModeCtrlUnit_ATK_DISK() {
        boost::shared_ptr<Effect::System::EffectElement> effect;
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
     * (on the ground plane, at the speed in the settings) and switches hands; while disks are left
     * it restarts the throw motion. Requests MODE_GET_COMBO when the motion ends. */
    virtual bool Update(float arg) {
        UpdateHands();
        AudioManager::Instance()->Play(SE_ZG049_BLACKHOLE_LP,
                                       &m_blackDoomParam->m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
        if (m_blackDoomParam->m_motionAttribute) {
            Vector3 velocity(m_blackDoomParam->m_targetPosition - m_hands[m_hand]);
            velocity.y = 0.0f;
            velocity = velocity.Normalized() * m_blackDoomParam->m_params.diskSpeed;
            m_blackDoomParam->AddCtrlUnit(
                new BlackDoomCtrlUnit_Disk(m_blackDoomParam, &m_hands[m_hand], &velocity));
            m_remaining--;
            m_blackDoomParam->m_motionAttribute = 0;
            m_hand = m_hand ? 0 : 1;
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

    /* Places the two hands at their offsets from the boss, turned with it (name inferred). */
    void UpdateHands() {
        Matrix34 matrix(g_identityMatrix);
        matrix.Translate(m_blackDoomParam->m_charInfo->m_position);
        matrix.RotateY(m_blackDoomParam->m_charInfo->m_rotation.y);
        Vector3 offsets[2] = {
            Vector3(30.0f, 20.0f, 0.0f),
            Vector3(-30.0f, 20.0f, 0.0f),
        };
        for (int i = 0; i < 2; i++) {
            m_hands[i] = matrix.TransformPoint(offsets[i]);
        }
    }

    /* 0x0C */ Vector3 m_hands[2];
    /* 0x24 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[2];
    /* The disks still to throw. */
    /* 0x34 */ s32 m_remaining;
    /* The hand of the next disk (0 or 1); the first is random, then they alternate. */
    /* 0x38 */ s32 m_hand;
};
CHECK_SIZEOF_GC(BlackDoomModeCtrlUnit_ATK_DISK, 0x4C);
CHECK_SIZEOF_PS2(BlackDoomModeCtrlUnit_ATK_DISK, 0x60);

/* Drops five meteors from five points around the boss, one at a time, once the motion event at
 * the variables' m_motionAttribute says so (behaviour from Update; member names inferred). */
class BlackDoomModeCtrlUnit_ATK_METEOR : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_ATK_METEOR(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        m_blackDoomParam->m_turnStopped = 0;
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                 m_blackDoomParam->m_motionIdBase +
                                     BlackDoomMotion::BLACKDOOM_ATTACKC);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 10.0f);
        UpdatePoints();
        m_blackDoomParam->m_motionAttribute = 0;
        m_remaining = 5;
        //! @bug RandomFloat() can round to 1.0f, giving point 5, past m_points: the original
        //! does not check it. Builds without SHADOW_MATCHING keep the last point instead.
        m_point = static_cast<int>(5.0f * RandomFloat());
#ifndef SHADOW_MATCHING
        if (m_point > 4) {
            m_point = 4;
        }
#endif
        m_dropping = false;
        m_charging = false;
        m_time = 0.0f;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(256, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(374, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(388, 0, 0, 0);
            break;
        }
    }

    virtual ~BlackDoomModeCtrlUnit_ATK_METEOR() {
        boost::shared_ptr<Effect::System::EffectElement> effect;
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
    virtual bool Update(float arg) {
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
                    /* The event's point index is used unchecked: the motion data must give 0 to
                     * 4. */
                    int point = event->parameter;
                    boost::shared_ptr<Effect::System::EffectElement> effect;
                    m_effects[point] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                        boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                            m_blackDoomParam->m_effectLaunchInfo),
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

    /* Places the five points at their offsets from the boss, turned with it (name inferred). */
    void UpdatePoints() {
        Matrix34 matrix(g_identityMatrix);
        matrix.Translate(m_blackDoomParam->m_charInfo->m_position);
        matrix.RotateY(m_blackDoomParam->m_charInfo->m_rotation.y);
        Vector3 offsets[5] = {
            Vector3(-25.0f, 10.0f, 0.0f), Vector3(-30.0f, 45.0f, 0.0f), Vector3(0.0f, 60.0f, 0.0f),
            Vector3(30.0f, 45.0f, 0.0f),  Vector3(25.0f, 10.0f, 0.0f),
        };
        for (int i = 0; i < 5; i++) {
            m_points[i] = matrix.TransformPoint(offsets[i]);
        }
    }

    /* 0x0C */ Vector3 m_points[5];
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[5];
    /* The time to the next meteor. */
    /* 0x70 */ float m_time;
    /* Set by the motion event of kind 2: the meteors start to drop. */
    /* 0x74 */ bool m_dropping;
    /* Set by the first motion event of kind 1: the charge sound loops from then on. */
    /* 0x75 */ bool m_charging;
    /* The meteors still to drop. */
    /* 0x78 */ s32 m_remaining;
    /* The point of the next meteor, chosen at random each time. */
    /* 0x7C */ s32 m_point;
};
CHECK_SIZEOF_GC(BlackDoomModeCtrlUnit_ATK_METEOR, 0x90);
CHECK_SIZEOF_PS2(BlackDoomModeCtrlUnit_ATK_METEOR, 0xB0);

/* Throws one boomerang at the player when the motion event at the variables' m_motionAttribute
 * arrives (behaviour from Update; member names inferred). */
class BlackDoomModeCtrlUnit_ATK_BOOMERANG : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_ATK_BOOMERANG(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_moveAcceleration = 0.0f;
        m_blackDoomParam->m_turnStopped = 0;
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                 m_blackDoomParam->m_motionIdBase +
                                     BlackDoomMotion::BLACKDOOM_ATTACKB);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 10.0f);
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                m_blackDoomParam->m_effectLaunchInfo),
            BLACK_DOOM_EFFECT_AT_PRE_BOOMERANG);
        boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
        if (effect) {
            m_effectPosition = m_blackDoomParam->m_charInfo->m_position;
            m_effectPosition.y = 5.0f + (100.0f + m_blackDoomParam->m_homePosition.y);
            effect->SetTranslationSource(&m_effectPosition);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        AudioManager::Instance()->Play(
            SE_ZG055_BOOMERANG1, &m_blackDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
        m_blackDoomParam->m_motionAttribute = 0;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(257, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(375, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(389, 0, 0, 0);
            break;
        }
    }

    virtual ~BlackDoomModeCtrlUnit_ATK_BOOMERANG() {
        boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
        m_blackDoomParam->m_sinceAttackTime = 0.0f;
    }

    /* Keeps the effect above the boss. When the motion event arrives, throws a boomerang from below
     * the boss's height towards m_targetPosition (on the ground plane, at the speed in the
     * settings) and stops the effect; requests MODE_GET_COMBO when the motion ends. */
    virtual bool Update(float arg) {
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
            boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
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

    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Above the boss: Update keeps it there. */
    /* 0x14 */ Vector3 m_effectPosition;
};
CHECK_SIZEOF_GC(BlackDoomModeCtrlUnit_ATK_BOOMERANG, 0x30);
CHECK_SIZEOF_PS2(BlackDoomModeCtrlUnit_ATK_BOOMERANG, 0x40);

class BlackDoomModeCtrlUnit_START : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_START(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_START);
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveStopped = 1;
        m_blackDoomParam->m_turnStopped = 1;
        m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackDoomParam, BlackDoomFile::BKLASTBOSS_START_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackDoomParam->m_battleActive = 0;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(251, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(369, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(383, 0, 0, 0);
            break;
        }
        CreateCsdOneShot("CsdFiles/BChara_BDoom", "bchara", "open");
    }

    virtual ~BlackDoomModeCtrlUnit_START() {
        m_blackDoomParam->m_damageDisabled = 0;
        m_blackDoomParam->m_battleActive = 1;
    }

    virtual bool Update(float arg) {
        if (stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
        }
        return false;
    }
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_START, 0x1C);

class BlackDoomModeCtrlUnit_BELOW_HALF : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_BELOW_HALF(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
        stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 20.0f);
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion, m_blackDoomParam->m_motionIdBase +
                                                                 BlackDoomMotion::BLACKDOOM_DAMAGE);
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveStopped = 1;
        m_blackDoomParam->m_turnStopped = 1;
        m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackDoomParam, BlackDoomFile::BKLASTBOSS_DAMAGE_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackDoomParam->m_battleActive = 0;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(253, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(371, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(385, 0, 0, 0);
            break;
        }
        Vibration::Start(12, Vibration::PAD_ALL);
    }

    virtual ~BlackDoomModeCtrlUnit_BELOW_HALF() {
        m_blackDoomParam->m_damageDisabled = 0;
        m_blackDoomParam->m_battleActive = 1;
    }

    /* Blends from BLACKDOOM_DAMAGE to BLACKDOOM_STAND when the first ends, and requests MODE_WAIT
     * when the second ends. */
    virtual bool Update(float arg) {
        u16 motionId = m_blackDoomParam->m_motionIdBase + BlackDoomMotion::BLACKDOOM_DAMAGE;
        if (motionId == stMtnGetMotionId(m_blackDoomParam->m_motion, 0)) {
            if (stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
                0) {
                stMtnPrepareBlendWithTarget(m_blackDoomParam->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                            -1);
                stMtnRequestBlendFrame(m_blackDoomParam->m_motion, 0, 20.0f);
                stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                         m_blackDoomParam->m_motionIdBase +
                                             BlackDoomMotion::BLACKDOOM_STAND);
            }
        } else {
            motionId = m_blackDoomParam->m_motionIdBase + BlackDoomMotion::BLACKDOOM_STAND;
            if (motionId == stMtnGetMotionId(m_blackDoomParam->m_motion, 0) &&
                stMtnControlWorkFlag(m_blackDoomParam->m_motion, 0, 6, ST_MTN_FLAG_CTRL_READ) !=
                    0) {
                m_blackDoomParam->m_nextMode = BlackDoomCtrlUnit::MODE_WAIT;
            }
        }
        return false;
    }
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_BELOW_HALF, 0x1C);

class BlackDoomModeCtrlUnit_DEATH : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_DEATH(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param), m_goalRequested(0) {
        stMtnRequestSingleMotion(m_blackDoomParam->m_motion,
                                 m_blackDoomParam->m_motionIdBase + BlackDoomMotion::BLACKDOOM_END);
        m_blackDoomParam->m_charInfo->m_position.y = 0.0f;
        m_blackDoomParam->m_damageDisabled = 1;
        m_blackDoomParam->m_moveStopped = 1;
        m_blackDoomParam->m_turnStopped = 1;
        m_blackDoomParam->AddCtrlUnit(new BossCtrlUnit_PlayCameraMotion(
            m_blackDoomParam, BlackDoomFile::BKLASTBOSS_END_CAMERA1_SNB, 0.0f, 0.0f));
        m_blackDoomParam->m_battleActive = 0;
        switch (g_gameState.currentStage.stageNumber) {
        case 610:
            MessageManager::Instance()->EntryMessage(254, 0, 0, 0);
            break;
        case 616:
            MessageManager::Instance()->EntryMessage(372, 0, 0, 0);
            break;
        case 617:
            MessageManager::Instance()->EntryMessage(386, 0, 0, 0);
            break;
        }
        Vibration::Start(7, Vibration::PAD_ALL);
    }

    virtual ~BlackDoomModeCtrlUnit_DEATH() {
        boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }

    virtual bool Update(float arg) {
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

    /* Never assigned in retail; the destructor locks and stops it if set (name inferred). */
    /* 0x0C */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* Update sets it when it requests StageAction::Goal, and requests nothing while it is set (name
     * inferred). */
    /* 0x14 */ u8 m_goalRequested;
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_DEATH, 0x28);

class BlackDoomModeCtrlUnit_MOVETEST : public BlackDoomCtrlUnit {
  public:
    BlackDoomModeCtrlUnit_MOVETEST(BlackDoomVarParam *param)
        : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
        m_blackDoomParam->m_moveStopped = 0;
        m_blackDoomParam->m_turnStopped = 0;
        m_blackDoomParam->m_moveAcceleration = m_blackDoomParam->m_params.moveAcceleration;
    }

    virtual ~BlackDoomModeCtrlUnit_MOVETEST() {}

    /* Releases the first alter ego slot once, sets the alter ego count from the settings when they
     * give one, and requests MODE_WAIT at once. */
    virtual bool Update(float arg) {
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
};
CHECK_SIZEOF(BlackDoomModeCtrlUnit_MOVETEST, 0x1C);

#endif
