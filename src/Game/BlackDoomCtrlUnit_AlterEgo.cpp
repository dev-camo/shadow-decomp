/* BlackDoomCtrlUnit_AlterEgo (class name from RTTI). */
#include "Game/BlackDoomCtrlUnit.h"
#include "Game/BlackDoomVarParam.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/EffectManagerPJS.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpUtility.h"
#include "Game/MaterialParam.h"
#include "Game/LandManager.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/MotionControl.h"
#include "Game/MotionRange.h"
#include "Game/SetClumpWorld.h"
#include "Game/AngleConversion.h"
#include "Game/SharedConstants.h"
#include "Game/GameState.h"
#include "Game/UnkMotionEventPayload_802A5A20.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;

/* The stage record numbers of the story's six steps, which are the columns of the select menu, with
 * up to five stages each; -1 where a column has no stage in that row (names inferred). */
static const s32 s_routeStages[6][5] = {
    {-1, -1, 0x05, -1, -1},         {-1, 0x06, 0x07, 0x08, -1},     {-1, 0x09, 0x0A, 0x0B, -1},
    {0x0C, 0x0D, 0x0E, 0x0F, 0x10}, {0x11, 0x12, 0x13, 0x14, 0x15}, {0x16, 0x17, 0x18, 0x19, 0x1A},
};

/* The record numbers of the boss stages at the same positions, -1 where there is none (name
 * inferred). */
static const s32 s_routeBosses[6][5] = {
    {-1, -1, -1, -1, -1},       {-1, -1, -1, 0x1C, -1},   {-1, 0x1D, -1, -1, -1},
    {-1, 0x1E, -1, 0x1F, 0x20}, {0x21, -1, 0x22, -1, -1}, {-1, -1, -1, -1, -1},
};

/* The stage record numbers of the ten final stages (meaning of the order unknown). */
static const s32 s_finalStages[10] = {0x24, 0x23, 0x26, 0x25, 0x27, 0x27, 0x28, 0x29, 0x2B, 0x2A};

BlackDoomCtrlUnit_AlterEgo::BlackDoomCtrlUnit_AlterEgo(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    field_0x4 = 2;
    if (m_blackDoomParam->m_alterEgoCount >= m_blackDoomParam->kAlterEgoLimit) {
        m_slot = -1;
        return;
    }
    m_slot = m_blackDoomParam->m_alterEgoCount++;
    m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 0;
    m_blackDoomParam->m_alterEgos[m_slot].field_0x4 = 0;
    m_blackDoomParam->m_alterEgos[m_slot].field_0x8 = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->m_alterEgos[m_slot].field_0x14 = m_blackDoomParam->m_charInfo->m_rotation.y;

    RpClump *source = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
        RESOURCE_BOSS, m_blackDoomParam->field_0x4->field_0x0));
    m_clump = 0;
    if (source != 0) {
        m_clump = RpClumpClone(source);
    }
    field_0x1C = 0;
    if (m_clump != 0) {
        m_materialParam = new MaterialParam;
        if (m_materialParam != 0) {
            m_materialParam->lightNum = 12;
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
        unsigned int boneId = ResourceManager::Instance()->GetBoneId(
            RESOURCE_BOSS, m_blackDoomParam->field_0x4->field_0x4);
        field_0x1C = stMtnCreatePlayWork(boneId, 1);
    }
    m_motionBinding = 0;
    if (field_0x1C != 0) {
        m_motionBinding = new MotionBinding(m_clump, field_0x1C);
    }
}

BlackDoomCtrlUnit_AlterEgo::~BlackDoomCtrlUnit_AlterEgo() {
    boost::shared_ptr<EffectElement> effect;
    for (int i = 0; i < 5; i++) {
        effect = field_0x64[i].lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }
    if (m_motionBinding != 0) {
        delete m_motionBinding;
        m_motionBinding = 0;
    }
    if (field_0x1C != 0) {
        stMtnDestroyPlayWork(field_0x1C);
        field_0x1C = 0;
    }
    if (m_materialParam != 0) {
        delete m_materialParam;
        m_materialParam = 0;
    }
    if (m_clump != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

/* Runs the alter ego's state in its slot (behaviour from the body; the state numbers are the
 * original's, their names inferred):
 * 0 waits until the previous alter ego has started (the first one is started by the mode units);
 * 1 starts at the boss's place (the first) or at the previous alter ego's place;
 * 2 waits until the one ahead is m_params.field_0x74 away, then enters the world;
 * 3 fades in, 4 follows the one ahead at that distance;
 * 5, 6 and 7 throw disks, drop meteors and throw a boomerang like the boss's attack modes;
 * 8 fades out and leaves the world, 9 waits until the previous alter ego has stopped. */
bool BlackDoomCtrlUnit_AlterEgo::Update(float arg) {
    if (m_slot < 0) {
        return true;
    }
    Vector3 offset;
    switch (m_blackDoomParam->m_alterEgos[m_slot].field_0x0) {
    case 0:
        if (m_slot != 0 && m_blackDoomParam->m_alterEgos[m_slot - 1].field_0x0 != 0) {
            m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 1;
        }
        break;
    case 1:
        if (m_slot == 0) {
            m_blackDoomParam->m_alterEgos[m_slot].field_0x8 =
                m_blackDoomParam->m_charInfo->m_position;
            m_blackDoomParam->m_alterEgos[m_slot].field_0x14 =
                m_blackDoomParam->m_charInfo->m_rotation.y;
        } else {
            m_blackDoomParam->m_alterEgos[m_slot].field_0x8 =
                m_blackDoomParam->m_alterEgos[m_slot - 1].field_0x8;
            m_blackDoomParam->m_alterEgos[m_slot].field_0x14 =
                m_blackDoomParam->m_alterEgos[m_slot - 1].field_0x14;
        }
        m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 2;
    case 2: {
        if (m_slot >= m_blackDoomParam->field_0x18C) {
            m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 0;
            break;
        }
        if (m_slot == 0) {
            offset = m_blackDoomParam->m_charInfo->m_position -
                     m_blackDoomParam->m_alterEgos[m_slot].field_0x8;
        } else {
            offset = m_blackDoomParam->m_alterEgos[m_slot - 1].field_0x8 -
                     m_blackDoomParam->m_alterEgos[m_slot].field_0x8;
        }
        if (offset.Length() < m_blackDoomParam->m_params.field_0x74) {
            break;
        }
        m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 3;
        if (RpClumpGetWorld(m_clump) == 0) {
            RpWorld *world = LandManager::Instance()->GetWorld(WORLD_GL);
            SetClumpWorld(world, m_clump);
        }
        stMtnRequestSingleMotion(field_0x1C, m_blackDoomParam->field_0x44 + 7);
        m_fade = 0.0f;
    }
    case 3:
        m_fade +=
            arg * m_blackDoomParam->m_params.field_0x70 / m_blackDoomParam->m_params.field_0x6C;
        if (m_fade > m_blackDoomParam->m_params.field_0x70) {
            m_fade = m_blackDoomParam->m_params.field_0x70;
            m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 4;
            m_blackDoomParam->field_0x188++;
        }
        if (m_materialParam != 0) {
            m_materialParam->SetAlpha(m_fade);
        }
    case 4: {
        if (m_slot == 0) {
            offset = m_blackDoomParam->m_charInfo->m_position -
                     m_blackDoomParam->m_alterEgos[m_slot].field_0x8;
            m_blackDoomParam->m_alterEgos[m_slot].field_0x8 =
                m_blackDoomParam->m_charInfo->m_position -
                offset.Normalized() * m_blackDoomParam->m_params.field_0x74;
        } else {
            offset = m_blackDoomParam->m_alterEgos[m_slot - 1].field_0x8 -
                     m_blackDoomParam->m_alterEgos[m_slot].field_0x8;
            m_blackDoomParam->m_alterEgos[m_slot].field_0x8 =
                m_blackDoomParam->m_alterEgos[m_slot - 1].field_0x8 -
                offset.Normalized() * m_blackDoomParam->m_params.field_0x74;
        }
        fn_802BF7E8(arg);
        fn_802BF6E4(arg);
        break;
    }
    case 5: {
        if (!IsMotionPlaying(field_0x1C, m_blackDoomParam->field_0x44 + 1)) {
            stMtnPrepareBlendWithTarget(field_0x1C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestSingleMotion(field_0x1C, m_blackDoomParam->field_0x44 + 1);
            stMtnRequestBlendFrame(field_0x1C, 0, 10.0f);
            boost::shared_ptr<EffectElement> effect;
            for (int i = 0; i < 2; i++) {
                field_0x64[i] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                        m_blackDoomParam->field_0x6C),
                    6);
                effect = field_0x64[i].lock();
                if (effect) {
                    effect->SetTranslationSource(&field_0x28[i]);
                    effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
                }
            }
            field_0x24 = 0;
            m_remaining = 2;
            //! @bug As in BlackDoomModeCtrlUnit_ATK_DISK, fn_8040EE90() can round to 1.0f, giving
            //! hand 2, past the two hands; builds without SHADOW_MATCHING keep the last hand.
            m_point = static_cast<int>(2.0f * fn_8040EE90());
#ifndef SHADOW_MATCHING
            if (m_point > 1) {
                m_point = 1;
            }
#endif
        }
        AudioManager::Instance()->Play(0x8031, &m_blackDoomParam->m_alterEgos[m_slot].field_0x8,
                                       this, SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
        fn_802BF5F0();
        if (field_0x24) {
            Vector3 velocity(m_blackDoomParam->field_0x124 - field_0x28[m_point]);
            velocity.y = 0.0f;
            velocity = velocity.Normalized() * m_blackDoomParam->m_params.field_0x48;
            m_blackDoomParam->AddCtrlUnit(
                new BlackDoomCtrlUnit_Disk(m_blackDoomParam, &field_0x28[m_point], &velocity));
            m_remaining--;
            field_0x24 = 0;
            m_point = m_point == 0 ? 1 : 0;
            if (m_remaining != 0) {
                MotionRange range;
                stMtnGetRange(field_0x1C, 0, &range);
                float blend = m_blackDoomParam->m_params.field_0x40;
                if (blend > m_blackDoomParam->m_params.field_0x44) {
                    blend = m_blackDoomParam->m_params.field_0x44;
                }
                float start = range.currentFrame - m_blackDoomParam->m_params.field_0x40;
                stMtnPrepareBlendWithTarget(field_0x1C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
                stMtnRequestBlendFrame(field_0x1C, 0, blend);
                stMtnRequestSingleMotion(field_0x1C, m_blackDoomParam->field_0x44 + 1);
                if (start > 0.0f) {
                    stMtnRequestCurrentFrame(field_0x1C, 0, start);
                }
            }
        }
        fn_802BF7E8(arg);
        fn_802BF6E4(arg);
        if (stMtnControlWorkFlag(field_0x1C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            boost::shared_ptr<EffectElement> effect;
            for (int i = 0; i < 2; i++) {
                effect = field_0x64[i].lock();
                if (effect) {
                    effect->RequestStop();
                    effect.reset();
                }
            }
            m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 8;
        }
        break;
    }
    case 6: {
        if (!IsMotionPlaying(field_0x1C, m_blackDoomParam->field_0x44 + 3)) {
            stMtnPrepareBlendWithTarget(field_0x1C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestSingleMotion(field_0x1C, m_blackDoomParam->field_0x44 + 3);
            stMtnRequestBlendFrame(field_0x1C, 0, 10.0f);
            field_0x24 = 0;
            m_remaining = 5;
            //! @bug As in BlackDoomModeCtrlUnit_ATK_METEOR, a result of 1.0f gives point 5, past
            //! the five points; builds without SHADOW_MATCHING keep the last point.
            m_point = static_cast<int>(5.0f * fn_8040EE90());
#ifndef SHADOW_MATCHING
            if (m_point > 4) {
                m_point = 4;
            }
#endif
            m_dropping = false;
            m_charging = false;
            m_time = 0.0f;
        }
        m_time -= arg;
        fn_802BF494();
        if (m_charging) {
            AudioManager::Instance()->Play(0x8031, &m_blackDoomParam->m_alterEgos[m_slot].field_0x8,
                                           this, SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
        }
        if (!m_dropping) {
            UnkMotionEventPayload_802A5A20 *event = field_0x24;
            if (event) {
                if (event->field_0x0 == 1) {
                    /* The event's point index is used unchecked: the motion data must give 0
                     * to 4. */
                    int point = event->field_0x4;
                    boost::shared_ptr<EffectElement> effect;
                    field_0x64[point] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                        boost::shared_ptr<EffectLaunchInfo>(m_blackDoomParam->field_0x6C), 6);
                    effect = field_0x64[point].lock();
                    if (effect) {
                        effect->SetTranslationSource(&field_0x28[point]);
                        effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
                    }
                    m_charging = true;
                } else if (event->field_0x0 == 2) {
                    m_dropping = true;
                }
                field_0x24 = 0;
            }
        }
        if (m_dropping && m_time < 0.0f) {
            if (m_remaining == 0) {
                boost::shared_ptr<EffectElement> effect;
                for (int i = 0; i < 5; i++) {
                    effect = field_0x64[i].lock();
                    if (effect) {
                        effect->RequestStop();
                        effect.reset();
                    }
                }
                m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 8;
                break;
            }
            Vector3 velocity(m_blackDoomParam->field_0x124 - field_0x28[m_point]);
            velocity = velocity.Normalized() * m_blackDoomParam->m_params.field_0x54;
            m_blackDoomParam->AddCtrlUnit(
                new BlackDoomCtrlUnit_Meteor(m_blackDoomParam, &field_0x28[m_point], &velocity));
            m_remaining--;
            //! @bug As above, a result of 1.0f gives point 5.
            m_point = static_cast<int>(5.0f * fn_8040EE90());
#ifndef SHADOW_MATCHING
            if (m_point > 4) {
                m_point = 4;
            }
#endif
            m_time = m_blackDoomParam->m_params.field_0x50;
        }
        fn_802BF7E8(arg);
        fn_802BF6E4(arg);
        break;
    }
    case 7: {
        if (!IsMotionPlaying(field_0x1C, m_blackDoomParam->field_0x44 + 2)) {
            stMtnPrepareBlendWithTarget(field_0x1C, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestSingleMotion(field_0x1C, m_blackDoomParam->field_0x44 + 2);
            stMtnRequestBlendFrame(field_0x1C, 0, 10.0f);
            field_0x64[0] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<Effect::System::EffectLaunchInfo>(m_blackDoomParam->field_0x6C),
                30);
            boost::shared_ptr<EffectElement> effect = field_0x64[0].lock();
            if (effect) {
                Vector3 position(m_blackDoomParam->m_alterEgos[m_slot].field_0x8);
                position.y = 5.0f + (100.0f + m_blackDoomParam->field_0xF0.y);
                effect->SetBasePosition(position);
                effect->SetTimeScaleSource(&g_gameState.frameTime.characterTimeScale);
            }
            AudioManager::Instance()->Play(0x8037, &m_blackDoomParam->m_alterEgos[m_slot].field_0x8,
                                           0, SE_OPTION_POSITION);
            field_0x24 = 0;
        }
        if (field_0x24) {
            Vector3 position(m_blackDoomParam->m_alterEgos[m_slot].field_0x8);
            position.y = m_blackDoomParam->field_0xF0.y - 35.0f;
            Vector3 velocity(m_blackDoomParam->field_0x124 - position);
            velocity.y = 0.0f;
            velocity = velocity.Normalized() * m_blackDoomParam->m_params.field_0x58;
            m_blackDoomParam->AddCtrlUnit(
                new BlackDoomCtrlUnit_Boomerang(m_blackDoomParam, &position, &velocity));
            boost::shared_ptr<EffectElement> effect = field_0x64[0].lock();
            if (effect) {
                effect->RequestStop();
                effect.reset();
            }
            field_0x24 = 0;
        }
        fn_802BF7E8(arg);
        fn_802BF6E4(arg);
        if (stMtnControlWorkFlag(field_0x1C, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 8;
        }
        break;
    }
    case 8:
        m_fade -=
            arg * m_blackDoomParam->m_params.field_0x70 / m_blackDoomParam->m_params.field_0x6C;
        if (m_fade < 0.0f) {
            m_fade = 0.0f;
            RpWorld *world = RpClumpGetWorld(m_clump);
            if (world != 0) {
                RpWorldRemoveClump(world, m_clump);
            }
            m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 9;
        }
        if (m_materialParam != 0) {
            m_materialParam->SetAlpha(m_fade);
        }
        break;
    case 9:
        if (m_slot == 0 || m_blackDoomParam->m_alterEgos[m_slot - 1].field_0x0 == 0) {
            m_blackDoomParam->m_alterEgos[m_slot].field_0x0 = 0;
            m_blackDoomParam->field_0x188--;
        }
        break;
    }
    return false;
}

void BlackDoomCtrlUnit_AlterEgo::fn_802BF7E8(float arg) {
    Vector3 offset(m_blackDoomParam->field_0x124 - m_blackDoomParam->m_alterEgos[m_slot].field_0x8);
    float turn =
        std::atan2(-offset.x, -offset.z) - m_blackDoomParam->m_alterEgos[m_slot].field_0x14;
    while (fn_8000A980(turn) > lbl_805FAD38) {
        turn += turn > 0.0f ? -2.0f * lbl_805FAD38 : 2.0f * lbl_805FAD38;
    }
    float speed = DegreesToRadians(m_blackDoomParam->m_params.field_0x10);
    float step = speed;
    if (fn_8000A980(turn) < speed * arg) {
        m_blackDoomParam->m_alterEgos[m_slot].field_0x14 += turn;
    } else {
        if (turn < 0.0f) {
            step = -speed;
        }
        m_blackDoomParam->m_alterEgos[m_slot].field_0x14 += step * arg;
    }
}

void BlackDoomCtrlUnit_AlterEgo::fn_802BF6E4(float) {
    Vector3 position;
    position.x = m_blackDoomParam->m_alterEgos[m_slot].field_0x8.x;
    position.y = m_blackDoomParam->m_alterEgos[m_slot].field_0x8.y;
    position.z = m_blackDoomParam->m_alterEgos[m_slot].field_0x8.z;
    Vector3 rotation;
    rotation.x = 0.0f;
    rotation.y = m_blackDoomParam->m_alterEgos[m_slot].field_0x14;
    rotation.z = 0.0f;
    stMtnSetPositionAndRotation(field_0x1C, &position, &rotation, 0);
    stMtnRequestFrameSpeed(field_0x1C, 0, g_gameState.frameTime.characterTimeScale);
    stMtnRequestBlendSpeed(field_0x1C, 0, g_gameState.frameTime.characterTimeScale);
    stMtnUpdatePlayWork(field_0x1C);
    if (m_motionBinding != NULL) {
        m_motionBinding->Update();
    }

    _stMtnPlayWork *control = field_0x1C;
    u16 eventId;
    void *payload;
    while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
        switch (eventId) {
        case 0x5001:
            break;
        case 0x5000:
            field_0x24 = static_cast<UnkMotionEventPayload_802A5A20 *>(payload);
            break;
        }
        /* A null control continues with the same player's next event. */
        control = NULL;
    }
}

void BlackDoomCtrlUnit_AlterEgo::fn_802BF5F0() {
    Matrix34 matrix(lbl_805E0720);
    matrix.Translate(m_blackDoomParam->m_alterEgos[m_slot].field_0x8);
    matrix.RotateY(m_blackDoomParam->m_alterEgos[m_slot].field_0x14);
    Vector3 offsets[2] = {
        Vector3(30.0f, 20.0f, 0.0f),
        Vector3(-30.0f, 20.0f, 0.0f),
    };
    for (int i = 0; i < 2; i++) {
        field_0x28[i] = matrix * offsets[i];
    }
}

void BlackDoomCtrlUnit_AlterEgo::fn_802BF494() {
    Matrix34 matrix(lbl_805E0720);
    matrix.Translate(m_blackDoomParam->m_alterEgos[m_slot].field_0x8);
    matrix.RotateY(m_blackDoomParam->m_alterEgos[m_slot].field_0x14);
    Vector3 offsets[5] = {
        Vector3(-25.0f, 10.0f, 0.0f), Vector3(-30.0f, 45.0f, 0.0f), Vector3(0.0f, 60.0f, 0.0f),
        Vector3(30.0f, 45.0f, 0.0f),  Vector3(25.0f, 10.0f, 0.0f),
    };
    for (int i = 0; i < 5; i++) {
        field_0x28[i] = matrix * offsets[i];
    }
}

/* Returns the record number at column and row of the select menu's grid (s_routeStages), or -1 when
 * either is out of range. With cleared set, it returns -1 unless one of the record's three parts
 * has field_0x0 set (behaviour from its body; name inferred). The value -1 in the table is not
 * checked before indexing the records with it. */
int fn_802BF3C0(int column, int row, bool cleared) {
    if (column < 0 || column >= 6) {
        return -1;
    }
    if (row < 0 || row >= 5) {
        return -1;
    }
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (!cleared) {
        return s_routeStages[column][row];
    }
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_routeStages[column][row]]
                .field_0x4[i]
                .field_0x0 != 0) {
            return s_routeStages[column][row];
        }
    }
    return -1;
}

/* Like fn_802BF3C0 for s_routeBosses (behaviour from its body; name inferred). */
int fn_802BF2EC(int column, int row, bool cleared) {
    if (column < 0 || column >= 6) {
        return -1;
    }
    if (row < 0 || row >= 5) {
        return -1;
    }
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (!cleared) {
        return s_routeBosses[column][row];
    }
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_routeBosses[column][row]]
                .field_0x4[i]
                .field_0x0 != 0) {
            return s_routeBosses[column][row];
        }
    }
    return -1;
}

/* Returns the record number of final stage index, or -1 when index is out of range. With cleared
 * set, it returns -1 unless one of the record's three parts has field_0x0 set (behaviour from
 * its body; name inferred). The range check accepts 10, one past the table (original code). */
int fn_802BF244(int index, bool cleared) {
    if (index < 0 || index > 10) {
        return -1;
    }
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (!cleared) {
        return s_finalStages[index];
    }
    for (int i = 0; i < 3; i++) {
        if (save->field_0x0.field_0x30.field_0x78[s_finalStages[index]].field_0x4[i].field_0x0 !=
            0) {
            return s_finalStages[index];
        }
    }
    return -1;
}
