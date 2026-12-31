/* The bits of the DEVIL_DOOM boss and their lasers: DevilDoomCtrlUnit_BitLaser,
 * DevilDoomCtrlUnit_Bit, DevilDoomCtrlUnit_BitGroupControl and DevilDoomCtrlUnit_BitAttackControl
 * (class names from RTTI). The file name is inferred from the class names. */

#include "Game/Math/AngleConversion.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Boss/DevilDoom/DevilDoomCtrlUnit.h"
#include "Game/Boss/DevilDoom/DevilDoomVarParam.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Common/Target.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Math/Random.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* The heights of the three groups above the boss, the radii of their rings, and the heights of the
 * groups in BIT_PATTERN_2 (names inferred). */
static const float s_groupHeights[3] = {-40.0f, 20.0f, 80.0f};
static const float s_groupRadii[3] = {180.0f, 200.0f, 180.0f};
static const float s_patternHeights[3] = {120.0f, 100.0f, 80.0f};

DevilDoomCtrlUnit_BitAttackControl::DevilDoomCtrlUnit_BitAttackControl(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    int group;
    int slot;
    DevilDoomBitGroup *entry;
    DevilDoomBitSlot *slots;
    Matrix34 matrix;

    m_phase = PHASE_POST_MODE;
    m_timer = 0.0f;
    for (group = 0; group < 3; group++) {
        m_devilDoomParam->m_bitGroups[group].m_hold = 1;
        for (slot = 0; slot < 8; slot++) {
            m_devilDoomParam->m_bitGroups[group].m_slots[slot].m_hold = 1;
        }
    }

    switch (m_devilDoomParam->m_bitPattern) {
    case DevilDoomVarParam::BIT_PATTERN_1:
        break;
    case DevilDoomVarParam::BIT_PATTERN_2:
        /* Stacks the groups at the heights in s_patternHeights with the third radius. */
        m_timer = m_devilDoomParam->m_params.bitPattern2GroupInterval -
                  m_devilDoomParam->m_params.bitBlendTime;
        for (group = 0; group < 3; group++) {
            entry = &m_devilDoomParam->m_bitGroups[group];
            entry->m_position = g_zeroVector;
            entry->m_position.y = s_patternHeights[group];
            entry->m_rotation.z = 0.0f;
            entry->m_rotation.x = 0.0f;
            entry->m_scale = Vector3(1.0f, 1.0f, 1.0f);
            entry->m_blend = 0.0f;
            slots = entry->m_slots;
            matrix = g_identityMatrix;
            for (slot = 0; slot < 8; slot++) {
                slots[slot].m_position =
                    matrix.TransformPoint(Vector3(0.0f, 0.0f, s_groupRadii[2]));
                slots[slot].m_blend = 0.0f;
                matrix.RotateY(2.0f * g_pi / 8.0f);
            }
        }
        break;
    case DevilDoomVarParam::BIT_PATTERN_3:
        /* Puts the three groups in one ring with the second radius, each turned by a third of the
         * angle between two bits. */
        for (group = 0; group < 3; group++) {
            entry = &m_devilDoomParam->m_bitGroups[group];
            entry->m_position = g_zeroVector;
            entry->m_position.y = 0.0f;
            entry->m_rotation.z = 0.0f;
            entry->m_rotation.x = 0.0f;
            entry->m_scale = Vector3(1.0f, 1.0f, 1.0f);
            entry->m_blend = 0.0f;
            int turns = (int)(entry->m_rotation.y / (2.0f * g_pi / 8.0f));
            entry->m_rotation.y = 2.0f * g_pi / 8.0f * (turns + group / 3.0f);
            slots = entry->m_slots;
            matrix = g_identityMatrix;
            for (slot = 0; slot < 8; slot++) {
                slots[slot].m_position =
                    matrix.TransformPoint(Vector3(0.0f, 0.0f, s_groupRadii[1]));
                slots[slot].m_blend = 0.0f;
                matrix.RotateY(2.0f * g_pi / 8.0f);
            }
        }
        break;
    default:
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_NONE;
        break;
    }
}

DevilDoomCtrlUnit_BitAttackControl::~DevilDoomCtrlUnit_BitAttackControl() {
    for (int group = 0; group < 3; group++) {
        m_devilDoomParam->m_bitGroups[group].m_hold = 0;
        for (int slot = 0; slot < 8; slot++) {
            m_devilDoomParam->m_bitGroups[group].m_slots[slot].m_hold = 0;
            m_devilDoomParam->m_bitGroups[group].m_slots[slot].m_done = 0;
        }
    }
    if (m_devilDoomParam->m_attackPhase == DevilDoomVarParam::ATTACK_PHASE_BIT) {
        m_devilDoomParam->m_attackPhase = DevilDoomVarParam::ATTACK_PHASE_NONE;
    }
    m_devilDoomParam->m_bitPattern = DevilDoomVarParam::BIT_PATTERN_IDLE;
}

bool DevilDoomCtrlUnit_BitAttackControl::Update(float arg) {
    int group;
    int slot;

    if (m_devilDoomParam->m_attackPhase != DevilDoomVarParam::ATTACK_PHASE_BIT) {
        Finish();
        return false;
    }
    if (!m_devilDoomParam->m_battleActive) {
        Finish();
        return false;
    }
    m_timer += arg;

    switch (m_devilDoomParam->m_bitPattern) {
    case DevilDoomVarParam::BIT_PATTERN_1:
        /* Releases all groups at once. */
        for (group = 0; group < 3; group++) {
            if (m_devilDoomParam->m_bitGroups[group].m_hold) {
                m_devilDoomParam->m_bitGroups[group].m_hold = 0;
            }
        }
        if (m_timer > m_devilDoomParam->m_params.bitPattern1Duration) {
            Finish();
        }
        break;
    case DevilDoomVarParam::BIT_PATTERN_2:
        AudioManager::Instance()->Play(SE_ZH070_BITROUND, 0, this, SE_OPTION_RENEW, 0, 3);
        if (m_timer > m_devilDoomParam->m_params.bitPattern2GroupInterval) {
            /* Releases the last held group; when none is held and every bit is done, the attack
             * ends. */
            for (group = 2; group >= 0; group--) {
                if (m_devilDoomParam->m_bitGroups[group].m_hold) {
                    m_devilDoomParam->m_bitGroups[group].m_hold = 0;
                    break;
                }
            }
            if (group >= 0) {
                if (!m_devilDoomParam->m_bitGroups[group].m_hold) {
                    m_timer = 0.0f;
                }
            } else {
                bool done = true;
                for (group = 0; group < 3; group++) {
                    for (slot = 0; slot < 8; slot++) {
                        if (!m_devilDoomParam->m_bitGroups[group].m_slots[slot].m_done) {
                            done = false;
                            break;
                        }
                    }
                    if (!done) {
                        break;
                    }
                }
                if (done) {
                    Finish();
                }
            }
        }
        break;
    case DevilDoomVarParam::BIT_PATTERN_3:
        if (m_timer > m_devilDoomParam->m_params.bitBlendTime) {
            for (group = 0; group < 3; group++) {
                if (m_devilDoomParam->m_bitGroups[group].m_hold) {
                    m_devilDoomParam->m_bitGroups[group].m_hold = 0;
                }
            }
        }
        if (m_timer > m_devilDoomParam->m_params.bitPattern3Duration) {
            Finish();
        }
        break;
    case DevilDoomVarParam::BIT_PATTERN_FINISHING:
        if (m_timer > m_devilDoomParam->m_params.bitBlendTime) {
            return true;
        }
        break;
    }
    return false;
}

void DevilDoomCtrlUnit_BitAttackControl::Finish() {
    int group;
    int slot;
    for (group = 0; group < 3; group++) {
        DevilDoomBitGroup *entry = &m_devilDoomParam->m_bitGroups[group];
        entry->m_position = g_zeroVector;
        entry->m_position.y = s_groupHeights[group];
        entry->m_rotation.z = 0.0f;
        entry->m_rotation.x = 0.0f;
        entry->m_scale = Vector3(1.0f, 1.0f, 1.0f);
        entry->m_blend = 0.0f;
        entry->m_hold = 0;
        DevilDoomBitSlot *slots = entry->m_slots;
        Matrix34 matrix(g_identityMatrix);
        for (slot = 0; slot < 8; slot++) {
            slots[slot].m_position =
                matrix.TransformPoint(Vector3(0.0f, 0.0f, s_groupRadii[group]));
            slots[slot].m_blend = 0.0f;
            slots[slot].m_recall = 1;
            matrix.RotateY(2.0f * g_pi / 8.0f);
        }
    }
    m_devilDoomParam->m_bitPattern = DevilDoomVarParam::BIT_PATTERN_FINISHING;
    m_timer = 0.0f;
}

DevilDoomCtrlUnit_BitGroupControl::DevilDoomCtrlUnit_BitGroupControl(DevilDoomVarParam *param,
                                                                     int index)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_index = index;
    m_created = 0;
    //! @bug The original leaves m_timer unset. Patterns 2 and 3 test it when the group was not held
    //! when the pattern started.
#ifndef SHADOW_MATCHING
    m_timer = 0.0f;
#endif
    DevilDoomBitGroup *entry = &m_devilDoomParam->m_bitGroups[m_index];
    entry->m_blend = 1.0f;
    entry->m_position = entry->m_rotation = g_zeroVector;
    entry->m_scale = Vector3(1.0f, 1.0f, 1.0f);
    entry->m_position.y = s_groupHeights[m_index];
    entry->m_hold = 0;
    DevilDoomBitSlot *slots = entry->m_slots;
    Matrix34 matrix(g_identityMatrix);
    for (int slot = 0; slot < 8; slot++) {
        slots[slot].m_position = matrix.TransformPoint(Vector3(0.0f, 0.0f, s_groupRadii[m_index]));
        slots[slot].m_blend = 0.0f;
        //! @bug The original leaves the slot angles unset until the bit's first Appear randomizes
        //! them. That Appear turns the bit's matrix by them first, and the first blend starts from
        //! that matrix; a bit waiting to appear also adds its spin to them.
#ifndef SHADOW_MATCHING
        slots[slot].m_rotation = g_zeroVector;
#endif
        matrix.RotateY(2.0f * g_pi / 8.0f);
    }
}

DevilDoomCtrlUnit_BitGroupControl::~DevilDoomCtrlUnit_BitGroupControl() {}

bool DevilDoomCtrlUnit_BitGroupControl::Update(float arg) {
    DevilDoomBitGroup *entry = &m_devilDoomParam->m_bitGroups[m_index];
    m_timer += arg;
    if (!m_created) {
        for (int slot = 0; slot < 8; slot++) {
            entry->m_slots[slot].m_blend = 1.0f;
            m_devilDoomParam->AddCtrlUnit(
                new DevilDoomCtrlUnit_Bit(m_devilDoomParam, m_index, slot));
        }
        m_created = 1;
    }

    /* Except in BIT_PATTERN_3, odd groups turn the other way. */
    switch (m_devilDoomParam->m_bitPattern) {
    default:
        entry->m_rotation.y +=
            (m_index % 2 ? -1.0f : 1.0f) *
            (arg * DegreesToRadians(m_devilDoomParam->m_params.bitIdleOrbitSpeed));
        if (entry->m_hold) {
            for (int slot = 0; slot < 8; slot++) {
                entry->m_slots[slot].m_hold = 1;
            }
        } else {
            for (int slot = 0; slot < 8; slot++) {
                entry->m_slots[slot].m_hold = 0;
            }
        }
        break;
    case DevilDoomVarParam::BIT_PATTERN_1:
        entry->m_rotation.y +=
            (m_index % 2 ? -1.0f : 1.0f) *
            (arg * DegreesToRadians(m_devilDoomParam->m_params.bitPattern1OrbitSpeed));
        if (entry->m_hold) {
            for (int slot = 0; slot < 8; slot++) {
                entry->m_slots[slot].m_hold = 1;
            }
        } else {
            for (int slot = 0; slot < 8; slot++) {
                entry->m_slots[slot].m_hold = 0;
            }
        }
        break;
    case DevilDoomVarParam::BIT_PATTERN_2:
        entry->m_rotation.y +=
            (m_index % 2 ? -1.0f : 1.0f) *
            (arg * DegreesToRadians(m_devilDoomParam->m_params.bitPattern2OrbitSpeed));
        if (entry->m_hold) {
            m_timer = 0.0f;
            for (int slot = 0; slot < 8; slot++) {
                entry->m_slots[slot].m_hold = 1;
            }
        } else {
            for (int slot = 0; slot < 8; slot++) {
                entry->m_slots[slot].m_hold = 0;
            }
        }
        /* Once released for longer than bitChargeTime + bitBlendTime, the group's ring widens. */
        if (m_timer >
            m_devilDoomParam->m_params.bitChargeTime + m_devilDoomParam->m_params.bitBlendTime) {
            entry->m_scale.x += arg * m_devilDoomParam->m_params.bitPattern2ExpandRate;
            entry->m_scale.z += arg * m_devilDoomParam->m_params.bitPattern2ExpandRate;
        }
        break;
    case DevilDoomVarParam::BIT_PATTERN_3:
        entry->m_rotation.y +=
            arg * DegreesToRadians(m_devilDoomParam->m_params.bitPattern3OrbitSpeed);
        if (entry->m_hold) {
            m_timer = m_devilDoomParam->m_params.bitPattern3ReleaseInterval;
            for (int slot = 0; slot < 8; slot++) {
                entry->m_slots[slot].m_hold = 1;
            }
        } else if (m_timer > m_devilDoomParam->m_params.bitPattern3ReleaseInterval) {
            /* Releases up to bitPattern3ReleaseCount held bits at random. */
            int held = 0;
            for (int slot = 0; slot < 8; slot++) {
                if (entry->m_slots[slot].m_hold) {
                    held++;
                }
            }
            for (int count = m_devilDoomParam->m_params.bitPattern3ReleaseCount;
                 held != 0 && count != 0; held--, count--) {
                /* A draw of 1.0f makes pick equal held, so the first such draw misses. held still
                 * drops, so a later draw of 1.0f can release a bit. */
                int pick = (int)(held * RandomFloat());
                for (int slot = 0; slot < 8; slot++) {
                    if (entry->m_slots[slot].m_hold) {
                        if (pick == 0) {
                            entry->m_slots[slot].m_hold = 0;
                            break;
                        }
                        pick--;
                    }
                }
            }
            m_timer = 0.0f;
        }
        break;
    }

    /* Blends from the last pose to the group's place over bitBlendTime (assumed positive). */
    float blend = entry->m_blend;
    if (blend < 0.0001) {
        m_previousPosition = m_position;
        m_previousRotation = m_rotation;
        m_previousScale = m_scale;
    }
    blend += arg / m_devilDoomParam->m_params.bitBlendTime;
    if (blend > 1.0f) {
        blend = 1.0f;
    }

    Vector3 position(entry->m_position);
    if (blend < 1.0f) {
        position = blend * position + (1.0f - blend) * m_previousPosition;
    }
    m_position = position;

    Matrix34 rotation(g_identityMatrix);
    rotation.RotateZ(entry->m_rotation.z);
    rotation.RotateY(entry->m_rotation.y);
    rotation.RotateX(entry->m_rotation.x);
    if (blend < 1.0f) {
        rotation = SlerpMatrix(&m_previousRotation, &rotation, blend);
    }
    m_rotation = rotation;

    Vector3 scale(entry->m_scale);
    if (blend < 1.0f) {
        scale = blend * scale + (1.0f - blend) * m_previousScale;
    }
    m_scale = scale;

    entry->m_matrix = g_identityMatrix;
    entry->m_matrix.Translate(m_devilDoomParam->m_charInfo->m_position + position);
    entry->m_matrix = entry->m_matrix * rotation;
    entry->m_matrix.Scale(scale);
    m_worldPosition = GetTranslation(&entry->m_matrix);
    entry->m_blend = blend;
    return false;
}

DevilDoomCtrlUnit_Bit::DevilDoomCtrlUnit_Bit(DevilDoomVarParam *param, int group, int slot)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_group = group;
    m_slot = slot;
    m_state = STATE_APPEAR;
    //! @bug The original leaves m_timer and m_spin unset. Update adds to the timer from the first
    //! frame and tests it once the bit has appeared, and applies the spin before Appear sets it.
#ifndef SHADOW_MATCHING
    m_timer = 0.0f;
    m_spin = g_zeroVector;
#endif
}

DevilDoomCtrlUnit_Bit::~DevilDoomCtrlUnit_Bit() {
    boost::shared_ptr<EffectElement> effect(m_bodyEffect.lock());
    if (effect) {
        effect->RequestStop();
    }
    effect = m_chargeEffect.lock();
    if (effect) {
        effect->RequestStop();
    }
    m_laserStopped = 1;
    if (m_colli) {
        m_colli.reset();
    }
    if (m_target) {
        m_target.reset();
    }
}

/* Runs m_state: STATE_APPEAR waits to appear, STATE_AIM aims at the player, STATE_CHARGE charges
 * and fires, STATE_LASER waits while a following laser runs, STATE_STOP_CHARGE stops the charge,
 * STATE_BREAK breaks, STATE_REMOVE_RESPAWN (not entered) and STATE_REMOVE_DONE remove the bit,
 * STATE_WAIT_DONE waits for the attack to end, and STATE_WAIT_RESPAWN waits to appear again. */
bool DevilDoomCtrlUnit_Bit::Update(float arg) {
    if (m_devilDoomParam->m_hp <= 0.0f) {
        return true;
    }
    DevilDoomBitSlot *place = &m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot];
    m_timer += arg;

    switch (m_state) {
    case STATE_APPEAR:
        if (Appear()) {
            m_state = STATE_AIM;
        }
        break;
    case STATE_AIM:
        m_nextState = STATE_NONE;
        place->m_recall = 0;
        if (!place->m_hold && m_devilDoomParam->m_battleActive) {
            switch (m_devilDoomParam->m_bitPattern) {
            case DevilDoomVarParam::BIT_PATTERN_1:
                /* Fires when the player is within 45 degrees of the bit, seen from the boss. */
                if (m_timer < m_devilDoomParam->m_params.bitFireCooldown) {
                    break;
                }
                {
                    Vector3 toBit(GetTranslation(&m_matrix) -
                                  m_devilDoomParam->m_charInfo->m_position);
                    Vector3 toPlayer(m_devilDoomParam->m_targetPosition -
                                     m_devilDoomParam->m_charInfo->m_position);
                    float limit = std::cos(DegreesToRadians(45.0f));
                    toPlayer.y = 0.0f;
                    toBit.y = 0.0f;
                    if (Dot(toBit.Normalized(), toPlayer.Normalized()) > limit) {
                        StartCharge();
                        m_state = STATE_CHARGE;
                        m_nextState = STATE_STOP_CHARGE;
                        m_timer = 0.0f;
                        m_laserTarget = m_devilDoomParam->m_targetPosition;
                    }
                }
                break;
            case DevilDoomVarParam::BIT_PATTERN_2:
                StartCharge();
                m_state = STATE_CHARGE;
                m_nextState = STATE_STOP_CHARGE;
                m_timer = 0.0f;
                break;
            case DevilDoomVarParam::BIT_PATTERN_3: {
                /* Fires when the player is on the bit's side of the boss, else holds. */
                Vector3 toBit(GetTranslation(&m_matrix) - m_devilDoomParam->m_charInfo->m_position);
                Vector3 toPlayer(m_devilDoomParam->m_targetPosition -
                                 m_devilDoomParam->m_charInfo->m_position);
                toPlayer.y = 0.0f;
                toBit.y = 0.0f;
                if (Dot(toBit.Normalized(), toPlayer.Normalized()) > 0.0f) {
                    StartCharge();
                    m_state = STATE_CHARGE;
                    m_nextState = STATE_STOP_CHARGE;
                    m_timer = 0.0f;
                } else {
                    place->m_hold = 1;
                }
                break;
            }
            default:
                /* Fires when the player is near the bit. */
                if (m_timer < m_devilDoomParam->m_params.bitFireCooldown) {
                    break;
                }
                {
                    Vector3 offset(m_devilDoomParam->m_targetPosition - GetTranslation(&m_matrix));
                    if (offset.Length() < m_devilDoomParam->m_params.bitIdleFireRange) {
                        StartCharge();
                        m_state = STATE_CHARGE;
                        m_nextState = STATE_STOP_CHARGE;
                        m_timer = 0.0f;
                        m_laserTarget = m_devilDoomParam->m_targetPosition;
                    }
                }
                break;
            }
        }
        break;
    case STATE_CHARGE:
        if (place->m_recall || !m_devilDoomParam->m_battleActive) {
            m_state = m_nextState;
            break;
        }
        if (m_timer < m_devilDoomParam->m_params.bitChargeTime) {
            break;
        }
        {
            switch (m_devilDoomParam->m_bitPattern) {
            case DevilDoomVarParam::BIT_PATTERN_1:
            default:
                /* A fixed laser at where the player was. */
                m_laserStart = GetTranslation(&m_matrix);
                m_laserTarget -= m_laserStart;
                m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_BitLaser(
                    m_devilDoomParam, m_laserStart, m_laserTarget,
                    m_devilDoomParam->m_params.bitPattern1LaserLength));
                m_state = STATE_STOP_CHARGE;
                break;
            case DevilDoomVarParam::BIT_PATTERN_2:
                /* A laser that points down (up for a group below the boss) and follows the
                 * bit. */
                m_laserStart = GetTranslation(&m_matrix);
                m_laserTarget = Vector3(0.0f, -1.0f, 0.0f);
                if (m_devilDoomParam->m_bitGroups[m_group].m_position.y < 0.0f) {
                    m_laserTarget.y = 1.0f;
                }
                m_laserStopped = 0;
                m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_BitLaser(
                    m_devilDoomParam, &m_laserStart, &m_laserTarget, &m_laserStopped,
                    m_devilDoomParam->m_params.bitPattern2LaserLength));
                m_state = STATE_LASER;
                m_nextState = STATE_REMOVE_DONE;
                m_timer = 0.0f;
                break;
            case DevilDoomVarParam::BIT_PATTERN_3:
                /* A fixed laser away from the boss. */
                m_laserStart = GetTranslation(&m_matrix);
                m_laserTarget = m_laserStart - m_devilDoomParam->m_charInfo->m_position;
                m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_BitLaser(
                    m_devilDoomParam, m_laserStart, m_laserTarget,
                    m_devilDoomParam->m_params.bitPattern3LaserLength));
                place->m_hold = 1;
                m_state = STATE_STOP_CHARGE;
                break;
            }
        }
        break;
    case STATE_LASER:
        if (place->m_recall || !m_devilDoomParam->m_battleActive) {
            m_state = m_nextState;
            break;
        }
        switch (m_devilDoomParam->m_bitPattern) {
        case DevilDoomVarParam::BIT_PATTERN_2: {
            /* Ends when the bit is 100 further from the boss than the player. */
            Vector3 toBit(GetTranslation(&m_matrix) - m_devilDoomParam->m_charInfo->m_position);
            Vector3 toPlayer(m_devilDoomParam->m_targetPosition -
                             m_devilDoomParam->m_charInfo->m_position);
            toPlayer.y = 0.0f;
            toBit.y = 0.0f;
            float limit = 100.0f + toPlayer.Length();
            if (toBit.Length() > limit) {
                m_state = m_nextState;
            }
            break;
        }
        }
        break;
    case STATE_STOP_CHARGE:
        StopCharge();
        m_state = STATE_AIM;
        m_timer = 0.0f;
        break;
    case STATE_BREAK:
        Break();
        m_state = STATE_WAIT_RESPAWN;
        m_timer = 0.0f;
        break;
    case STATE_REMOVE_RESPAWN:
        Remove();
        m_state = STATE_WAIT_RESPAWN;
        m_timer = m_devilDoomParam->m_params.bitRespawnTime;
        break;
    case STATE_REMOVE_DONE:
        Remove();
        m_state = STATE_WAIT_DONE;
        m_timer = m_devilDoomParam->m_params.bitRespawnTime;
        place->m_done = 1;
        break;
    case STATE_WAIT_DONE:
        if (!place->m_done) {
            m_state = STATE_APPEAR;
        }
        break;
    case STATE_WAIT_RESPAWN:
        if (m_devilDoomParam->m_bitPattern == DevilDoomVarParam::BIT_PATTERN_2) {
            place->m_done = 1;
            m_state = STATE_WAIT_DONE;
        } else if (m_timer > m_devilDoomParam->m_params.bitRespawnTime) {
            m_state = STATE_APPEAR;
        }
        break;
    }

    /* Blends from the last pose to the bit's place over bitBlendTime (assumed positive). */
    float blend = place->m_blend;
    if (blend < 0.0001) {
        m_previousPosition = m_position;
        m_previousRotation = m_matrix;
        SetTranslation(&m_previousRotation, g_zeroVector);
    }
    blend += arg / m_devilDoomParam->m_params.bitBlendTime;
    if (blend > 1.0f) {
        blend = 1.0f;
    }

    Vector3 position(place->m_position);
    if (blend < 1.0f) {
        position = blend * position + (1.0f - blend) * m_previousPosition;
    }
    m_position = position;

    place->m_rotation += arg * m_spin;
    Matrix34 rotation(g_identityMatrix);
    rotation.RotateZ(place->m_rotation.z);
    rotation.RotateY(place->m_rotation.y);
    rotation.RotateX(place->m_rotation.x);
    if (blend < 1.0f) {
        rotation = SlerpMatrix(&m_previousRotation, &rotation, blend);
    }

    m_matrix = g_identityMatrix;
    m_matrix.Translate(m_devilDoomParam->m_bitGroups[m_group].m_matrix * position);
    m_matrix = m_matrix * rotation;
    place->m_blend = blend;
    m_laserStart = GetTranslation(&m_matrix);
    if (m_colli) {
        m_colli->SetPosition(GetTranslation(&m_matrix));
    }
    if (m_target) {
        m_target->SetPosition(GetTranslation(&m_matrix));
    }
    return false;
}

void DevilDoomCtrlUnit_Bit::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_DAMAGED;
    m_health -= param.m_damage;
    if (m_health <= 0.0f) {
        StageStatus::Instance()->m_gauges.Add(HeroDarkGauges::HERO,
                                              m_devilDoomParam->m_params.bitHeroGauge);
        m_state = STATE_BREAK;
    }
}

bool DevilDoomCtrlUnit_Bit::Appear() {
    if (m_devilDoomParam->m_bitAppearTimer > 0.0f) {
        return false;
    }
    m_devilDoomParam->m_bitAppearTimer = m_devilDoomParam->m_params.bitAppearInterval;
    m_health = m_devilDoomParam->m_params.bitHealth;
    m_matrix = g_identityMatrix;

    m_bodyEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
        DEVIL_DOOM_EFFECT_BKBIT);
    boost::shared_ptr<EffectElement> effect(m_bodyEffect.lock());
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli = manager->CreateSphere(GetTranslation(&m_matrix), 15.0f, 0x80, CULLING_GROUP_BOSS, 0,
                                    g_noOwner, g_zeroVector);
    if (m_colli) {
        m_colli->SetWantsHitInfo(true);

        boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
        boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
        if (attack) {
            attack->m_attackEnabled = false;
            attack->m_defense = ATTACK_LEVEL_1;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = GetDamageCallback();
        }
    }
    m_target = Target::Create(Target::Status::Weapon);

    /* Starts at the nearest of the three points of the boss's model, with an effect at each. */
    MotionTransform *transform;
    Vector3 point;
    int nearest = -1;
    float nearestDistance;
    Vector3 start;
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_blend = 0.0f;
    for (int i = 0; i < 3; i++) {
        transform = stMtnGetNodeTransform(m_devilDoomParam->m_motion, i + 0x42F);
        point.x = transform->matrix.values[0][3];
        point.y = transform->matrix.values[1][3];
        point.z = transform->matrix.values[2][3];
        float distance = (point - GetTranslation(&m_matrix)).Length();
        if (nearest < 0 || distance < nearestDistance) {
            nearestDistance = distance;
            nearest = i;
            start = point;
        }

        effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
                         DEVIL_DOOM_EFFECT_BIT_BIRTH)
                .lock();
        if (effect) {
            Matrix34 matrix;
            MotionMatrixToMatrix34(&matrix, &transform->matrix);
            effect->SetBaseMatrix(matrix);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
    }
    m_position = m_devilDoomParam->m_bitGroups[m_group].m_matrix.Inverse().TransformPoint(start);
    m_matrix.RotateZ(m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.z);
    m_matrix.RotateY(m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.y);
    m_matrix.RotateX(m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.x);
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.x =
        DegreesToRadians(180.0f - 360.0f * RandomFloat());
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.y =
        DegreesToRadians(180.0f - 360.0f * RandomFloat());
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.z =
        DegreesToRadians(180.0f - 360.0f * RandomFloat());

    /* Spins about a random axis. */
    m_spin.x = 1.0f - 2.0f * RandomFloat();
    m_spin.y = 1.0f - 2.0f * RandomFloat();
    m_spin.z = 1.0f - 2.0f * RandomFloat();
    float speed = DegreesToRadians(m_devilDoomParam->m_params.bitSpinSpeed);
    m_spin = m_spin.Normalized() * speed;
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_active = 1;
    return true;
}

void DevilDoomCtrlUnit_Bit::StartCharge() {
    m_chargeEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
        DEVIL_DOOM_EFFECT_BKBITLIGHT);
    boost::shared_ptr<EffectElement> effect(m_chargeEffect.lock());
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

void DevilDoomCtrlUnit_Bit::StopCharge() {
    boost::shared_ptr<EffectElement> effect(m_chargeEffect.lock());
    if (effect) {
        effect->SetStopRequested();
    }
    m_laserStopped = 1;
}

void DevilDoomCtrlUnit_Bit::Break() {
    boost::shared_ptr<EffectElement> effect(m_bodyEffect.lock());
    if (effect) {
        effect->Deactivate();
    }
    effect = m_chargeEffect.lock();
    if (effect) {
        effect->Deactivate();
    }
    m_laserStopped = 1;
    if (m_colli) {
        m_colli.reset();
    }
    if (m_target) {
        m_target.reset();
    }
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_active = 0;

    effect = Effect::PJS::EffectManagerPJS::Instance()
                 ->Create(boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
                          DEVIL_DOOM_EFFECT_BIT_CRASH)
                 .lock();
    if (effect) {
        effect->SetBasePosition(GetTranslation(&m_matrix));
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    AudioManager::Instance()->Play(SE_ZH050_BIT_DAMAGE, &m_laserStart, 0, SE_OPTION_POSITION);
}

void DevilDoomCtrlUnit_Bit::Remove() {
    boost::shared_ptr<EffectElement> effect(m_bodyEffect.lock());
    if (effect) {
        effect->RequestStop();
    }
    effect = m_chargeEffect.lock();
    if (effect) {
        effect->RequestStop();
    }
    m_laserStopped = 1;
    if (m_colli) {
        m_colli.reset();
    }
    if (m_target) {
        m_target.reset();
    }
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_active = 0;
}

DevilDoomCtrlUnit_BitLaser::DevilDoomCtrlUnit_BitLaser(DevilDoomVarParam *param,
                                                       const Vector3 *startSource,
                                                       const Vector3 *directionSource,
                                                       const u8 *stopFlag, float maxLength)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_startSource = startSource;
    m_directionSource = directionSource;
    m_stopFlag = stopFlag;
    m_start = *m_startSource;
    m_direction = *m_directionSource;
    m_maxLength = maxLength;
    m_follows = 1;
    Init();
}

DevilDoomCtrlUnit_BitLaser::DevilDoomCtrlUnit_BitLaser(DevilDoomVarParam *param,
                                                       const Vector3 &start,
                                                       const Vector3 &direction, float maxLength)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_startSource = 0;
    m_directionSource = 0;
    m_stopFlag = 0;
    m_start = start;
    m_direction = direction;
    m_maxLength = maxLength;
    m_follows = 0;
    Init();
}

DevilDoomCtrlUnit_BitLaser::~DevilDoomCtrlUnit_BitLaser() {
    boost::shared_ptr<EffectElement> effect(m_beamEffect.lock());
    if (effect) {
        effect->Deactivate();
    }
    effect = m_startEffect.lock();
    if (effect) {
        effect->RequestStop();
    }
    if (m_colli) {
        m_colli.reset();
    }
}

void DevilDoomCtrlUnit_BitLaser::Init() {
    m_phase = PHASE_POST_MODE;
    m_length = 0.0f;
    m_width = 0.0f;
    m_time = 0.0f;
    m_stopping = 0;
    m_beamMatrix = m_matrix = g_identityMatrix;

    m_beamEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
        DEVIL_DOOM_EFFECT_BIT_LASER);
    boost::shared_ptr<EffectElement> effect(m_beamEffect.lock());
    if (effect) {
        effect->SetMatrixSource(&m_beamMatrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    m_startEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
        DEVIL_DOOM_EFFECT_BIT_FIRE);
    effect = m_startEffect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli = manager->CreateCapsule(m_start, 0.5f * m_length, m_width, g_zeroRotation,
                                     ROTATE_ORDER_XYZ, 0, CULLING_GROUP_BOSS, 0, g_noOwner,
                                     g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
    if (m_colli) {
        m_colli->SetWantsHitInfo(true);

        boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
        boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
        if (attack) {
            attack->m_damage = 1.0f;
            attack->m_strength = ATTACK_LEVEL_4;
            attack->m_kindFlags = ATTACK_KIND_BULLET;
            attack->m_attackEnabled = true;
            attack->m_hitBeforeCallback = GetHitBeforeCallback();
            attack->m_damageEnabled = false;
        }
    }
}

bool DevilDoomCtrlUnit_BitLaser::Update(float arg) {
    m_time += arg;
    if (m_stopFlag && *m_stopFlag != 0) {
        m_stopping = 1;
        m_stopFlag = 0;
        m_directionSource = 0;
        m_startSource = 0;
    }
    if (m_startSource) {
        m_start = *m_startSource;
    }
    if (m_directionSource) {
        m_direction = *m_directionSource;
    }

    /* The beam widens or narrows over bitLaserScaleTime (assumed positive). */
    if (m_stopping) {
        m_width -= arg / m_devilDoomParam->m_params.bitLaserScaleTime;
        if (m_width < 0.0f) {
            m_width = 0.0f;
            return true;
        }
    } else {
        m_width += arg / m_devilDoomParam->m_params.bitLaserScaleTime;
        if (m_width > 1.0f) {
            m_width = 1.0f;
        }
    }
    m_length += arg * m_devilDoomParam->m_params.bitLaserSpeed;

    /* The matrix's columns: right, up and forward along the direction. */
    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 forward(m_direction.Normalized());
    Vector3 right(Cross(up, forward));
    if (right.Length() < 0.0001) {
        up = Vector3(1.0f, 0.0f, 0.0f);
        right = Cross(up, forward).Normalized();
    } else {
        right.Normalize();
    }
    up = Cross(forward, right);
    m_matrix = g_identityMatrix;
    m_matrix.Translate(m_start);
    m_matrix.values[0][0] = right.x;
    m_matrix.values[1][0] = right.y;
    m_matrix.values[2][0] = right.z;
    m_matrix.values[0][1] = up.x;
    m_matrix.values[1][1] = up.y;
    m_matrix.values[2][1] = up.z;
    m_matrix.values[0][2] = forward.x;
    m_matrix.values[1][2] = forward.y;
    m_matrix.values[2][2] = forward.z;
    m_beamMatrix = m_matrix;

    float length;
    if (m_follows) {
        if (m_length > m_maxLength) {
            m_length = m_maxLength;
        }
        length = m_length;
    } else if (m_length > m_maxLength) {
        /* The beam moves on past its maximum length; once its end is behind the player, it
         * stops. */
        float overshoot;
        m_beamMatrix.Translate(0.0f, 0.0f, m_length - m_maxLength);
        length = m_maxLength;
        boost::shared_ptr<EffectElement> effect(m_startEffect.lock());
        if (effect && m_time > 0.5f) {
            effect->RequestStop();
        }
        overshoot = m_length - m_maxLength;
        Vector3 player(m_matrix.Inverse().TransformPoint(m_devilDoomParam->m_targetPosition));
        if (overshoot > m_devilDoomParam->m_params.bitLaserMinOvershoot && overshoot > player.z) {
            m_stopping = 1;
        }
    } else {
        length = m_length;
    }

    m_beamMatrix.Scale(m_width, m_width, length / 100.0f);
    Vector3 position(0.0f, 0.0f, 50.0f);
    position = m_beamMatrix.TransformPoint(position);
    Angle3 angles;
    GetRotXYZ(&angles, &m_matrix);
    /* The original does not test the collision object here; Init must have created it. */
    m_colli->SetPosition(position);
    m_colli->SetRotation(angles);
    m_colli->SetSize(m_width, 0.0f, 0.5f * length, -2);
    if (m_startSource) {
        m_soundPosition = position;
        m_soundPosition.y = 0.0f;
    } else {
        m_soundPosition = position;
    }
    AudioManager::Instance()->Play(SE_ZH051_BIT_LASER, &m_soundPosition, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
    return false;
}

void DevilDoomCtrlUnit_BitLaser::OnHitBefore(AttackCallbackParam &param) {
    /* The original locks the attack twice and tests neither; the first lock keeps it alive for the
     * second, so the attack must still exist when the callback runs. */
    boost::weak_ptr<CharaColliAttack> attackWeak(param.m_attacker);
    boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
    param.m_direction = param.m_point - m_devilDoomParam->m_charInfo->m_position;
    param.m_damage = attackWeak.lock()->m_damage;
}
