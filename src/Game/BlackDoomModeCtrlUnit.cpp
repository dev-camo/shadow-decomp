/* BlackDoomModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_DOOM boss, and
 * the units it creates for each mode, BlackDoomModeCtrlUnit_WAIT to _MOVETEST (see
 * BlackDoomModeCtrlUnit.h). File name inferred from the classes. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/BlackDoomModeCtrlUnitModes.h"
#include "Game/BlackDoomCtrlUnit.h"
#include "Game/BlackDoomVarParam.h"
#include "Game/BossCtrlUnit.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkMotionEventPayload_802A5A20.h"
#include "Game/AudioManager.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"
#include "Game/MotionRange.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;

BlackDoomModeCtrlUnit_MOVETEST::~BlackDoomModeCtrlUnit_MOVETEST() {}

/* Releases the first alter ego slot once, sets the alter ego count from the settings when they
 * give one, and requests mode 2 at once. */
bool BlackDoomModeCtrlUnit_MOVETEST::Update(float arg) {
    m_blackDoomParam->field_0x104 = m_blackDoomParam->m_params.field_0x0;
    if (m_blackDoomParam->field_0x188 == 0 && m_blackDoomParam->m_alterEgos[0].field_0x0 == 0) {
        m_blackDoomParam->m_alterEgos[0].field_0x0 = 1;
        if (m_blackDoomParam->m_params.field_0x68 >= 0) {
            m_blackDoomParam->field_0x18C = m_blackDoomParam->m_params.field_0x68;
        }
    }
    m_blackDoomParam->field_0x14 = 2;
    return false;
}

BlackDoomModeCtrlUnit_DEATH::~BlackDoomModeCtrlUnit_DEATH() {
    boost::shared_ptr<EffectElement> effect = field_0xC.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool BlackDoomModeCtrlUnit_DEATH::Update(float arg) {
    if (!field_0x14) {
        MotionRange range;
        stMtnGetRange(m_blackDoomParam->field_0x3C, 0, &range);
        if (range.currentFrame > range.endFrame - 60.0f) {
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Goal, false);
            field_0x14 = 1;
        }
    }
    return false;
}

BlackDoomModeCtrlUnit_BELOW_HALF::~BlackDoomModeCtrlUnit_BELOW_HALF() {
    m_blackDoomParam->field_0x18 = 0;
    m_blackDoomParam->field_0x1A = 1;
}

/* Blends from motion 4 to motion 7 when motion 4 ends, and requests mode 2 when motion 7 ends. */
bool BlackDoomModeCtrlUnit_BELOW_HALF::Update(float arg) {
    u16 motionId = m_blackDoomParam->field_0x44 + 4;
    u16 current = stMtnGetMotionId(m_blackDoomParam->field_0x3C, 0);
    if (motionId == current) {
        if (stMtnControlWorkFlag(m_blackDoomParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            stMtnPrepareBlendWithTarget(m_blackDoomParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestBlendFrame(m_blackDoomParam->field_0x3C, 0, 20.0f);
            stMtnRequestSingleMotion(m_blackDoomParam->field_0x3C,
                                     m_blackDoomParam->field_0x44 + 7);
        }
    } else {
        motionId = m_blackDoomParam->field_0x44 + 7;
        current = stMtnGetMotionId(m_blackDoomParam->field_0x3C, 0);
        if (motionId == current &&
            stMtnControlWorkFlag(m_blackDoomParam->field_0x3C, 0, 6, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_blackDoomParam->field_0x14 = 2;
        }
    }
    return false;
}

BlackDoomModeCtrlUnit_START::~BlackDoomModeCtrlUnit_START() {
    m_blackDoomParam->field_0x18 = 0;
    m_blackDoomParam->field_0x1A = 1;
}

bool BlackDoomModeCtrlUnit_START::Update(float arg) {
    if (stMtnControlWorkFlag(m_blackDoomParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackDoomParam->field_0x14 = 2;
    }
    return false;
}

BlackDoomModeCtrlUnit_ATK_BOOMERANG::~BlackDoomModeCtrlUnit_ATK_BOOMERANG() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
    m_blackDoomParam->field_0x158 = 0.0f;
}

/* Keeps the effect above the boss. When the motion event arrives, throws a boomerang from below
 * the boss's height towards field_0x124 (on the ground plane, at the speed in the settings) and
 * stops the effect; requests mode 3 when the motion ends. */
bool BlackDoomModeCtrlUnit_ATK_BOOMERANG::Update(float arg) {
    m_effectPosition = m_blackDoomParam->m_charInfo->m_position;
    m_effectPosition.y = 5.0f + (100.0f + m_blackDoomParam->field_0xF0.y);
    if (m_blackDoomParam->field_0x284) {
        Vector3 position(m_blackDoomParam->m_charInfo->m_position);
        position.y = m_blackDoomParam->field_0xF0.y - 35.0f;
        Vector3 velocity(m_blackDoomParam->field_0x124 - position);
        velocity.y = 0.0f;
        velocity = velocity.Normalized() * m_blackDoomParam->m_params.field_0x58;
        m_blackDoomParam->AddCtrlUnit(
            new BlackDoomCtrlUnit_Boomerang(m_blackDoomParam, &position, &velocity));
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
        m_blackDoomParam->field_0x284 = 0;
        m_blackDoomParam->field_0x18 = 0;
    }
    if (stMtnControlWorkFlag(m_blackDoomParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackDoomParam->field_0x14 = 3;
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
    m_blackDoomParam->field_0x158 = 0.0f;
}

/* A motion event of kind 1 lights the point it names; one of kind 2 starts the drop. Then every
 * interval from the settings a meteor falls from a random point towards field_0x124, until none
 * is left, when it requests mode 3. */
bool BlackDoomModeCtrlUnit_ATK_METEOR::Update(float arg) {
    m_time -= arg;
    UpdatePoints();
    if (m_charging) {
        AudioManager::Instance()->Play(0x8031, &m_blackDoomParam->m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    }
    if (!m_dropping) {
        UnkMotionEventPayload_802A5A20 *event = m_blackDoomParam->field_0x284;
        if (event) {
            if (event->field_0x0 == 1) {
                /* The event's point index is used unchecked: the motion data must give 0 to 4. */
                int point = event->field_0x4;
                boost::shared_ptr<EffectElement> effect;
                m_effects[point] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 6);
                effect = m_effects[point].lock();
                if (effect) {
                    effect->SetTranslationSource(&m_points[point]);
                    effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
                }
                m_charging = true;
            } else if (event->field_0x0 == 2) {
                m_dropping = true;
                m_blackDoomParam->field_0x18 = 0;
            }
            m_blackDoomParam->field_0x284 = 0;
        }
    }
    if (m_dropping && m_time < 0.0f) {
        if (m_remaining == 0) {
            m_blackDoomParam->field_0x14 = 3;
            return false;
        }
        Vector3 velocity(m_blackDoomParam->field_0x124 - m_points[m_point]);
        velocity = velocity.Normalized() * m_blackDoomParam->m_params.field_0x54;
        m_blackDoomParam->AddCtrlUnit(
            new BlackDoomCtrlUnit_Meteor(m_blackDoomParam, &m_points[m_point], &velocity));
        m_remaining--;
        //! @bug As in the constructor, a result of 1.0f gives point 5, past m_points; builds
        //! without SHADOW_MATCHING keep the last point.
        m_point = static_cast<int>(5.0f * fn_8040EE90());
#ifndef SHADOW_MATCHING
        if (m_point > 4) {
            m_point = 4;
        }
#endif
        m_time = m_blackDoomParam->m_params.field_0x50;
    }
    stMtnControlWorkFlag(m_blackDoomParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ);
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
    m_blackDoomParam->field_0x158 = 0.0f;
}

/* When the motion event arrives, throws a disk from the current hand towards field_0x124 (on the
 * ground plane, at the speed in the settings) and switches hands; while disks are left it
 * restarts the throw motion. Requests mode 3 when the motion ends. */
bool BlackDoomModeCtrlUnit_ATK_DISK::Update(float arg) {
    UpdateHands();
    AudioManager::Instance()->Play(0x8031, &m_blackDoomParam->m_charInfo->m_position, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    if (m_blackDoomParam->field_0x284) {
        Vector3 velocity(m_blackDoomParam->field_0x124 - m_hands[m_hand]);
        velocity.y = 0.0f;
        velocity = velocity.Normalized() * m_blackDoomParam->m_params.field_0x48;
        m_blackDoomParam->AddCtrlUnit(
            new BlackDoomCtrlUnit_Disk(m_blackDoomParam, &m_hands[m_hand], &velocity));
        m_remaining--;
        m_blackDoomParam->field_0x284 = 0;
        m_hand = m_hand == 0 ? 1 : 0;
        if (m_remaining != 0) {
            MotionRange range;
            stMtnGetRange(m_blackDoomParam->field_0x3C, 0, &range);
            float blend = m_blackDoomParam->m_params.field_0x40;
            if (blend > m_blackDoomParam->m_params.field_0x44) {
                blend = m_blackDoomParam->m_params.field_0x44;
            }
            float start = range.currentFrame - m_blackDoomParam->m_params.field_0x40;
            stMtnPrepareBlendWithTarget(m_blackDoomParam->field_0x3C, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestBlendFrame(m_blackDoomParam->field_0x3C, 0, blend);
            stMtnRequestSingleMotion(m_blackDoomParam->field_0x3C,
                                     m_blackDoomParam->field_0x44 + 1);
            if (start > 0.0f) {
                stMtnRequestCurrentFrame(m_blackDoomParam->field_0x3C, 0, start);
            }
        }
        m_blackDoomParam->field_0x18 = 0;
    }
    if (stMtnControlWorkFlag(m_blackDoomParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackDoomParam->field_0x14 = 3;
    }
    return false;
}

BlackDoomModeCtrlUnit_ATK_READY::~BlackDoomModeCtrlUnit_ATK_READY() {}

/* State 0 waits for the variables' field_0x38 to reach 1. When field_0x188 is clear and the
 * first alter ego slot is idle, it releases that slot and sets the alter ego count field_0x18C:
 * from the settings when they give one (field_0x190 keeps its value), otherwise from the boss's
 * health, with the wait field_0x190 from the settings. At a quarter of the health or less the
 * count keeps its value unless it is above 6; then it is capped at 6 and the wait is raised to
 * at least 1 instead of being taken from the settings. State 1 waits until field_0x188 reaches
 * the count. State 2 starts with m_time at the wait, so the first choice is immediate. Each
 * choice picks an attack at random among those not chosen since the flags were last cleared
 * (disk, meteor, boomerang: modes 6, 7 and 8). When the count is not zero and the first alter
 * ego slot is waiting (4), the attack goes to the last waiting slot; otherwise the boss requests
 * it for itself, counts it in field_0x18C and shortens the wait by 0.2. When the draw rounds to
 * 1 no attack is chosen: the boss path then requests mode 0, and the alter-ego path changes no
 * slot. */
bool BlackDoomModeCtrlUnit_ATK_READY::Update(float arg) {
    switch (m_state) {
    case 0:
        if (m_blackDoomParam->field_0x38 < 1.0f) {
            break;
        }
        if (m_blackDoomParam->field_0x188 == 0 && m_blackDoomParam->m_alterEgos[0].field_0x0 == 0) {
            m_blackDoomParam->m_alterEgos[0].field_0x0 = 1;
            if (m_blackDoomParam->m_params.field_0x68 >= 0) {
                m_blackDoomParam->field_0x18C = m_blackDoomParam->m_params.field_0x68;
            } else {
                /* field_0x8 is assumed nonzero: the division is not guarded. */
                float health = m_blackDoomParam->field_0x24 / m_blackDoomParam->field_0x8;
                if (health > 0.75f) {
                    m_blackDoomParam->field_0x18C = 0;
                    m_blackDoomParam->field_0x190 = m_blackDoomParam->m_params.field_0x78;
                } else if (health > 0.5f) {
                    m_blackDoomParam->field_0x18C = 1;
                    m_blackDoomParam->field_0x190 = m_blackDoomParam->m_params.field_0x78;
                } else if (health > 0.25f) {
                    m_blackDoomParam->field_0x18C = 2;
                    m_blackDoomParam->field_0x190 = m_blackDoomParam->m_params.field_0x78;
                } else if (m_blackDoomParam->field_0x18C > 6) {
                    m_blackDoomParam->field_0x18C = 6;
                    if (m_blackDoomParam->field_0x190 < 1.0f) {
                        m_blackDoomParam->field_0x190 = 1.0f;
                    }
                } else {
                    m_blackDoomParam->field_0x190 = m_blackDoomParam->m_params.field_0x78;
                }
            }
        }
        if (m_blackDoomParam->field_0x18C == 0) {
            m_state = 2;
            m_time = m_blackDoomParam->field_0x190;
        } else {
            m_state = 1;
        }
        break;
    case 1:
        if (m_blackDoomParam->field_0x188 >= m_blackDoomParam->field_0x18C) {
            m_state = 2;
            m_time = m_blackDoomParam->field_0x190;
        }
        break;
    case 2:
        m_time += arg;
        if (m_time < m_blackDoomParam->field_0x190) {
            break;
        }
        {
            int i;
            int available = 0;
            m_time = 0.0f;
            for (i = 0; i < 3; i++) {
                if (!m_blackDoomParam->field_0x170[i]) {
                    available++;
                }
            }
            if (available == 0) {
                available = 3;
                m_blackDoomParam->field_0x170[2] = 0;
                m_blackDoomParam->field_0x170[1] = 0;
                m_blackDoomParam->field_0x170[0] = 0;
            }
            /* fn_8040EE90() can round to 1.0f. Then choice equals available and no attack is
             * chosen: the boss path below requests mode 0 and the alter-ego path changes no
             * slot (unchecked in the original). */
            int choice = static_cast<int>(available * fn_8040EE90());
            int skipped;
            int mode = 0;
            for (i = 0, skipped = 0; i < 3; i++) {
                if (!m_blackDoomParam->field_0x170[i]) {
                    if (skipped == choice) {
                        switch (i) {
                        case 0:
                            mode = 6;
                            break;
                        case 1:
                            mode = 7;
                            break;
                        case 2:
                            mode = 8;
                            break;
                        }
                        m_blackDoomParam->field_0x170[i] = 1;
                        break;
                    }
                    skipped++;
                }
            }
            if (m_blackDoomParam->field_0x18C != 0 &&
                m_blackDoomParam->m_alterEgos[0].field_0x0 == 4) {
                /* The count is assumed to be at most the 10 slots: it is capped at 6 only in the
                 * low-health case of state 0, and the choices below increment it unchecked. */
                for (i = m_blackDoomParam->field_0x18C - 1; i >= 0; i--) {
                    if (m_blackDoomParam->m_alterEgos[i].field_0x0 == 4) {
                        switch (mode) {
                        case 6:
                            m_blackDoomParam->m_alterEgos[i].field_0x0 = 5;
                            break;
                        case 7:
                            m_blackDoomParam->m_alterEgos[i].field_0x0 = 6;
                            break;
                        case 8:
                            m_blackDoomParam->m_alterEgos[i].field_0x0 = 7;
                            break;
                        }
                        break;
                    }
                }
            } else {
                m_blackDoomParam->field_0x14 = mode;
                m_blackDoomParam->field_0x18C++;
                m_blackDoomParam->field_0x190 -= 0.2f;
            }
        }
        break;
    }
    return false;
}

BlackDoomModeCtrlUnit_GET_ATK::~BlackDoomModeCtrlUnit_GET_ATK() {
    m_blackDoomParam->field_0x18 = 0;
}

/* While the variables' field_0x18 is set, counts the time and clears it once the time passes the
 * limit in the settings and both timers are within theirs. Requests mode 3 when the motion ends;
 * near its end it slows the motion down. */
bool BlackDoomModeCtrlUnit_GET_ATK::Update(float arg) {
    if (m_blackDoomParam->field_0x18) {
        m_time += g_gameState.frameTime.playFrameTime;
        if (m_time > m_blackDoomParam->m_params.field_0x18 &&
            m_blackDoomParam->field_0x154 <= m_blackDoomParam->m_params.field_0x2C &&
            m_blackDoomParam->field_0x158 <= m_blackDoomParam->m_params.field_0x30) {
            m_blackDoomParam->field_0x18 = 0;
        }
    }
    if (stMtnControlWorkFlag(m_blackDoomParam->field_0x3C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        stMtnAbortBlend(m_blackDoomParam->field_0x3C, 0);
        m_blackDoomParam->field_0x14 = 3;
    } else {
        MotionRange range;
        stMtnGetRange(m_blackDoomParam->field_0x3C, 0, &range);
        if (range.currentFrame > range.endFrame - 4.0f) {
            stMtnRequestNodeBlendRatio(m_blackDoomParam->field_0x3C, 0, 5010, 0.0f,
                                       (range.endFrame - range.currentFrame) / 4.0f);
        }
    }
    return false;
}

BlackDoomModeCtrlUnit_GET_COMBO::~BlackDoomModeCtrlUnit_GET_COMBO() {}

/* Requests mode 2 (with the variables' field_0x18 and field_0x1B set, playing sound 0x802E unless
 * field_0x1B already was) once a timer passes its limit in the settings or the hit count
 * reaches its limit. */
bool BlackDoomModeCtrlUnit_GET_COMBO::Update(float arg) {
    if (m_blackDoomParam->field_0x154 > m_blackDoomParam->m_params.field_0x2C) {
        m_blackDoomParam->field_0x18 = 1;
        if (!m_blackDoomParam->field_0x1B) {
            AudioManager::Instance()->Play(0x802E, &m_blackDoomParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        m_blackDoomParam->field_0x1B = 1;
        m_blackDoomParam->field_0x14 = 2;
        return false;
    }
    if (m_blackDoomParam->field_0x15C >= m_blackDoomParam->m_params.field_0x20) {
        m_blackDoomParam->field_0x18 = 1;
        if (!m_blackDoomParam->field_0x1B) {
            AudioManager::Instance()->Play(0x802E, &m_blackDoomParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        m_blackDoomParam->field_0x1B = 1;
        m_blackDoomParam->field_0x14 = 2;
        return false;
    }
    if (m_blackDoomParam->field_0x158 > m_blackDoomParam->m_params.field_0x30) {
        m_blackDoomParam->field_0x18 = 1;
        if (!m_blackDoomParam->field_0x1B) {
            AudioManager::Instance()->Play(0x802E, &m_blackDoomParam->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
        m_blackDoomParam->field_0x1B = 1;
        m_blackDoomParam->field_0x14 = 2;
    }
    return false;
}

BlackDoomModeCtrlUnit_EDIT::~BlackDoomModeCtrlUnit_EDIT() {}

bool BlackDoomModeCtrlUnit_EDIT::Update(float arg) {
    return false;
}

BlackDoomModeCtrlUnit_WAIT::~BlackDoomModeCtrlUnit_WAIT() {}

/* Requests mode 5 (ATK_READY) after the wait in the settings, scaled by the variables'
 * field_0x168 and field_0x16C, unless field_0x188 is set. */
bool BlackDoomModeCtrlUnit_WAIT::Update(float arg) {
    m_time += arg;
    float wait = m_blackDoomParam->m_params.field_0x14;
    wait *= m_blackDoomParam->field_0x168;
    wait *= m_blackDoomParam->field_0x16C;
    if (m_time < wait) {
        return false;
    }
    if (m_blackDoomParam->field_0x188 == 0) {
        m_blackDoomParam->field_0x14 = 5;
    }
    return false;
}

BossCtrlUnit *BlackDoomModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    /* Mode 2 has no unit of its own: like 0 and any mode outside 0-12 it creates WAIT through
     * default. */
    case 0:
    case 2:
    default:
        return new BlackDoomModeCtrlUnit_WAIT(m_blackDoomParam);
    case 1:
        return new BlackDoomModeCtrlUnit_EDIT(m_blackDoomParam);
    case 3:
        return new BlackDoomModeCtrlUnit_GET_COMBO(m_blackDoomParam);
    case 4:
        return new BlackDoomModeCtrlUnit_GET_ATK(m_blackDoomParam);
    case 5:
        return new BlackDoomModeCtrlUnit_ATK_READY(m_blackDoomParam);
    case 6:
        return new BlackDoomModeCtrlUnit_ATK_DISK(m_blackDoomParam);
    case 7:
        return new BlackDoomModeCtrlUnit_ATK_METEOR(m_blackDoomParam);
    case 8:
        return new BlackDoomModeCtrlUnit_ATK_BOOMERANG(m_blackDoomParam);
    case 9:
        return new BlackDoomModeCtrlUnit_START(m_blackDoomParam);
    case 10:
        return new BlackDoomModeCtrlUnit_BELOW_HALF(m_blackDoomParam);
    case 11:
        return new BlackDoomModeCtrlUnit_DEATH(m_blackDoomParam);
    case 12:
        return new BlackDoomModeCtrlUnit_MOVETEST(m_blackDoomParam);
    }
}

BlackDoomModeCtrlUnit::~BlackDoomModeCtrlUnit() {}

bool BlackDoomModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
