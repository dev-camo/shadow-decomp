/* EnemyDispCommon, the display component shared by the enemies (class name from RTTI); original
 * filename unknown. */
#include "Game/Enemy/EnemyDispCommon.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectKage.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Enemy/EnemyMoveFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/GameInfo/GiHPGaugeEnemy.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/NearZero.h"
#include "Game/Math/Random.h"
#include "Game/Enemy/EnemyMotion.h"
#include "Game/Mission/EnemyMissionQuery.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

/* MWCC emits this file's functions in reverse order of definition (deferred inlining), so they
 * are defined here from the last address to the first. */
EnemyDispCommon::EnemyDispCommon() {
    m_shakeTimer = 0.0f;
    m_modelHidden = true;
    m_rootMotionEnabled = true;
    m_showMissionTarget = true;
    m_rootMotionScale = 1.0f;
    m_shadowWidth = 10.0f;
    // The original stores 10.0f then 1.0f in m_shadowRatio (USA 0x801A1D38 and 0x801A1D3C).
    // SetupDisplay sets both shadow floats again before they are used.
    m_shadowRatio = 10.0f;
    m_shadowRatio = 1.0f;
}

EnemyDispCommon::~EnemyDispCommon() {}

void EnemyDispCommon::SetDisplayPose(const Vector3 &position, Angle3 rotation) {
    if (m_render) {
        m_render->SetPose(position, rotation);
        m_render->UpdateMotion(1.0f);
        m_render->UpdateModel();
    }
}

/* Start with the model hidden. Add a marker for GUN if the Dark mission counts enemies,
 * or for Black Arms if the Hero mission counts enemies. */
void EnemyDispCommon::SetupDisplay() {
    // The original gets the resource manager and does not use it (USA 0x801A1720).
    ResourceManager::Instance();
    CreateRender();
    if (m_render) {
        m_render->SetPose(m_enemy->GetPosition(), m_enemy->GetRotation());
        m_render->UpdateMotion(0.0f);
        m_render->Hide();
        m_render->SetAlpha(m_enemy->GetAlpha());
        m_render->SetMotionEventCallback(boost::function1<void, EnemyMotionEventArg &>(
            boost::bind(&EnemyDispCommon::OnMotionEvent, this, _1)));
    }
    m_hpGauge = GiHPGaugeEnemy::Create();
    if (m_hpGauge) {
        m_hpGauge->SetEnabled(false);
    }
    if (m_enemy->m_parameter->GetGroup() == ENEMY_GROUP_GUN) {
        if (GetEnemyMissionMask() & (1 << Mission::Type::Dark)) {
            m_missionTarget =
                GiMissionTarget::Create(Mission::Type::Dark, GiMissionTarget::ORIENTATION_UPRIGHT);
        }
    } else if (m_enemy->m_parameter->GetGroup() == ENEMY_GROUP_BK) {
        if (GetEnemyMissionMask() & (1 << Mission::Type::Hero)) {
            m_missionTarget =
                GiMissionTarget::Create(Mission::Type::Hero, GiMissionTarget::ORIENTATION_UPRIGHT);
        }
    }
    if (m_missionTarget) {
        // The original disables the gauge again and assumes it exists if the marker does.
        m_hpGauge->SetEnabled(false);
    }
    UpdateHpGauge();
    m_shadowWidth = m_enemy->m_parameter->GetDimensions()->shadowWidth;
    m_shadowRatio = m_enemy->m_parameter->GetDimensions()->shadowLength;
    if (!IsNearZero(m_shadowRatio)) {
        m_shadowRatio /= m_shadowWidth;
    }
}

/* Queues a shadow under the center node, or under the enemy's position if the node is
 * missing. The shadow follows the enemy's yaw. */
void EnemyDispCommon::QueueShadow() {
    if (m_enemy->m_status->IsHidden()) {
        return;
    }
    if (m_enemy->m_movement->IsOverDeadlyGround()) {
        return;
    }
    Vector3 position;
    EnemyMotion *motion = m_enemy->m_display->GetMotion();
    Matrix34 *frame;
    if (motion && (frame = motion->GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId())) != 0) {
        GetTranslation(&position, frame);
    } else {
        position = m_enemy->GetPosition();
    }
    AddShadow(Vector3(position.x, m_enemy->m_movement->GetGroundHeight(), position.z),
              *m_enemy->m_movement->GetGroundNormal(),
              RotateY(Vector3(0.0f, 0.0f, -1.0f), m_enemy->GetRotation().y), m_shadowRatio,
              m_shadowWidth);
}

/* Put the HP gauge half the enemy's height above the center node. If the node is missing,
 * use the enemy's position instead. The mission target marker sits 5 units above the gauge.
 * Hide both when the enemy is hidden. */
void EnemyDispCommon::UpdateHpGauge() {
    if (m_hpGauge) {
        if (!m_enemy->m_status->IsHidden()) {
            float value = 0.0f;
            float maximum = m_enemy->m_status->GetFullHp();
            if (!IsNearZero(maximum)) {
                value = m_enemy->m_status->GetHp() / maximum;
                m_hpGauge->SetWidth(maximum);
            }
            m_hpGauge->SetValue(value);

            Matrix34 *frame = GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
            Vector3 position(m_enemy->GetPosition());
            if (frame) {
                GetTranslation(&position, frame);
                position.y += 0.5f * m_enemy->m_parameter->GetDimensions()->height;
            }
            m_hpGauge->SetPosition(position);
            if (!m_hpGauge->IsEnabled()) {
                m_hpGauge->SetEnabled(true);
            }

            if (m_missionTarget) {
                if (m_showMissionTarget) {
                    const Vector3 &markerPosition = position + Vector3(0.0f, 5.0f, 0.0f);
                    m_missionTarget->SetPosition(markerPosition);
                    if (!m_missionTarget->IsVisible()) {
                        m_missionTarget->SetVisible(true);
                    }
                } else if (m_missionTarget->IsVisible()) {
                    m_missionTarget->SetVisible(false);
                }
            }
        } else {
            if (m_hpGauge->IsEnabled()) {
                m_hpGauge->SetEnabled(false);
            }
            if (m_missionTarget && m_missionTarget->IsVisible()) {
                m_missionTarget->SetVisible(false);
            }
        }
    }
}

void EnemyDispCommon::UpdateMotion(float dt) {
    if (m_render) {
        m_render->SetPose(m_enemy->GetPosition(), m_enemy->GetRotation());
        m_render->UpdateMotion(dt);
    }
}

/* Apply the shake to the model after movement, leaving the enemy's position unchanged. */
void EnemyDispCommon::UpdateDisplay(float dt) {
    if (m_render) {
        Vector3 position(m_enemy->GetPosition());
        if (m_enemy->m_status->GetCurrentMotion() != m_enemy->m_parameter->GetDamageMotion() &&
            m_enemy->m_status->GetCurrentMotion() != m_enemy->m_parameter->GetDeadMotion()) {
            if (m_enemy->m_status->IsDamaged() && !m_enemy->m_status->WasDamaged()) {
                m_shakeTimer = 0.5f;
            }
            if ((m_shakeTimer -= dt) > 0.0f) {
                position.x += RandomRange(-1.5f, 1.5f);
                position.z += RandomRange(-1.5f, 1.5f);
            }
        } else {
            m_shakeTimer = 0.0f;
        }
        m_render->SetAlpha(m_enemy->GetAlpha());

        // Change rpATOMICRENDER only when the model switches between hidden and visible.
        bool hidden = false;
        if (m_enemy->m_status->IsHidden()) {
            hidden = true;
        } else if (m_enemy->m_status->IsDead() && m_enemy->GetKind() != ENEMY_GUN_SOLDIER &&
                   (g_gameState.clock.stageFrameCount & 1)) {
            hidden = true;
        }
        if (hidden) {
            if (!m_modelHidden) {
                m_modelHidden = true;
                m_render->Hide();
            }
        } else if (m_modelHidden) {
            m_modelHidden = false;
            m_render->Show();
        }

        m_render->SetPosition(position);
        m_render->SetRotation(m_enemy->GetRotation());
        const Matrix34 *transform = GetExtraTransform();
        if (transform) {
            m_render->UpdateModel(transform);
        } else {
            m_render->UpdateModel();
        }
        UpdateHpGauge();
        QueueShadow();
    }
    m_rootMotionScale = 1.0f;
}

EnemyMotion *EnemyDispCommon::GetMotion() {
    return m_render->GetMotion();
}

EnemyModel *EnemyDispCommon::GetModel() {
    return m_render->GetModel();
}

Matrix34 *EnemyDispCommon::GetNodeMatrix(unsigned int nodeId) {
    if (m_render) {
        return m_render->GetNodeMatrix(nodeId);
    }
    return 0;
}

/* Both vector queries call Vector3::operator= before copying the result. Initializing
 * the local directly would call the copy constructor twice. */
Vector3 EnemyDispCommon::GetRootMotionDelta() {
    if (m_rootMotionEnabled && m_render) {
        Vector3 result;
        result = m_render->GetMovement() * m_rootMotionScale;
        return result;
    }
    return g_zeroVector;
}

void EnemyDispCommon::SetRootMotionScale(float scale) {
    m_rootMotionScale = scale;
}

float EnemyDispCommon::GetRootMotionScale() {
    return m_rootMotionScale;
}

Vector3 EnemyDispCommon::GetModelPosition() {
    if (m_render) {
        Vector3 result;
        result = m_render->GetPosition();
        return result;
    }
    return g_zeroVector;
}

void EnemyDispCommon::SetRootMotionEnabled(bool enabled) {
    m_rootMotionEnabled = enabled;
    if (m_render) {
        m_render->GetMotion()->SetRootMotionDisabled(!enabled);
    }
}

/* SetupDisplay installs this callback. The display events pass their payload directly
 * to the enemy's handler. Other motion events are up to the overrides. */
void EnemyDispCommon::OnMotionEvent(EnemyMotionEventArg &event) {
    if ((event.eventId == MOTION_EVENT_DISPLAY_FRAME ||
         event.eventId == MOTION_EVENT_DISPLAY_WINDOW) &&
        event.payload) {
        OnDisplayEvent(static_cast<EnemyDisplayEvent *>(event.payload));
    }
}

bool EnemyDispCommon::OnDisplayEvent(EnemyDisplayEvent *) {
    return false;
}

/* The group selects the effect and a pair of sounds. GUN soldiers have their own
 * effect and sounds. The launcher takes the two angles from GetAngleXY and a
 * zero z as a direction. */
void EnemyDispCommon::PlayDamageEffect(const Vector3 &position, const Vector3 &direction) {
    Vector3 angles(0.0f, 0.0f, 0.0f);
    GetAngleXY(direction, &angles.x, &angles.y);
    switch (m_enemy->m_parameter->GetGroup()) {
    case ENEMY_GROUP_GUN:
        if (m_enemy->GetKind() == ENEMY_GUN_SOLDIER) {
            if (static_cast<int>(2.0f * RandomFloat()) != 0) {
                AudioManager::Instance()->Play(SE_EN000_GUNDAMAGE1, &m_enemy->GetPosition(), 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(SE_EN001_GUNDAMAGE2, &m_enemy->GetPosition(), 0,
                                               SE_OPTION_POSITION);
            }
            LaunchEnemyEffectAtDirection(position, &angles, COMMON_EFFECT_HIT_C);
        } else {
            if (static_cast<int>(2.0f * RandomFloat()) != 0) {
                AudioManager::Instance()->Play(SE_EN002_MECHDAMAGE1, &m_enemy->GetPosition(), 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(SE_EN003_MECHDAMAGE2, &m_enemy->GetPosition(), 0,
                                               SE_OPTION_POSITION);
            }
            LaunchEnemyEffectAtDirection(position, &angles, COMMON_EFFECT_HIT_B);
        }
        break;
    case ENEMY_GROUP_BK:
        if (static_cast<int>(2.0f * RandomFloat()) != 0) {
            AudioManager::Instance()->Play(SE_EN004_BKDAMAGE1, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(SE_EN005_BKDAMAGE2, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
        }
        LaunchEnemyEffectAtDirection(position, &angles, COMMON_EFFECT_HIT_A);
        break;
    case ENEMY_GROUP_EGG:
        if (static_cast<int>(2.0f * RandomFloat()) != 0) {
            AudioManager::Instance()->Play(SE_EN002_MECHDAMAGE1, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(SE_EN003_MECHDAMAGE2, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
        }
        LaunchEnemyEffectAtDirection(position, &angles, COMMON_EFFECT_HIT_B);
        break;
    }
}

/* The enemy group selects the effect at the center node and the sound at the enemy's
 * position. GUN soldiers skip both, and Bigfoot uses its own sound. */
void EnemyDispCommon::PlayDeathEffect() {
    Matrix34 *frame = GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
    if (frame) {
        switch (m_enemy->m_parameter->GetGroup()) {
        case ENEMY_GROUP_GUN:
            if (m_enemy->GetKind() != ENEMY_GUN_SOLDIER) {
                LaunchEnemyEffectAtMatrix(frame, COMMON_EFFECT_ROBO_DEAD);
                if (m_enemy->GetKind() == ENEMY_GUN_BIGFOOT) {
                    AudioManager::Instance()->Play(SE_EN008_HUGEMECHEXPL, &m_enemy->GetPosition(),
                                                   0, SE_OPTION_POSITION);
                } else {
                    AudioManager::Instance()->Play(SE_EN007_MECHEXPLOSION, &m_enemy->GetPosition(),
                                                   0, SE_OPTION_POSITION);
                }
            }
            break;
        case ENEMY_GROUP_BK:
            AudioManager::Instance()->Play(SE_EN009_BKEXPLOSION, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
            LaunchEnemyEffectAtMatrix(frame, COMMON_EFFECT_BK_DEAD);
            break;
        case ENEMY_GROUP_EGG:
            AudioManager::Instance()->Play(SE_EN007_MECHEXPLOSION, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
            LaunchEnemyEffectAtMatrix(frame, COMMON_EFFECT_ROBO_DEAD);
            break;
        }
    }
}

/* Use the same effect as PlayWarpEffect without the warp sound. */
void EnemyDispCommon::PlayAppearEffect() {
    Matrix34 *frame = GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
    if (frame) {
        LaunchEnemyEffectAtMatrix(frame, COMMON_EFFECT_ENE_GEN);
    }
}

/* Skip both COMMON_EFFECT_ENE_GEN and its sound if the center node is missing. */
void EnemyDispCommon::PlayWarpEffect() {
    Matrix34 *frame = GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
    if (frame) {
        LaunchEnemyEffectAtMatrix(frame, COMMON_EFFECT_ENE_GEN);
        m_enemy->PlaySound(SE_SY21_WARPOUT);
    }
}
