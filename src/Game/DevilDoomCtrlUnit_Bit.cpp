/* The bits of the DEVIL_DOOM boss and their lasers: DevilDoomCtrlUnit_BitLaser,
 * DevilDoomCtrlUnit_Bit, DevilDoomCtrlUnit_BitGroupControl and DevilDoomCtrlUnit_BitAttackControl
 * (class names from RTTI). The file name is inferred from the class names. */

#include "Game/AngleConversion.h"
#include "Game/BossCtrlUnit.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/DevilDoomCtrlUnit.h"
#include "Game/DevilDoomVarParam.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/SharedConstants.h"
#include "Game/Target.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The heights of the three groups above the boss, the radii of their rings, and the heights of the
 * groups in attack pattern 2 (names inferred). */
static const float s_groupHeights[3] = {-40.0f, 20.0f, 80.0f};
static const float s_groupRadii[3] = {180.0f, 200.0f, 180.0f};
static const float s_patternHeights[3] = {120.0f, 100.0f, 80.0f};

DevilDoomCtrlUnit_BitAttackControl::DevilDoomCtrlUnit_BitAttackControl(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    int group;
    int slot;
    UnkDevilDoomEntry_8030C820 *entry;
    UnkDevilDoomSubEntry_8030C868 *slots;
    Fn8040Matrix34 matrix;

    field_0x4 = 2;
    m_timer = 0.0f;
    for (group = 0; group < 3; group++) {
        m_devilDoomParam->m_bitGroups[group].m_hold = 1;
        for (slot = 0; slot < 8; slot++) {
            m_devilDoomParam->m_bitGroups[group].m_slots[slot].m_hold = 1;
        }
    }

    switch (m_devilDoomParam->field_0x628) {
    case 1:
        break;
    case 2:
        /* Stacks the groups at the heights in s_patternHeights with the third radius. */
        m_timer = m_devilDoomParam->m_params.field_0xCC - m_devilDoomParam->m_params.field_0x98;
        for (group = 0; group < 3; group++) {
            entry = &m_devilDoomParam->m_bitGroups[group];
            entry->m_position = lbl_805E07A0;
            entry->m_position.y = s_patternHeights[group];
            entry->m_rotation.z = 0.0f;
            entry->m_rotation.x = 0.0f;
            entry->m_scale = Fn8040Vector3(1.0f, 1.0f, 1.0f);
            entry->m_blend = 0.0f;
            slots = entry->m_slots;
            matrix = lbl_805E0720;
            for (slot = 0; slot < 8; slot++) {
                slots[slot].m_position = matrix * Fn8040Vector3(0.0f, 0.0f, s_groupRadii[2]);
                slots[slot].m_blend = 0.0f;
                fn_8040B848(&matrix, 2.0f * lbl_805FAD38 / 8.0f);
            }
        }
        break;
    case 3:
        /* Puts the three groups in one ring with the second radius, each turned by a third of the
         * angle between two bits. */
        for (group = 0; group < 3; group++) {
            entry = &m_devilDoomParam->m_bitGroups[group];
            entry->m_position = lbl_805E07A0;
            entry->m_position.y = 0.0f;
            entry->m_rotation.z = 0.0f;
            entry->m_rotation.x = 0.0f;
            entry->m_scale = Fn8040Vector3(1.0f, 1.0f, 1.0f);
            entry->m_blend = 0.0f;
            int turns = (int)(entry->m_rotation.y / (2.0f * lbl_805FAD38 / 8.0f));
            entry->m_rotation.y = 2.0f * lbl_805FAD38 / 8.0f * (turns + group / 3.0f);
            slots = entry->m_slots;
            matrix = lbl_805E0720;
            for (slot = 0; slot < 8; slot++) {
                slots[slot].m_position = matrix * Fn8040Vector3(0.0f, 0.0f, s_groupRadii[1]);
                slots[slot].m_blend = 0.0f;
                fn_8040B848(&matrix, 2.0f * lbl_805FAD38 / 8.0f);
            }
        }
        break;
    default:
        m_devilDoomParam->field_0x19C = 0;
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
    if (m_devilDoomParam->field_0x19C == 2) {
        m_devilDoomParam->field_0x19C = 0;
    }
    m_devilDoomParam->field_0x628 = 0;
}

bool DevilDoomCtrlUnit_BitAttackControl::Update(float arg) {
    int group;
    int slot;

    if (m_devilDoomParam->field_0x19C != 2) {
        Finish();
        return false;
    }
    if (!m_devilDoomParam->field_0x1A) {
        Finish();
        return false;
    }
    m_timer += arg;

    switch (m_devilDoomParam->field_0x628) {
    case 1:
        /* Releases all groups at once. */
        for (group = 0; group < 3; group++) {
            if (m_devilDoomParam->m_bitGroups[group].m_hold) {
                m_devilDoomParam->m_bitGroups[group].m_hold = 0;
            }
        }
        if (m_timer > m_devilDoomParam->m_params.field_0xB8) {
            Finish();
        }
        break;
    case 2:
        fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x8146, 0, this, 2, 0, 3);
        if (m_timer > m_devilDoomParam->m_params.field_0xCC) {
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
    case 3:
        if (m_timer > m_devilDoomParam->m_params.field_0x98) {
            for (group = 0; group < 3; group++) {
                if (m_devilDoomParam->m_bitGroups[group].m_hold) {
                    m_devilDoomParam->m_bitGroups[group].m_hold = 0;
                }
            }
        }
        if (m_timer > m_devilDoomParam->m_params.field_0xD4) {
            Finish();
        }
        break;
    case 4:
        if (m_timer > m_devilDoomParam->m_params.field_0x98) {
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
        UnkDevilDoomEntry_8030C820 *entry = &m_devilDoomParam->m_bitGroups[group];
        entry->m_position = lbl_805E07A0;
        entry->m_position.y = s_groupHeights[group];
        entry->m_rotation.z = 0.0f;
        entry->m_rotation.x = 0.0f;
        entry->m_scale = Fn8040Vector3(1.0f, 1.0f, 1.0f);
        entry->m_blend = 0.0f;
        entry->m_hold = 0;
        UnkDevilDoomSubEntry_8030C868 *slots = entry->m_slots;
        Fn8040Matrix34 matrix(lbl_805E0720);
        for (slot = 0; slot < 8; slot++) {
            slots[slot].m_position = matrix * Fn8040Vector3(0.0f, 0.0f, s_groupRadii[group]);
            slots[slot].m_blend = 0.0f;
            slots[slot].m_recall = 1;
            fn_8040B848(&matrix, 2.0f * lbl_805FAD38 / 8.0f);
        }
    }
    m_devilDoomParam->field_0x628 = 4;
    m_timer = 0.0f;
}

DevilDoomCtrlUnit_BitGroupControl::DevilDoomCtrlUnit_BitGroupControl(DevilDoomVarParam *param,
                                                                     int index)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    field_0x4 = 2;
    m_index = index;
    m_created = 0;
    //! @bug The original leaves m_timer unset. Patterns 2 and 3 test it when the group was not held
    //! when the pattern started.
#ifndef SHADOW_MATCHING
    m_timer = 0.0f;
#endif
    UnkDevilDoomEntry_8030C820 *entry = &m_devilDoomParam->m_bitGroups[m_index];
    entry->m_blend = 1.0f;
    entry->m_position = entry->m_rotation = lbl_805E07A0;
    entry->m_scale = Fn8040Vector3(1.0f, 1.0f, 1.0f);
    entry->m_position.y = s_groupHeights[m_index];
    entry->m_hold = 0;
    UnkDevilDoomSubEntry_8030C868 *slots = entry->m_slots;
    Fn8040Matrix34 matrix(lbl_805E0720);
    for (int slot = 0; slot < 8; slot++) {
        slots[slot].m_position = matrix * Fn8040Vector3(0.0f, 0.0f, s_groupRadii[m_index]);
        slots[slot].m_blend = 0.0f;
        //! @bug The original leaves the slot angles unset until the bit's first Appear randomizes
        //! them. That Appear turns the bit's matrix by them first, and the first blend starts from
        //! that matrix; a bit waiting to appear also adds its spin to them.
#ifndef SHADOW_MATCHING
        slots[slot].m_rotation = lbl_805E07A0;
#endif
        fn_8040B848(&matrix, 2.0f * lbl_805FAD38 / 8.0f);
    }
}

DevilDoomCtrlUnit_BitGroupControl::~DevilDoomCtrlUnit_BitGroupControl() {}

bool DevilDoomCtrlUnit_BitGroupControl::Update(float arg) {
    UnkDevilDoomEntry_8030C820 *entry = &m_devilDoomParam->m_bitGroups[m_index];
    m_timer += arg;
    if (!m_created) {
        for (int slot = 0; slot < 8; slot++) {
            entry->m_slots[slot].m_blend = 1.0f;
            m_devilDoomParam->AddCtrlUnit(
                new DevilDoomCtrlUnit_Bit(m_devilDoomParam, m_index, slot));
        }
        m_created = 1;
    }

    /* Except in pattern 3, odd groups turn the other way. */
    switch (m_devilDoomParam->field_0x628) {
    default:
        entry->m_rotation.y += (m_index % 2 ? -1.0f : 1.0f) *
                               (arg * DegreesToRadians(m_devilDoomParam->m_params.field_0x8C));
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
    case 1:
        entry->m_rotation.y += (m_index % 2 ? -1.0f : 1.0f) *
                               (arg * DegreesToRadians(m_devilDoomParam->m_params.field_0xBC));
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
    case 2:
        entry->m_rotation.y += (m_index % 2 ? -1.0f : 1.0f) *
                               (arg * DegreesToRadians(m_devilDoomParam->m_params.field_0xC4));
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
        /* Once released for longer than field_0x9C + field_0x98, the group's ring widens. */
        if (m_timer >
            m_devilDoomParam->m_params.field_0x9C + m_devilDoomParam->m_params.field_0x98) {
            entry->m_scale.x += arg * m_devilDoomParam->m_params.field_0xC8;
            entry->m_scale.z += arg * m_devilDoomParam->m_params.field_0xC8;
        }
        break;
    case 3:
        entry->m_rotation.y += arg * DegreesToRadians(m_devilDoomParam->m_params.field_0xD8);
        if (entry->m_hold) {
            m_timer = m_devilDoomParam->m_params.field_0xDC;
            for (int slot = 0; slot < 8; slot++) {
                entry->m_slots[slot].m_hold = 1;
            }
        } else if (m_timer > m_devilDoomParam->m_params.field_0xDC) {
            /* Releases up to field_0xE4 held bits at random. */
            int held = 0;
            for (int slot = 0; slot < 8; slot++) {
                if (entry->m_slots[slot].m_hold) {
                    held++;
                }
            }
            for (int count = m_devilDoomParam->m_params.field_0xE4; held != 0 && count != 0;
                 held--, count--) {
                /* A draw of 1.0f makes pick equal held, so the first such draw misses. held still
                 * drops, so a later draw of 1.0f can release a bit. */
                int pick = (int)(held * fn_8040EE90());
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

    /* Blends from the last pose to the group's place over field_0x98 (assumed positive). */
    float blend = entry->m_blend;
    if (blend < 0.0001) {
        m_previousPosition = m_position;
        m_previousRotation = m_rotation;
        m_previousScale = m_scale;
    }
    blend += arg / m_devilDoomParam->m_params.field_0x98;
    if (blend > 1.0f) {
        blend = 1.0f;
    }

    Fn8040Vector3 position(entry->m_position);
    if (blend < 1.0f) {
        position = position * blend + m_previousPosition * (1.0f - blend);
    }
    m_position = position;

    Fn8040Matrix34 rotation(lbl_805E0720);
    fn_8040B80C(&rotation, entry->m_rotation.z);
    fn_8040B848(&rotation, entry->m_rotation.y);
    fn_8040B884(&rotation, entry->m_rotation.x);
    if (blend < 1.0f) {
        rotation = fn_8040EFA4(&m_previousRotation, &rotation, blend);
    }
    m_rotation = rotation;

    Fn8040Vector3 scale(entry->m_scale);
    if (blend < 1.0f) {
        scale = scale * blend + m_previousScale * (1.0f - blend);
    }
    m_scale = scale;

    entry->m_matrix = lbl_805E0720;
    fn_8040B59C(&entry->m_matrix, m_devilDoomParam->m_charInfo->m_position + position);
    entry->m_matrix = fn_8001E044(entry->m_matrix, rotation);
    fn_8040B790(&entry->m_matrix, scale);
    m_worldPosition = fn_8040FB08(&entry->m_matrix);
    entry->m_blend = blend;
    return false;
}

DevilDoomCtrlUnit_Bit::DevilDoomCtrlUnit_Bit(DevilDoomVarParam *param, int group, int slot)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    field_0x4 = 2;
    m_group = group;
    m_slot = slot;
    m_state = 1;
    //! @bug The original leaves m_timer and m_spin unset. Update adds to the timer from the first
    //! frame and tests it once the bit has appeared, and applies the spin before Appear sets it.
#ifndef SHADOW_MATCHING
    m_timer = 0.0f;
    m_spin = lbl_805E07A0;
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
    if (m_probe) {
        m_probe.reset();
    }
    if (m_target) {
        m_target.reset();
    }
}

/* The states: 1 waits to appear, 2 aims at the player, 3 charges and fires, 4 waits while a
 * following laser runs, 5 stops the charge, 6 breaks, 7 and 8 remove the bit, 9 waits for the
 * attack to end and 10 waits to appear again. */
bool DevilDoomCtrlUnit_Bit::Update(float arg) {
    if (m_devilDoomParam->field_0x24 <= 0.0f) {
        return true;
    }
    UnkDevilDoomSubEntry_8030C868 *place = &m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot];
    m_timer += arg;

    switch (m_state) {
    case 1:
        if (Appear()) {
            m_state = 2;
        }
        break;
    case 2:
        m_nextState = 0;
        place->m_recall = 0;
        if (!place->m_hold && m_devilDoomParam->field_0x1A) {
            switch (m_devilDoomParam->field_0x628) {
            case 1:
                /* Fires when the player is within 45 degrees of the bit, seen from the boss. */
                if (m_timer < m_devilDoomParam->m_params.field_0x94) {
                    break;
                }
                {
                    Fn8040Vector3 toBit(fn_8040FB08(&m_matrix) -
                                        m_devilDoomParam->m_charInfo->m_position);
                    Fn8040Vector3 toPlayer(m_devilDoomParam->field_0x1D4 -
                                           m_devilDoomParam->m_charInfo->m_position);
                    float limit = std::cos(DegreesToRadians(45.0f));
                    toPlayer.y = 0.0f;
                    toBit.y = 0.0f;
                    if (fn_8040CF90(fn_8040CEE8(toBit), fn_8040CEE8(toPlayer)) > limit) {
                        StartCharge();
                        m_state = 3;
                        m_nextState = 5;
                        m_timer = 0.0f;
                        m_laserTarget = m_devilDoomParam->field_0x1D4;
                    }
                }
                break;
            case 2:
                StartCharge();
                m_state = 3;
                m_nextState = 5;
                m_timer = 0.0f;
                break;
            case 3: {
                /* Fires when the player is on the bit's side of the boss, else holds. */
                Fn8040Vector3 toBit(fn_8040FB08(&m_matrix) -
                                    m_devilDoomParam->m_charInfo->m_position);
                Fn8040Vector3 toPlayer(m_devilDoomParam->field_0x1D4 -
                                       m_devilDoomParam->m_charInfo->m_position);
                toPlayer.y = 0.0f;
                toBit.y = 0.0f;
                if (fn_8040CF90(fn_8040CEE8(toBit), fn_8040CEE8(toPlayer)) > 0.0f) {
                    StartCharge();
                    m_state = 3;
                    m_nextState = 5;
                    m_timer = 0.0f;
                } else {
                    place->m_hold = 1;
                }
                break;
            }
            default:
                /* Fires when the player is near the bit. */
                if (m_timer < m_devilDoomParam->m_params.field_0x94) {
                    break;
                }
                {
                    Fn8040Vector3 offset(m_devilDoomParam->field_0x1D4 - fn_8040FB08(&m_matrix));
                    if (fn_8040CF50(offset) < m_devilDoomParam->m_params.field_0xAC) {
                        StartCharge();
                        m_state = 3;
                        m_nextState = 5;
                        m_timer = 0.0f;
                        m_laserTarget = m_devilDoomParam->field_0x1D4;
                    }
                }
                break;
            }
        }
        break;
    case 3:
        if (place->m_recall || !m_devilDoomParam->field_0x1A) {
            m_state = m_nextState;
            break;
        }
        if (m_timer < m_devilDoomParam->m_params.field_0x9C) {
            break;
        }
        {
            switch (m_devilDoomParam->field_0x628) {
            case 1:
            default:
                /* A fixed laser at where the player was. */
                m_laserStart = fn_8040FB08(&m_matrix);
                fn_8040CE04(&m_laserTarget, &m_laserStart);
                m_devilDoomParam->AddCtrlUnit(
                    new DevilDoomCtrlUnit_BitLaser(m_devilDoomParam, m_laserStart, m_laserTarget,
                                                   m_devilDoomParam->m_params.field_0xC0));
                m_state = 5;
                break;
            case 2:
                /* A laser that points down (up for a group below the boss) and follows the
                 * bit. */
                m_laserStart = fn_8040FB08(&m_matrix);
                m_laserTarget = Fn8040Vector3(0.0f, -1.0f, 0.0f);
                if (m_devilDoomParam->m_bitGroups[m_group].m_position.y < 0.0f) {
                    m_laserTarget.y = 1.0f;
                }
                m_laserStopped = 0;
                m_devilDoomParam->AddCtrlUnit(new DevilDoomCtrlUnit_BitLaser(
                    m_devilDoomParam, &m_laserStart, &m_laserTarget, &m_laserStopped,
                    m_devilDoomParam->m_params.field_0xD0));
                m_state = 4;
                m_nextState = 8;
                m_timer = 0.0f;
                break;
            case 3:
                /* A fixed laser away from the boss. */
                m_laserStart = fn_8040FB08(&m_matrix);
                m_laserTarget = m_laserStart - m_devilDoomParam->m_charInfo->m_position;
                m_devilDoomParam->AddCtrlUnit(
                    new DevilDoomCtrlUnit_BitLaser(m_devilDoomParam, m_laserStart, m_laserTarget,
                                                   m_devilDoomParam->m_params.field_0xE0));
                place->m_hold = 1;
                m_state = 5;
                break;
            }
        }
        break;
    case 4:
        if (place->m_recall || !m_devilDoomParam->field_0x1A) {
            m_state = m_nextState;
            break;
        }
        switch (m_devilDoomParam->field_0x628) {
        case 2: {
            /* Ends when the bit is 100 further from the boss than the player. */
            Fn8040Vector3 toBit(fn_8040FB08(&m_matrix) - m_devilDoomParam->m_charInfo->m_position);
            Fn8040Vector3 toPlayer(m_devilDoomParam->field_0x1D4 -
                                   m_devilDoomParam->m_charInfo->m_position);
            toPlayer.y = 0.0f;
            toBit.y = 0.0f;
            float limit = 100.0f + fn_8040CF50(toPlayer);
            if (fn_8040CF50(toBit) > limit) {
                m_state = m_nextState;
            }
            break;
        }
        }
        break;
    case 5:
        StopCharge();
        m_state = 2;
        m_timer = 0.0f;
        break;
    case 6:
        Break();
        m_state = 10;
        m_timer = 0.0f;
        break;
    case 7:
        Remove();
        m_state = 10;
        m_timer = m_devilDoomParam->m_params.field_0x90;
        break;
    case 8:
        Remove();
        m_state = 9;
        m_timer = m_devilDoomParam->m_params.field_0x90;
        place->m_done = 1;
        break;
    case 9:
        if (!place->m_done) {
            m_state = 1;
        }
        break;
    case 10:
        if (m_devilDoomParam->field_0x628 == 2) {
            place->m_done = 1;
            m_state = 9;
        } else if (m_timer > m_devilDoomParam->m_params.field_0x90) {
            m_state = 1;
        }
        break;
    }

    /* Blends from the last pose to the bit's place over field_0x98 (assumed positive). */
    float blend = place->m_blend;
    if (blend < 0.0001) {
        m_previousPosition = m_position;
        m_previousRotation = m_matrix;
        fn_8040FA20(&m_previousRotation, lbl_805E07A0);
    }
    blend += arg / m_devilDoomParam->m_params.field_0x98;
    if (blend > 1.0f) {
        blend = 1.0f;
    }

    Fn8040Vector3 position(place->m_position);
    if (blend < 1.0f) {
        position = position * blend + m_previousPosition * (1.0f - blend);
    }
    m_position = position;

    AddVector(&place->m_rotation, fn_80093230(&m_spin, arg));
    Fn8040Matrix34 rotation(lbl_805E0720);
    fn_8040B80C(&rotation, place->m_rotation.z);
    fn_8040B848(&rotation, place->m_rotation.y);
    fn_8040B884(&rotation, place->m_rotation.x);
    if (blend < 1.0f) {
        rotation = fn_8040EFA4(&m_previousRotation, &rotation, blend);
    }

    m_matrix = lbl_805E0720;
    fn_8040B59C(&m_matrix, m_devilDoomParam->m_bitGroups[m_group].m_matrix * position);
    m_matrix = fn_8001E044(m_matrix, rotation);
    place->m_blend = blend;
    m_laserStart = fn_8040FB08(&m_matrix);
    if (m_probe) {
        m_probe->SetPosition(fn_8040FB08(&m_matrix));
    }
    if (m_target) {
        fn_800CCE38(m_target.get(), fn_8040FB08(&m_matrix));
    }
    return false;
}

void DevilDoomCtrlUnit_Bit::fn_8023357C(AttackCallbackParam &param) {
    param.field_0x54 = 1;
    m_health -= param.field_0x50;
    if (m_health <= 0.0f) {
        fn_8016F0CC(&UnkManager_80079808::Instance()->field_0x70C, 0,
                    m_devilDoomParam->m_params.field_0x88);
        m_state = 6;
    }
}

bool DevilDoomCtrlUnit_Bit::Appear() {
    if (m_devilDoomParam->field_0x62C > 0.0f) {
        return false;
    }
    m_devilDoomParam->field_0x62C = m_devilDoomParam->m_params.field_0xB0;
    m_health = m_devilDoomParam->m_params.field_0x84;
    m_matrix = lbl_805E0720;

    m_bodyEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->field_0x6C), 6);
    boost::shared_ptr<EffectElement> effect(m_bodyEffect.lock());
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }

    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    m_probe = fn_800C7EA8(world, fn_8040FB08(&m_matrix), 15.0f, 0x80, 4, 0,
                          boost::weak_ptr<CharInfo>(lbl_805EE698), lbl_805E07A0);
    if (m_probe) {
        m_probe->SetField0x2C(1);

        boost::weak_ptr<CharaColliAttack> attackWeak(fn_800C4374(world, m_probe));
        boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
        if (attack) {
            attack->field_0x54 = 0;
            attack->field_0x3C = 1;
            attack->field_0x55 = 1;
            attack->field_0x1C = fn_80335A80();
        }
    }
    m_target = fn_801E72DC(0x800);

    /* Starts at the nearest of the three points of the boss's model, with an effect at each. */
    MotionTransform *transform;
    Fn8040Vector3 point;
    int nearest = -1;
    float nearestDistance;
    Fn8040Vector3 start;
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_blend = 0.0f;
    for (int i = 0; i < 3; i++) {
        transform = fn_80415E70(m_devilDoomParam->field_0x3C, i + 0x42F);
        point.x = transform->matrix.values[0][3];
        point.y = transform->matrix.values[1][3];
        point.z = transform->matrix.values[2][3];
        float distance = fn_8040CF50(point - fn_8040FB08(&m_matrix));
        if (nearest < 0 || distance < nearestDistance) {
            nearestDistance = distance;
            nearest = i;
            start = point;
        }

        effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->field_0x6C), 0x23)
                .lock();
        if (effect) {
            Fn8040Matrix34 matrix;
            fn_80016370(&matrix, &transform->matrix);
            fn_80425E68(effect.get(), matrix);
            effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
        }
    }
    m_position = fn_8040BEF8(&m_devilDoomParam->m_bitGroups[m_group].m_matrix) * start;
    fn_8040B80C(&m_matrix, m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.z);
    fn_8040B848(&m_matrix, m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.y);
    fn_8040B884(&m_matrix, m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.x);
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.x =
        DegreesToRadians(180.0f - 360.0f * fn_8040EE90());
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.y =
        DegreesToRadians(180.0f - 360.0f * fn_8040EE90());
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_rotation.z =
        DegreesToRadians(180.0f - 360.0f * fn_8040EE90());

    /* Spins about a random axis. */
    m_spin.x = 1.0f - 2.0f * fn_8040EE90();
    m_spin.y = 1.0f - 2.0f * fn_8040EE90();
    m_spin.z = 1.0f - 2.0f * fn_8040EE90();
    float speed = DegreesToRadians(m_devilDoomParam->m_params.field_0xB4);
    m_spin = fn_8040CEE8(m_spin) * speed;
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_active = 1;
    return true;
}

void DevilDoomCtrlUnit_Bit::StartCharge() {
    m_chargeEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->field_0x6C), 0xA);
    boost::shared_ptr<EffectElement> effect(m_chargeEffect.lock());
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
}

void DevilDoomCtrlUnit_Bit::StopCharge() {
    boost::shared_ptr<EffectElement> effect(m_chargeEffect.lock());
    if (effect) {
        effect->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
    }
    m_laserStopped = 1;
}

void DevilDoomCtrlUnit_Bit::Break() {
    boost::shared_ptr<EffectElement> effect(m_bodyEffect.lock());
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    effect = m_chargeEffect.lock();
    if (effect) {
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    m_laserStopped = 1;
    if (m_probe) {
        m_probe.reset();
    }
    if (m_target) {
        m_target.reset();
    }
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_active = 0;

    effect = Effect::PJS::EffectManagerPJS::Instance()
                 ->Create(boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->field_0x6C), 0)
                 .lock();
    if (effect) {
        fn_80425E4C(effect.get(), fn_8040FB08(&m_matrix));
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x8132, &m_laserStart, 0, 1);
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
    if (m_probe) {
        m_probe.reset();
    }
    if (m_target) {
        m_target.reset();
    }
    m_devilDoomParam->m_bitGroups[m_group].m_slots[m_slot].m_active = 0;
}

DevilDoomCtrlUnit_BitLaser::DevilDoomCtrlUnit_BitLaser(DevilDoomVarParam *param,
                                                       const Fn8040Vector3 *startSource,
                                                       const Fn8040Vector3 *directionSource,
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
                                                       const Fn8040Vector3 &start,
                                                       const Fn8040Vector3 &direction,
                                                       float maxLength)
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
        effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
    }
    effect = m_startEffect.lock();
    if (effect) {
        effect->RequestStop();
    }
    if (m_probe) {
        m_probe.reset();
    }
}

void DevilDoomCtrlUnit_BitLaser::Init() {
    field_0x4 = 2;
    m_length = 0.0f;
    m_width = 0.0f;
    m_time = 0.0f;
    m_stopping = 0;
    m_beamMatrix = m_matrix = lbl_805E0720;

    m_beamEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->field_0x6C), 0x1B);
    boost::shared_ptr<EffectElement> effect(m_beamEffect.lock());
    if (effect) {
        effect->SetMatrixSource(&m_beamMatrix);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }
    m_startEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->field_0x6C), 0x1D);
    effect = m_startEffect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&lbl_8057D6A0.field_0xC.field_0x18);
    }

    UnkWorld_80021B08 *world = WorldSingleton::Instance();
    m_probe = fn_800C799C(world, m_start, lbl_805E07B8, 0, 0, 4, 0,
                          boost::weak_ptr<CharInfo>(lbl_805EE698), lbl_805E07A0, &lbl_805E07B8, 0,
                          0.5f * m_length, m_width);
    if (m_probe) {
        m_probe->SetField0x2C(1);

        boost::weak_ptr<CharaColliAttack> attackWeak(fn_800C4374(world, m_probe));
        boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
        if (attack) {
            attack->field_0x34 = 1.0f;
            attack->field_0x38 = 4;
            attack->field_0x40 = 0x40;
            attack->field_0x54 = 1;
            attack->field_0x10 = fn_80335FFC();
            attack->field_0x55 = 0;
        }
    }
}

bool DevilDoomCtrlUnit_BitLaser::Update(float arg) {
    m_time += arg;
    if (m_stopFlag != 0 && *m_stopFlag != 0) {
        m_stopping = 1;
        m_stopFlag = 0;
        m_directionSource = 0;
        m_startSource = 0;
    }
    if (m_startSource != 0) {
        m_start = *m_startSource;
    }
    if (m_directionSource != 0) {
        m_direction = *m_directionSource;
    }

    /* The beam widens or narrows over the time in field_0xA4 (assumed positive). */
    if (m_stopping) {
        m_width -= arg / m_devilDoomParam->m_params.field_0xA4;
        if (m_width < 0.0f) {
            m_width = 0.0f;
            return true;
        }
    } else {
        m_width += arg / m_devilDoomParam->m_params.field_0xA4;
        if (m_width > 1.0f) {
            m_width = 1.0f;
        }
    }
    m_length += arg * m_devilDoomParam->m_params.field_0xA0;

    /* The matrix's columns: right, up and forward along the direction. */
    Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
    Fn8040Vector3 forward(fn_8040CEE8(m_direction));
    Fn8040Vector3 right(fn_8040CFB8(up, forward));
    if (fn_8040CF50(right) < 0.0001) {
        up = Fn8040Vector3(1.0f, 0.0f, 0.0f);
        right = fn_8040CEE8(fn_8040CFB8(up, forward));
    } else {
        fn_8040CE74(&right);
    }
    up = fn_8040CFB8(forward, right);
    fn_8040C148(&m_matrix, &lbl_805E0720);
    fn_8040B59C(&m_matrix, m_start);
    m_matrix.values[0][0] = right.x;
    m_matrix.values[1][0] = right.y;
    m_matrix.values[2][0] = right.z;
    m_matrix.values[0][1] = up.x;
    m_matrix.values[1][1] = up.y;
    m_matrix.values[2][1] = up.z;
    m_matrix.values[0][2] = forward.x;
    m_matrix.values[1][2] = forward.y;
    m_matrix.values[2][2] = forward.z;
    fn_8040C148(&m_beamMatrix, &m_matrix);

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
        fn_8040B52C(&m_beamMatrix, 0.0f, 0.0f, m_length - m_maxLength);
        length = m_maxLength;
        boost::shared_ptr<EffectElement> effect(m_startEffect.lock());
        if (effect && m_time > 0.5f) {
            effect->RequestStop();
        }
        overshoot = m_length - m_maxLength;
        Fn8040Vector3 player(fn_8040B67C(fn_8040BEF8(&m_matrix), m_devilDoomParam->field_0x1D4));
        if (overshoot > m_devilDoomParam->m_params.field_0xA8 && overshoot > player.z) {
            m_stopping = 1;
        }
    } else {
        length = m_length;
    }

    fn_8040B720(&m_beamMatrix, m_width, m_width, length / 100.0f);
    Fn8040Vector3 position(0.0f, 0.0f, 50.0f);
    position = fn_8040B67C(m_beamMatrix, position);
    UnkRotation3 angles(0.0f, 0.0f, 0.0f);
    fn_80049290(&angles, &m_matrix);
    /* The original does not test the probe here; Init must have created it. */
    m_probe->SetPosition(position);
    m_probe->SetRotation(angles);
    m_probe->SetSize(m_width, -2, 0.0f, 0.5f * length);
    if (m_startSource != 0) {
        m_soundPosition = position;
        m_soundPosition.y = 0.0f;
    } else {
        m_soundPosition = position;
    }
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x8133, &m_soundPosition, this, 3, 0,
                3);
    return false;
}

void DevilDoomCtrlUnit_BitLaser::fn_80233574(AttackCallbackParam &param) {
    /* The original locks the attack twice and tests neither; the first lock keeps it alive for the
     * second, so the attack must still exist when the callback runs. */
    boost::weak_ptr<CharaColliAttack> attackWeak(param.field_0x0);
    boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
    param.field_0x34 = param.field_0x18 - m_devilDoomParam->m_charInfo->m_position;
    param.field_0x50 = attackWeak.lock()->field_0x34;
}
