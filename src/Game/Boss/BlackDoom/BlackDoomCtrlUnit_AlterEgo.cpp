/* BlackDoomCtrlUnit_AlterEgo (class name from RTTI). */
#include "Game/Boss/BlackDoom/BlackDoomCtrlUnit.h"
#include "Game/Boss/BlackDoom/BlackDoomVarParam.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/LandManager.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Random.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;

BlackDoomCtrlUnit_AlterEgo::BlackDoomCtrlUnit_AlterEgo(BlackDoomVarParam *param)
    : BossCtrlUnit(param), BlackDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    if (m_blackDoomParam->m_alterEgoCount >= m_blackDoomParam->kAlterEgoLimit) {
        m_slot = -1;
        return;
    }
    m_slot = m_blackDoomParam->m_alterEgoCount++;
    m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_IDLE;
    m_blackDoomParam->m_alterEgos[m_slot].field_0x4 = 0;
    m_blackDoomParam->m_alterEgos[m_slot].m_position = m_blackDoomParam->m_charInfo->m_position;
    m_blackDoomParam->m_alterEgos[m_slot].m_yaw = m_blackDoomParam->m_charInfo->m_rotation.y;

    RpClump *source = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
        RESOURCE_BOSS, m_blackDoomParam->m_paramTable->modelIndex));
    m_clump = 0;
    if (source) {
        m_clump = RpClumpClone(source);
    }
    m_playWork = 0;
    if (m_clump) {
        m_materialParam = new MaterialParam;
        if (m_materialParam) {
            m_materialParam->lightNum = 12;
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
        unsigned int boneId = ResourceManager::Instance()->GetBoneId(
            RESOURCE_BOSS, m_blackDoomParam->m_paramTable->boneIndex);
        m_playWork = stMtnCreatePlayWork(boneId, 1);
    }
    m_motionBinding = 0;
    if (m_playWork) {
        m_motionBinding = new MotionBinding(m_clump, m_playWork);
    }
}

BlackDoomCtrlUnit_AlterEgo::~BlackDoomCtrlUnit_AlterEgo() {
    boost::shared_ptr<EffectElement> effect;
    for (int i = 0; i < 5; i++) {
        effect = m_effects[i].lock();
        if (effect) {
            effect->RequestStop();
            effect.reset();
        }
    }
    if (m_motionBinding) {
        delete m_motionBinding;
        m_motionBinding = 0;
    }
    if (m_playWork) {
        stMtnDestroyPlayWork(m_playWork);
        m_playWork = 0;
    }
    if (m_materialParam) {
        delete m_materialParam;
        m_materialParam = 0;
    }
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

/* Runs the alter ego's state in its slot (behaviour from the body; the state numbers are the
 * original's, their names inferred):
 * STATE_IDLE waits until the previous alter ego leaves idle (slot 0 is started by the mode units);
 * STATE_SPAWN copies the boss's place (slot 0) or the previous alter ego's place;
 * STATE_WAIT_SPACING waits until the one ahead is m_params.alterEgoSpacing away, then enters the
 * world;
 * STATE_FADE_IN fades in, STATE_FOLLOW follows the one ahead at that distance;
 * STATE_ATK_DISK, STATE_ATK_METEOR and STATE_ATK_BOOMERANG run the three attacks;
 * STATE_FADE_OUT fades out and leaves the world, STATE_WAIT_PREV_IDLE waits until the previous
 * alter ego returns to STATE_IDLE. */
bool BlackDoomCtrlUnit_AlterEgo::Update(float arg) {
    if (m_slot < 0) {
        return true;
    }
    Vector3 offset;
    switch (m_blackDoomParam->m_alterEgos[m_slot].m_state) {
    case BlackDoomAlterEgoSlot::STATE_IDLE:
        if (m_slot != 0 && m_blackDoomParam->m_alterEgos[m_slot - 1].m_state !=
                               BlackDoomAlterEgoSlot::STATE_IDLE) {
            m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_SPAWN;
        }
        break;
    case BlackDoomAlterEgoSlot::STATE_SPAWN:
        if (m_slot == 0) {
            m_blackDoomParam->m_alterEgos[m_slot].m_position =
                m_blackDoomParam->m_charInfo->m_position;
            m_blackDoomParam->m_alterEgos[m_slot].m_yaw =
                m_blackDoomParam->m_charInfo->m_rotation.y;
        } else {
            m_blackDoomParam->m_alterEgos[m_slot].m_position =
                m_blackDoomParam->m_alterEgos[m_slot - 1].m_position;
            m_blackDoomParam->m_alterEgos[m_slot].m_yaw =
                m_blackDoomParam->m_alterEgos[m_slot - 1].m_yaw;
        }
        m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_WAIT_SPACING;
    case BlackDoomAlterEgoSlot::STATE_WAIT_SPACING: {
        if (m_slot >= m_blackDoomParam->m_targetAlterEgoCount) {
            m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_IDLE;
            break;
        }
        if (m_slot == 0) {
            offset = m_blackDoomParam->m_charInfo->m_position -
                     m_blackDoomParam->m_alterEgos[m_slot].m_position;
        } else {
            offset = m_blackDoomParam->m_alterEgos[m_slot - 1].m_position -
                     m_blackDoomParam->m_alterEgos[m_slot].m_position;
        }
        if (offset.Length() < m_blackDoomParam->m_params.alterEgoSpacing) {
            break;
        }
        m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_FADE_IN;
        if (!RpClumpGetWorld(m_clump)) {
            RpWorld *world = LandManager::Instance()->GetWorld(WORLD_GL);
            SetClumpWorld(world, m_clump);
        }
        stMtnRequestSingleMotion(m_playWork, m_blackDoomParam->m_motionIdBase +
                                                 BlackDoomMotion::BLACKDOOM_STAND);
        m_fade = 0.0f;
    }
    case BlackDoomAlterEgoSlot::STATE_FADE_IN:
        m_fade += arg * m_blackDoomParam->m_params.alterEgoMaxAlpha /
                  m_blackDoomParam->m_params.alterEgoFadeTime;
        if (m_fade > m_blackDoomParam->m_params.alterEgoMaxAlpha) {
            m_fade = m_blackDoomParam->m_params.alterEgoMaxAlpha;
            m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_FOLLOW;
            m_blackDoomParam->m_activeAlterEgoCount++;
        }
        if (m_materialParam) {
            m_materialParam->SetAlpha(m_fade);
        }
    case BlackDoomAlterEgoSlot::STATE_FOLLOW: {
        if (m_slot == 0) {
            offset = m_blackDoomParam->m_charInfo->m_position -
                     m_blackDoomParam->m_alterEgos[m_slot].m_position;
            m_blackDoomParam->m_alterEgos[m_slot].m_position =
                m_blackDoomParam->m_charInfo->m_position -
                offset.Normalized() * m_blackDoomParam->m_params.alterEgoSpacing;
        } else {
            offset = m_blackDoomParam->m_alterEgos[m_slot - 1].m_position -
                     m_blackDoomParam->m_alterEgos[m_slot].m_position;
            m_blackDoomParam->m_alterEgos[m_slot].m_position =
                m_blackDoomParam->m_alterEgos[m_slot - 1].m_position -
                offset.Normalized() * m_blackDoomParam->m_params.alterEgoSpacing;
        }
        TurnTowardTarget(arg);
        UpdateMotion(arg);
        break;
    }
    case BlackDoomAlterEgoSlot::STATE_ATK_DISK: {
        if (!IsMotionPlaying(m_playWork, m_blackDoomParam->m_motionIdBase +
                                             BlackDoomMotion::BLACKDOOM_ATTACKA)) {
            stMtnPrepareBlendWithTarget(m_playWork, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestSingleMotion(m_playWork, m_blackDoomParam->m_motionIdBase +
                                                     BlackDoomMotion::BLACKDOOM_ATTACKA);
            stMtnRequestBlendFrame(m_playWork, 0, 10.0f);
            boost::shared_ptr<EffectElement> effect;
            for (int i = 0; i < 2; i++) {
                m_effects[i] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                        m_blackDoomParam->m_effectLaunchInfo),
                    BLACK_DOOM_EFFECT_BLACK_HOLE);
                effect = m_effects[i].lock();
                if (effect) {
                    effect->SetTranslationSource(&m_points[i]);
                    effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
                }
            }
            m_motionAttribute = 0;
            m_remaining = 2;
            //! @bug As in BlackDoomModeCtrlUnit_ATK_DISK, RandomFloat() can round to 1.0f, giving
            //! hand 2, past the two hands; builds without SHADOW_MATCHING keep the last hand.
            m_point = static_cast<int>(2.0f * RandomFloat());
#ifndef SHADOW_MATCHING
            if (m_point > 1) {
                m_point = 1;
            }
#endif
        }
        AudioManager::Instance()->Play(SE_ZG049_BLACKHOLE_LP,
                                       &m_blackDoomParam->m_alterEgos[m_slot].m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
        UpdateDiskHands();
        if (m_motionAttribute) {
            Vector3 velocity(m_blackDoomParam->m_targetPosition - m_points[m_point]);
            velocity.y = 0.0f;
            velocity = velocity.Normalized() * m_blackDoomParam->m_params.diskSpeed;
            m_blackDoomParam->AddCtrlUnit(
                new BlackDoomCtrlUnit_Disk(m_blackDoomParam, &m_points[m_point], &velocity));
            m_remaining--;
            m_motionAttribute = 0;
            m_point = m_point == 0 ? 1 : 0;
            if (m_remaining != 0) {
                MotionRange range;
                stMtnGetRange(m_playWork, 0, &range);
                float blend = m_blackDoomParam->m_params.diskThrowRewindFrames;
                if (blend > m_blackDoomParam->m_params.diskThrowMaxBlendFrames) {
                    blend = m_blackDoomParam->m_params.diskThrowMaxBlendFrames;
                }
                float start = range.currentFrame - m_blackDoomParam->m_params.diskThrowRewindFrames;
                stMtnPrepareBlendWithTarget(m_playWork, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
                stMtnRequestBlendFrame(m_playWork, 0, blend);
                stMtnRequestSingleMotion(m_playWork, m_blackDoomParam->m_motionIdBase +
                                                         BlackDoomMotion::BLACKDOOM_ATTACKA);
                if (start > 0.0f) {
                    stMtnRequestCurrentFrame(m_playWork, 0, start);
                }
            }
        }
        TurnTowardTarget(arg);
        UpdateMotion(arg);
        if (stMtnControlWorkFlag(m_playWork, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            boost::shared_ptr<EffectElement> effect;
            for (int i = 0; i < 2; i++) {
                effect = m_effects[i].lock();
                if (effect) {
                    effect->RequestStop();
                    effect.reset();
                }
            }
            m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_FADE_OUT;
        }
        break;
    }
    case BlackDoomAlterEgoSlot::STATE_ATK_METEOR: {
        if (!IsMotionPlaying(m_playWork, m_blackDoomParam->m_motionIdBase +
                                             BlackDoomMotion::BLACKDOOM_ATTACKC)) {
            stMtnPrepareBlendWithTarget(m_playWork, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestSingleMotion(m_playWork, m_blackDoomParam->m_motionIdBase +
                                                     BlackDoomMotion::BLACKDOOM_ATTACKC);
            stMtnRequestBlendFrame(m_playWork, 0, 10.0f);
            m_motionAttribute = 0;
            m_remaining = 5;
            //! @bug As in BlackDoomModeCtrlUnit_ATK_METEOR, a result of 1.0f gives point 5, past
            //! the five points; builds without SHADOW_MATCHING keep the last point.
            m_point = static_cast<int>(5.0f * RandomFloat());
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
        UpdateMeteorPoints();
        if (m_charging) {
            AudioManager::Instance()->Play(SE_ZG049_BLACKHOLE_LP,
                                           &m_blackDoomParam->m_alterEgos[m_slot].m_position, this,
                                           SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
        }
        if (!m_dropping) {
            const EnemyMotionAttribute *event = m_motionAttribute;
            if (event) {
                if (event->kind == 1) {
                    /* The event's point index is used unchecked: the motion data must give 0
                     * to 4. */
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
                }
                m_motionAttribute = 0;
            }
        }
        if (m_dropping && m_time < 0.0f) {
            if (m_remaining == 0) {
                boost::shared_ptr<EffectElement> effect;
                for (int i = 0; i < 5; i++) {
                    effect = m_effects[i].lock();
                    if (effect) {
                        effect->RequestStop();
                        effect.reset();
                    }
                }
                m_blackDoomParam->m_alterEgos[m_slot].m_state =
                    BlackDoomAlterEgoSlot::STATE_FADE_OUT;
                break;
            }
            Vector3 velocity(m_blackDoomParam->m_targetPosition - m_points[m_point]);
            velocity = velocity.Normalized() * m_blackDoomParam->m_params.meteorSpeed;
            m_blackDoomParam->AddCtrlUnit(
                new BlackDoomCtrlUnit_Meteor(m_blackDoomParam, &m_points[m_point], &velocity));
            m_remaining--;
            //! @bug As above, a result of 1.0f gives point 5.
            m_point = static_cast<int>(5.0f * RandomFloat());
#ifndef SHADOW_MATCHING
            if (m_point > 4) {
                m_point = 4;
            }
#endif
            m_time = m_blackDoomParam->m_params.meteorDropInterval;
        }
        TurnTowardTarget(arg);
        UpdateMotion(arg);
        break;
    }
    case BlackDoomAlterEgoSlot::STATE_ATK_BOOMERANG: {
        if (!IsMotionPlaying(m_playWork, m_blackDoomParam->m_motionIdBase +
                                             BlackDoomMotion::BLACKDOOM_ATTACKB)) {
            stMtnPrepareBlendWithTarget(m_playWork, ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestSingleMotion(m_playWork, m_blackDoomParam->m_motionIdBase +
                                                     BlackDoomMotion::BLACKDOOM_ATTACKB);
            stMtnRequestBlendFrame(m_playWork, 0, 10.0f);
            m_effects[0] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<Effect::System::EffectLaunchInfo>(
                    m_blackDoomParam->m_effectLaunchInfo),
                BLACK_DOOM_EFFECT_AT_PRE_BOOMERANG);
            boost::shared_ptr<EffectElement> effect = m_effects[0].lock();
            if (effect) {
                Vector3 position(m_blackDoomParam->m_alterEgos[m_slot].m_position);
                position.y = 5.0f + (100.0f + m_blackDoomParam->m_homePosition.y);
                effect->SetBasePosition(position);
                effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
            }
            AudioManager::Instance()->Play(SE_ZG055_BOOMERANG1,
                                           &m_blackDoomParam->m_alterEgos[m_slot].m_position, 0,
                                           SE_OPTION_POSITION);
            m_motionAttribute = 0;
        }
        if (m_motionAttribute) {
            Vector3 position(m_blackDoomParam->m_alterEgos[m_slot].m_position);
            position.y = m_blackDoomParam->m_homePosition.y - 35.0f;
            Vector3 velocity(m_blackDoomParam->m_targetPosition - position);
            velocity.y = 0.0f;
            velocity = velocity.Normalized() * m_blackDoomParam->m_params.boomerangSpeed;
            m_blackDoomParam->AddCtrlUnit(
                new BlackDoomCtrlUnit_Boomerang(m_blackDoomParam, &position, &velocity));
            boost::shared_ptr<EffectElement> effect = m_effects[0].lock();
            if (effect) {
                effect->RequestStop();
                effect.reset();
            }
            m_motionAttribute = 0;
        }
        TurnTowardTarget(arg);
        UpdateMotion(arg);
        if (stMtnControlWorkFlag(m_playWork, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
            m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_FADE_OUT;
        }
        break;
    }
    case BlackDoomAlterEgoSlot::STATE_FADE_OUT:
        m_fade -= arg * m_blackDoomParam->m_params.alterEgoMaxAlpha /
                  m_blackDoomParam->m_params.alterEgoFadeTime;
        if (m_fade < 0.0f) {
            m_fade = 0.0f;
            RpWorld *world = RpClumpGetWorld(m_clump);
            if (world) {
                RpWorldRemoveClump(world, m_clump);
            }
            m_blackDoomParam->m_alterEgos[m_slot].m_state =
                BlackDoomAlterEgoSlot::STATE_WAIT_PREV_IDLE;
        }
        if (m_materialParam) {
            m_materialParam->SetAlpha(m_fade);
        }
        break;
    case BlackDoomAlterEgoSlot::STATE_WAIT_PREV_IDLE:
        if (m_slot == 0 || m_blackDoomParam->m_alterEgos[m_slot - 1].m_state ==
                               BlackDoomAlterEgoSlot::STATE_IDLE) {
            m_blackDoomParam->m_alterEgos[m_slot].m_state = BlackDoomAlterEgoSlot::STATE_IDLE;
            m_blackDoomParam->m_activeAlterEgoCount--;
        }
        break;
    }
    return false;
}

void BlackDoomCtrlUnit_AlterEgo::TurnTowardTarget(float arg) {
    Vector3 offset(m_blackDoomParam->m_targetPosition -
                   m_blackDoomParam->m_alterEgos[m_slot].m_position);
    float turn = std::atan2(-offset.x, -offset.z) - m_blackDoomParam->m_alterEgos[m_slot].m_yaw;
    while (std::fabs(turn) > g_pi) {
        turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }
    float speed = DegreesToRadians(m_blackDoomParam->m_params.turnSpeed);
    float step = speed;
    if (std::fabs(turn) < speed * arg) {
        m_blackDoomParam->m_alterEgos[m_slot].m_yaw += turn;
    } else {
        if (turn < 0.0f) {
            step = -speed;
        }
        m_blackDoomParam->m_alterEgos[m_slot].m_yaw += step * arg;
    }
}

void BlackDoomCtrlUnit_AlterEgo::UpdateMotion(float) {
    Vector3 position;
    position.x = m_blackDoomParam->m_alterEgos[m_slot].m_position.x;
    position.y = m_blackDoomParam->m_alterEgos[m_slot].m_position.y;
    position.z = m_blackDoomParam->m_alterEgos[m_slot].m_position.z;
    Vector3 rotation;
    rotation.x = 0.0f;
    rotation.y = m_blackDoomParam->m_alterEgos[m_slot].m_yaw;
    rotation.z = 0.0f;
    stMtnSetPositionAndRotation(m_playWork, &position, &rotation, 0);
    stMtnRequestFrameSpeed(m_playWork, 0, g_gameState.frameTime.character.scale);
    stMtnRequestBlendSpeed(m_playWork, 0, g_gameState.frameTime.character.scale);
    stMtnUpdatePlayWork(m_playWork);
    if (m_motionBinding) {
        m_motionBinding->Update();
    }

    _stMtnPlayWork *control = m_playWork;
    u16 eventId;
    void *payload;
    while (stMtnGetEvent(control, 0, &eventId, &payload, 0)) {
        switch (eventId) {
        case MOTION_EVENT_SOUND_FRAME:
            break;
        case MOTION_EVENT_ATTRIBUTE:
            m_motionAttribute = static_cast<const EnemyMotionAttribute *>(payload);
            break;
        }
        /* A null control continues with the same player's next event. */
        control = NULL;
    }
}

void BlackDoomCtrlUnit_AlterEgo::UpdateDiskHands() {
    Matrix34 matrix(g_identityMatrix);
    matrix.Translate(m_blackDoomParam->m_alterEgos[m_slot].m_position);
    matrix.RotateY(m_blackDoomParam->m_alterEgos[m_slot].m_yaw);
    Vector3 offsets[2] = {
        Vector3(30.0f, 20.0f, 0.0f),
        Vector3(-30.0f, 20.0f, 0.0f),
    };
    for (int i = 0; i < 2; i++) {
        m_points[i] = matrix.TransformPoint(offsets[i]);
    }
}

void BlackDoomCtrlUnit_AlterEgo::UpdateMeteorPoints() {
    Matrix34 matrix(g_identityMatrix);
    matrix.Translate(m_blackDoomParam->m_alterEgos[m_slot].m_position);
    matrix.RotateY(m_blackDoomParam->m_alterEgos[m_slot].m_yaw);
    Vector3 offsets[5] = {
        Vector3(-25.0f, 10.0f, 0.0f), Vector3(-30.0f, 45.0f, 0.0f), Vector3(0.0f, 60.0f, 0.0f),
        Vector3(30.0f, 45.0f, 0.0f),  Vector3(25.0f, 10.0f, 0.0f),
    };
    for (int i = 0; i < 5; i++) {
        m_points[i] = matrix.TransformPoint(offsets[i]);
    }
}
