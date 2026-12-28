/* EnemyDispCommon, the display component shared by the enemies (class name from RTTI); original
 * filename unknown. */
#include "Game/EnemyDispCommon.h"
#include "Game/EnemyEffect.h"
#include "Game/EffectElement.h"
#include "Game/EffectKage.h"
#include "Game/Enemy.h"
#include "Game/EnemyMotionEventArg.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyRender.h"
#include "Game/EnemyStatFunc.h"
#include "Game/GiHPGaugeEnemy.h"
#include "Game/GiMissionTarget.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/NearZero.h"
#include "Game/Random.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8020D1E8.h"
#include "Game/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

/* MWCC emits this file's functions in reverse order of definition (deferred inlining), so they
 * are defined here from the last address to the first. */
EnemyDispCommon::EnemyDispCommon() {
    field_0x1C = 0.0f;
    field_0x20 = true;
    field_0x21 = true;
    field_0x22 = true;
    field_0x3C = 1.0f;
    field_0x34 = 10.0f;
    // The original stores 10.0f in field_0x38 and then 1.0f (USA 0x801A1D38 and 0x801A1D3C);
    // fn_8019B3A0 sets both shadow floats again before they are used.
    field_0x38 = 10.0f;
    field_0x38 = 1.0f;
}

EnemyDispCommon::~EnemyDispCommon() {}

void EnemyDispCommon::fn_8019B404(const Vector3 &position, Angle3 rotation) {
    if (field_0x14) {
        field_0x14->SetPose(position, rotation);
        field_0x14->UpdateMotion(1.0f);
        field_0x14->UpdateModel();
    }
}

/* Builds the model (slot 0x64), places it hidden, installs fn_8019B408 as its motion event
 * callback and creates the HP gauge and, for GUN and Black Arms in missions that ask for them, the
 * mission target marker; then reads the shadow size and ratio from the parameters (behaviour from
 * the body). */
void EnemyDispCommon::fn_8019B3A0() {
    // The original gets the resource manager and does not use it (USA 0x801A1720).
    ResourceManager::Instance();
    fn_801919C0();
    if (field_0x14) {
        field_0x14->SetPose(m_enemy->GetPosition(), m_enemy->GetRotation());
        field_0x14->UpdateMotion(0.0f);
        field_0x14->Hide();
        field_0x14->SetAlpha(m_enemy->GetAlpha());
        field_0x14->SetMotionEventCallback(boost::function1<void, EnemyMotionEventArg &>(
            boost::bind(&EnemyDispCommon::fn_8019B408, this, _1)));
    }
    field_0x24 = fn_800BED6C();
    if (field_0x24) {
        field_0x24->SetEnabled(false);
    }
    if (m_enemy->m_parameter->GetGroup() == ENEMY_GROUP_GUN) {
        if (GetEnemyMissionMask() & (1 << Mission::Type::Dark)) {
            field_0x2C = GiMissionTarget::Create(Mission::Type::Dark, 0);
        }
    } else if (m_enemy->m_parameter->GetGroup() == ENEMY_GROUP_BK) {
        if (GetEnemyMissionMask() & (1 << Mission::Type::Hero)) {
            field_0x2C = GiMissionTarget::Create(Mission::Type::Hero, 0);
        }
    }
    if (field_0x2C) {
        field_0x24->SetEnabled(false);
    }
    fn_801A102C();
    field_0x34 = m_enemy->m_parameter->fn_8019B48C()[4];
    field_0x38 = m_enemy->m_parameter->fn_8019B48C()[5];
    if (!IsNearZero(field_0x38)) {
        field_0x38 /= field_0x34;
    }
}

/* Queues the enemy's shadow below the frame that parameter slot 0x3C names (or the enemy's
 * position) at the height that movement slot 0x28 returns, turned by the enemy's y rotation
 * (behaviour from the body and fn_80356544). */
void EnemyDispCommon::fn_801A128C() {
    if (m_enemy->m_status->fn_8017B728()) {
        return;
    }
    if (m_enemy->m_movement->fn_8019B440()) {
        return;
    }
    Vector3 position;
    Unk801A4430 *motion = m_enemy->m_display->fn_8017CC74();
    Matrix34 *frame;
    if (motion && (frame = motion->fn_801A46E4(m_enemy->m_parameter->fn_80192B58())) != 0) {
        GetTranslation(&position, frame);
    } else {
        position = m_enemy->GetPosition();
    }
    fn_80356544(Vector3(position.x, m_enemy->m_movement->fn_8019B458(), position.z),
                *m_enemy->m_movement->fn_8017CAC8(),
                RotateY(Vector3(0.0f, 0.0f, -1.0f), m_enemy->GetRotation().y), field_0x38,
                field_0x34);
}

/* Updates the HP gauge (value, width, position above the frame that parameter slot 0x3C names)
 * and the mission target marker 5 units above it, hiding both when status slot 0x40 is set
 * (behaviour from the body). */
void EnemyDispCommon::fn_801A102C() {
    if (field_0x24) {
        if (!m_enemy->m_status->fn_8017B728()) {
            float value = 0.0f;
            float maximum = m_enemy->m_status->GetFullHp();
            if (!IsNearZero(maximum)) {
                value = m_enemy->m_status->GetHp() / maximum;
                field_0x24->SetWidth(maximum);
            }
            field_0x24->SetValue(value);

            Matrix34 *frame = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
            Vector3 position(m_enemy->GetPosition());
            if (frame) {
                GetTranslation(&position, frame);
                position.y += 0.5f * m_enemy->m_parameter->fn_8019B48C()[1];
            }
            field_0x24->SetPosition(position);
            if (!field_0x24->IsEnabled()) {
                field_0x24->SetEnabled(true);
            }

            if (field_0x2C) {
                if (field_0x22) {
                    const Vector3 &markerPosition = position + Vector3(0.0f, 5.0f, 0.0f);
                    field_0x2C->SetPosition(markerPosition);
                    if (!field_0x2C->IsVisible()) {
                        field_0x2C->SetVisible(true);
                    }
                } else if (field_0x2C->IsVisible()) {
                    field_0x2C->SetVisible(false);
                }
            }
        } else {
            if (field_0x24->IsEnabled()) {
                field_0x24->SetEnabled(false);
            }
            if (field_0x2C && field_0x2C->IsVisible()) {
                field_0x2C->SetVisible(false);
            }
        }
    }
}

void EnemyDispCommon::fn_8019B3A4(float dt) {
    if (field_0x14) {
        field_0x14->SetPose(m_enemy->GetPosition(), m_enemy->GetRotation());
        field_0x14->UpdateMotion(dt);
    }
}

/* Moves the model to the enemy, shaking it for half a second after it is hit (behaviour inferred
 * from the status slots it reads), hides or shows it, then updates the HP gauge and the shadow.
 * The timer field_0x1C counts down by dt. */
void EnemyDispCommon::fn_8019B3A8(float dt) {
    if (field_0x14) {
        Vector3 offset(m_enemy->GetPosition());
        if (m_enemy->m_status->fn_8017B6F8() != m_enemy->m_parameter->fn_8019B4D0() &&
            m_enemy->m_status->fn_8017B6F8() != m_enemy->m_parameter->fn_80180C58()) {
            if (m_enemy->m_status->IsDamaged() && !m_enemy->m_status->WasDamaged()) {
                field_0x1C = 0.5f;
            }
            if ((field_0x1C -= dt) > 0.0f) {
                offset.x += RandomRange(-1.5f, 1.5f);
                offset.z += RandomRange(-1.5f, 1.5f);
            }
        } else {
            field_0x1C = 0.0f;
        }
        field_0x14->SetAlpha(m_enemy->GetAlpha());

        // Hide clears rpATOMICRENDER on the model's atomics and Show sets it
        // again; field_0x20 records that the model is hidden.
        bool hidden = false;
        if (m_enemy->m_status->fn_8017B728()) {
            hidden = true;
        } else if (m_enemy->m_status->IsDead() && m_enemy->GetKind() != ENEMY_GUN_SOLDIER &&
                   (g_gameState.clock.stageFrameCount & 1)) {
            hidden = true;
        }
        if (hidden) {
            if (!field_0x20) {
                field_0x20 = true;
                field_0x14->Hide();
            }
        } else if (field_0x20) {
            field_0x20 = false;
            field_0x14->Show();
        }

        field_0x14->SetPosition(offset);
        field_0x14->SetRotation(m_enemy->GetRotation());
        const Matrix34 *transform = fn_8019B3AC();
        if (transform) {
            field_0x14->UpdateModel(transform);
        } else {
            field_0x14->UpdateModel();
        }
        fn_801A102C();
        fn_801A128C();
    }
    field_0x3C = 1.0f;
}

Unk801A4430 *EnemyDispCommon::fn_8017CC74() {
    return field_0x14->GetMotion();
}

Unk801A35AC *EnemyDispCommon::fn_8019B3B4() {
    return field_0x14->GetModel();
}

Matrix34 *EnemyDispCommon::fn_8019448C(unsigned int frameId) {
    if (field_0x14) {
        return field_0x14->GetNodeMatrix(frameId);
    }
    return 0;
}

/* fn_8019B3BC and fn_8019B3DC assign the model's vector to a local (Vector3::operator=)
 * and return a copy of it, as the original does. */
Vector3 EnemyDispCommon::fn_8019B3BC() {
    if (field_0x21 && field_0x14) {
        Vector3 result;
        result = field_0x14->GetMovement() * field_0x3C;
        return result;
    }
    return g_zeroVector;
}

void EnemyDispCommon::fn_80188E0C(float value) {
    field_0x3C = value;
}

float EnemyDispCommon::fn_8019B3FC() {
    return field_0x3C;
}

Vector3 EnemyDispCommon::fn_8019B3DC() {
    if (field_0x14) {
        Vector3 result;
        result = field_0x14->GetPosition();
        return result;
    }
    return g_zeroVector;
}

void EnemyDispCommon::fn_8017F234(bool flag) {
    field_0x21 = flag;
    if (field_0x14) {
        field_0x14->GetMotion()->fn_801A44DC(!flag);
    }
}

/* The model's motion event callback (installed by fn_8019B3A0): events 0x5003 and 0xD004 with a
 * payload are passed on to slot 0x44 (behaviour from the body). */
void EnemyDispCommon::fn_8019B408(EnemyMotionEventArg &event) {
    if ((event.field_0x0 == 0x5003 || event.field_0x0 == 0xD004) && event.field_0x4 != 0) {
        fn_8019B40C(static_cast<UnkEnemyDispEvent_8019B40C *>(event.field_0x4));
    }
}

bool EnemyDispCommon::fn_8019B40C(UnkEnemyDispEvent_8019B40C *) {
    return false;
}

/* The enemy kind selects an effect and a pair of sounds to choose from at random. The effect
 * launcher treats the two angles from GetAngleXY and a zero z as a direction. */
void EnemyDispCommon::fn_8019B414(const Vector3 &position, const Vector3 &direction) {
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
            LaunchEnemyEffectAtDirection(position, &angles, 0x225);
        } else {
            if (static_cast<int>(2.0f * RandomFloat()) != 0) {
                AudioManager::Instance()->Play(SE_EN002_MECHDAMAGE1, &m_enemy->GetPosition(), 0,
                                               SE_OPTION_POSITION);
            } else {
                AudioManager::Instance()->Play(SE_EN003_MECHDAMAGE2, &m_enemy->GetPosition(), 0,
                                               SE_OPTION_POSITION);
            }
            LaunchEnemyEffectAtDirection(position, &angles, 0x6A);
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
        LaunchEnemyEffectAtDirection(position, &angles, 0x69);
        break;
    case ENEMY_GROUP_EGG:
        if (static_cast<int>(2.0f * RandomFloat()) != 0) {
            AudioManager::Instance()->Play(SE_EN002_MECHDAMAGE1, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(SE_EN003_MECHDAMAGE2, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
        }
        LaunchEnemyEffectAtDirection(position, &angles, 0x6A);
        break;
    }
}

/* The enemy group selects the effect at the center node and the sound at the enemy's
 * position. GUN soldiers skip both, and Bigfoot uses its own sound. */
void EnemyDispCommon::fn_801834D4() {
    Matrix34 *frame = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
    if (frame) {
        switch (m_enemy->m_parameter->GetGroup()) {
        case ENEMY_GROUP_GUN:
            if (m_enemy->GetKind() != ENEMY_GUN_SOLDIER) {
                LaunchEnemyEffectAtMatrix(frame, 0x72);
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
            LaunchEnemyEffectAtMatrix(frame, 0x78);
            break;
        case ENEMY_GROUP_EGG:
            AudioManager::Instance()->Play(SE_EN007_MECHEXPLOSION, &m_enemy->GetPosition(), 0,
                                           SE_OPTION_POSITION);
            LaunchEnemyEffectAtMatrix(frame, 0x72);
            break;
        }
    }
}

/* As fn_8019B418, without the sound. */
void EnemyDispCommon::fn_801812C8() {
    Matrix34 *frame = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
    if (frame) {
        LaunchEnemyEffectAtMatrix(frame, 0xE0);
    }
}

/* Plays effect 0xE0 at the frame that parameter slot 0x3C names and sound
 * 0xE015 (behaviour from the body). */
void EnemyDispCommon::fn_8019B418() {
    Matrix34 *frame = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
    if (frame) {
        LaunchEnemyEffectAtMatrix(frame, 0xE0);
        m_enemy->PlaySound(SE_SY21_WARPOUT);
    }
}
