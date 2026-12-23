/* EnemyDispCommon, the display component shared by the enemies (class name from RTTI); original
 * filename unknown. */
#include "Game/EnemyDispCommon.h"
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
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8020D1E8.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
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

void EnemyDispCommon::fn_8019B404(const Fn8040Vector3 &position, UnkRotation3 rotation) {
    if (field_0x14) {
        field_0x14->fn_802CD728(position, rotation);
        field_0x14->fn_802CD824(1.0f);
        field_0x14->fn_802CD7E8();
    }
}

/* Builds the model (slot 0x64), places it hidden, installs fn_8019B408 as its motion event
 * callback and creates the HP gauge and, for enemy kinds 0 and 2 in missions that ask for them, the
 * mission target marker; then reads the shadow size and ratio from the parameters (behaviour from
 * the body). */
void EnemyDispCommon::fn_8019B3A0() {
    // The original gets the resource manager and does not use it (USA 0x801A1720).
    UnkResourceManager_800122D4::Instance();
    fn_801919C0();
    if (field_0x14) {
        field_0x14->fn_802CD728(*fn_8017C690(m_enemy), *fn_8017C684(m_enemy));
        field_0x14->fn_802CD824(0.0f);
        field_0x14->fn_802CD5CC();
        field_0x14->fn_802CD638(m_enemy->field_0xEC);
        field_0x14->fn_802CD270(boost::function1<void, EnemyMotionEventArg &>(
            boost::bind(&EnemyDispCommon::fn_8019B408, this, _1)));
    }
    field_0x24 = fn_800BED6C();
    if (field_0x24) {
        field_0x24->SetEnabled(false);
    }
    if (m_enemy->m_parameter->fn_8019B464() == 0) {
        if (fn_8020D1E8() & 1) {
            field_0x2C = fn_802B4254(MISSION_DARK, 0);
        }
    } else if (m_enemy->m_parameter->fn_8019B464() == 2) {
        if (fn_8020D1E8() & 4) {
            field_0x2C = fn_802B4254(MISSION_HERO, 0);
        }
    }
    if (field_0x2C) {
        field_0x24->SetEnabled(false);
    }
    fn_801A102C();
    field_0x34 = m_enemy->m_parameter->fn_8019B48C()[4];
    field_0x38 = m_enemy->m_parameter->fn_8019B48C()[5];
    if (!fn_8000A950(field_0x38)) {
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
    Fn8040Vector3 position;
    Unk801A4430 *motion = m_enemy->m_display->fn_8017CC74();
    Fn8040Matrix34 *frame;
    if (motion && (frame = motion->fn_801A46E4(m_enemy->m_parameter->fn_80192B58())) != 0) {
        fn_8040FAA0(&position, frame);
    } else {
        position = *fn_8017C690(m_enemy);
    }
    fn_80356544(Fn8040Vector3(position.x, m_enemy->m_movement->fn_8019B458(), position.z),
                *m_enemy->m_movement->fn_8017CAC8(),
                fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -1.0f), fn_8017C684(m_enemy)->y), field_0x38,
                field_0x34);
}

/* Updates the HP gauge (value, width, position above the frame that parameter slot 0x3C names)
 * and the mission target marker 5 units above it, hiding both when status slot 0x40 is set
 * (behaviour from the body). */
void EnemyDispCommon::fn_801A102C() {
    if (field_0x24) {
        if (!m_enemy->m_status->fn_8017B728()) {
            float value = 0.0f;
            float maximum = m_enemy->m_status->fn_8017B84C();
            if (!fn_8000A950(maximum)) {
                value = m_enemy->m_status->fn_8017B844() / maximum;
                field_0x24->SetWidth(maximum);
            }
            field_0x24->SetValue(value);

            Fn8040Matrix34 *frame = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
            Fn8040Vector3 position(*fn_8017C690(m_enemy));
            if (frame) {
                fn_8040FAA0(&position, frame);
                position.y += 0.5f * m_enemy->m_parameter->fn_8019B48C()[1];
            }
            field_0x24->SetPosition(position);
            if (!field_0x24->IsEnabled()) {
                field_0x24->SetEnabled(true);
            }

            if (field_0x2C) {
                if (field_0x22) {
                    const Fn8040Vector3 &markerPosition =
                        position + Fn8040Vector3(0.0f, 5.0f, 0.0f);
                    fn_802B44C8(field_0x2C.get(), &markerPosition);
                    if (!fn_802B4548(field_0x2C.get())) {
                        fn_802B4510(field_0x2C.get(), true);
                    }
                } else if (fn_802B4548(field_0x2C.get())) {
                    fn_802B4510(field_0x2C.get(), false);
                }
            }
        } else {
            if (field_0x24->IsEnabled()) {
                field_0x24->SetEnabled(false);
            }
            if (field_0x2C && fn_802B4548(field_0x2C.get())) {
                fn_802B4510(field_0x2C.get(), false);
            }
        }
    }
}

void EnemyDispCommon::fn_8019B3A4(float dt) {
    if (field_0x14) {
        field_0x14->fn_802CD728(*fn_8017C690(m_enemy), *fn_8017C684(m_enemy));
        field_0x14->fn_802CD824(dt);
    }
}

/* Moves the model to the enemy, shaking it for half a second after it is hit (behaviour inferred
 * from the status slots it reads), hides or shows it, then updates the HP gauge and the shadow.
 * The timer field_0x1C counts down by dt. */
void EnemyDispCommon::fn_8019B3A8(float dt) {
    if (field_0x14) {
        Fn8040Vector3 offset(*fn_8017C690(m_enemy));
        if (m_enemy->m_status->fn_8017B6F8() != m_enemy->m_parameter->fn_8019B4D0() &&
            m_enemy->m_status->fn_8017B6F8() != m_enemy->m_parameter->fn_80180C58()) {
            if (m_enemy->m_status->fn_8017B738() && !m_enemy->m_status->fn_8017B760()) {
                field_0x1C = 0.5f;
            }
            if ((field_0x1C -= dt) > 0.0f) {
                offset.x += fn_8040EC80(-1.5f, 1.5f);
                offset.z += fn_8040EC80(-1.5f, 1.5f);
            }
        } else {
            field_0x1C = 0.0f;
        }
        field_0x14->fn_802CD638(m_enemy->field_0xEC);

        // fn_802CD5CC hides the model (its atomics lose rpATOMICRENDER) and fn_802CD5F0 shows it
        // again; field_0x20 records that the model is hidden.
        bool hidden = false;
        if (m_enemy->m_status->fn_8017B728()) {
            hidden = true;
        } else if (m_enemy->m_status->fn_8017B750() && m_enemy->GetKind() != ENEMY_GUN_SOLDIER &&
                   (lbl_8057D6A0.field_0x88.field_0x8 & 1)) {
            hidden = true;
        }
        if (hidden) {
            if (!field_0x20) {
                field_0x20 = true;
                field_0x14->fn_802CD5CC();
            }
        } else if (field_0x20) {
            field_0x20 = false;
            field_0x14->fn_802CD5F0();
        }

        field_0x14->fn_802CD668(offset);
        field_0x14->fn_802CD6B8(*fn_8017C684(m_enemy));
        const Fn8040Matrix34 *transform = fn_8019B3AC();
        if (transform) {
            field_0x14->fn_802CD7A4(transform);
        } else {
            field_0x14->fn_802CD7E8();
        }
        fn_801A102C();
        fn_801A128C();
    }
    field_0x3C = 1.0f;
}

Unk801A4430 *EnemyDispCommon::fn_8017CC74() {
    return field_0x14->fn_802CD588();
}

Unk801A35AC *EnemyDispCommon::fn_8019B3B4() {
    return field_0x14->fn_802CD5AC();
}

Fn8040Matrix34 *EnemyDispCommon::fn_8019448C(unsigned int frameId) {
    if (field_0x14) {
        return field_0x14->fn_802CD560(frameId);
    }
    return 0;
}

/* fn_8019B3BC and fn_8019B3DC assign the model's vector to a local (Fn8040Vector3::operator=)
 * and return a copy of it, as the original does. */
Fn8040Vector3 EnemyDispCommon::fn_8019B3BC() {
    if (field_0x21 && field_0x14) {
        Fn8040Vector3 result;
        result = field_0x14->fn_802CD4AC() * field_0x3C;
        return result;
    }
    return lbl_805E07A0;
}

void EnemyDispCommon::fn_80188E0C(float value) {
    field_0x3C = value;
}

float EnemyDispCommon::fn_8019B3FC() {
    return field_0x3C;
}

Fn8040Vector3 EnemyDispCommon::fn_8019B3DC() {
    if (field_0x14) {
        Fn8040Vector3 result;
        result = field_0x14->fn_802CD450();
        return result;
    }
    return lbl_805E07A0;
}

void EnemyDispCommon::fn_8017F234(bool flag) {
    field_0x21 = flag;
    if (field_0x14) {
        field_0x14->fn_802CD588()->fn_801A44DC(!flag);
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

/* Plays one of two sounds at random and an effect at position, turned towards direction; the
 * sounds and effect depend on the enemy kind as in fn_801834D4 (behaviour from the body). */
void EnemyDispCommon::fn_8019B414(const Fn8040Vector3 &position, const Fn8040Vector3 &direction) {
    Fn8040Vector3 angles(0.0f, 0.0f, 0.0f);
    fn_8003B9E8(direction, &angles.x, &angles.y);
    switch (m_enemy->m_parameter->fn_8019B464()) {
    case 0:
        if (m_enemy->GetKind() == ENEMY_GUN_SOLDIER) {
            if (static_cast<int>(2.0f * fn_8040EE90()) != 0) {
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6000,
                            fn_8017C690(m_enemy), 0, 1);
            } else {
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6001,
                            fn_8017C690(m_enemy), 0, 1);
            }
            fn_801A1F54(&position, &angles, 0x225);
        } else {
            if (static_cast<int>(2.0f * fn_8040EE90()) != 0) {
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6002,
                            fn_8017C690(m_enemy), 0, 1);
            } else {
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6003,
                            fn_8017C690(m_enemy), 0, 1);
            }
            fn_801A1F54(&position, &angles, 0x6A);
        }
        break;
    case 2:
        if (static_cast<int>(2.0f * fn_8040EE90()) != 0) {
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6004, fn_8017C690(m_enemy),
                        0, 1);
        } else {
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6005, fn_8017C690(m_enemy),
                        0, 1);
        }
        fn_801A1F54(&position, &angles, 0x69);
        break;
    case 1:
        if (static_cast<int>(2.0f * fn_8040EE90()) != 0) {
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6002, fn_8017C690(m_enemy),
                        0, 1);
        } else {
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6003, fn_8017C690(m_enemy),
                        0, 1);
        }
        fn_801A1F54(&position, &angles, 0x6A);
        break;
    }
}

/* Plays an effect and a sound at the frame that parameter slot 0x3C names, chosen by the enemy
 * kind that parameter slot 0x08 returns (0, 1 or 2) and, for kind 0, by the enemy's kind
 * (behaviour from the body; the kinds' meaning is not recovered). */
void EnemyDispCommon::fn_801834D4() {
    Fn8040Matrix34 *frame = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
    if (frame) {
        switch (m_enemy->m_parameter->fn_8019B464()) {
        case 0:
            if (m_enemy->GetKind() != ENEMY_GUN_SOLDIER) {
                fn_801A1ED8(frame, 0x72);
                if (m_enemy->GetKind() == ENEMY_GUN_BIGFOOT) {
                    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6008,
                                fn_8017C690(m_enemy), 0, 1);
                } else {
                    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6007,
                                fn_8017C690(m_enemy), 0, 1);
                }
            }
            break;
        case 2:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6009, fn_8017C690(m_enemy),
                        0, 1);
            fn_801A1ED8(frame, 0x78);
            break;
        case 1:
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x6007, fn_8017C690(m_enemy),
                        0, 1);
            fn_801A1ED8(frame, 0x72);
            break;
        }
    }
}

/* As fn_8019B418, without the sound. */
void EnemyDispCommon::fn_801812C8() {
    Fn8040Matrix34 *frame = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
    if (frame) {
        fn_801A1ED8(frame, 0xE0);
    }
}

/* Plays effect 0xE0 at the frame that parameter slot 0x3C names and sound
 * 0xE015 (behaviour from the body). */
void EnemyDispCommon::fn_8019B418() {
    Fn8040Matrix34 *frame = fn_8019448C(m_enemy->m_parameter->fn_80192B58());
    if (frame) {
        fn_801A1ED8(frame, 0xE0);
        fn_8019AA40(m_enemy, 0xE015, true);
    }
}
