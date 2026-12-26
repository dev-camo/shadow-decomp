/* EnemyBaseAI, the base of the enemy AI classes, and its states (class names from RTTI, but for one
 * placeholder), with the objects it keeps at 0x28, 0x38 and 0x60 (placeholder types); original
 * filename unknown.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EnemyBaseAI.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/Enemy.h"
#include "Game/EnemyCharInfo.h"
#include "Game/EnemyDispCommon.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyManager.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParamCommon.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/EnemyVacuumObject.h"
#include "Game/Gadget.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCommands.h"
#include "Game/EnemyRender.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8012773C.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "rw/rwcore.h"
#include <cmath>

EnemyAIState_EnemyBaseAI_None::EnemyAIState_EnemyBaseAI_None() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_None::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Idle::EnemyAIState_EnemyBaseAI_Idle() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Idle::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_CaptureWait::EnemyAIState_EnemyBaseAI_CaptureWait() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_CaptureWait::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_WarpWait::EnemyAIState_EnemyBaseAI_WarpWait() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_WarpWait::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Wait::EnemyAIState_EnemyBaseAI_Wait() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Wait::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Guard::EnemyAIState_EnemyBaseAI_Guard() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Guard::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Caution::EnemyAIState_EnemyBaseAI_Caution() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Caution::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_GoHome::EnemyAIState_EnemyBaseAI_GoHome() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_GoHome::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_WaitFinishDamaged::EnemyAIState_EnemyBaseAI_WaitFinishDamaged()
    : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_WaitFinishDamaged::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_WaitFinishFalling::EnemyAIState_EnemyBaseAI_WaitFinishFalling()
    : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_WaitFinishFalling::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Dead::EnemyAIState_EnemyBaseAI_Dead() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Dead::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

EnemyAIState_EnemyBaseAI_Recover::EnemyAIState_EnemyBaseAI_Recover() : m_ai(0) {}

void EnemyAIState_EnemyBaseAI_Recover::SetOwner(EnemyBaseAI *ai) {
    if (ai != 0) {
        m_ai = ai;
    }
}

void Unk8019F944::fn_8019F9FC() {
    field_0xC = 1;
}

void Unk8019F944::fn_8019F9F0() {
    field_0xC = 0;
}

void Unk8019F944::fn_8019F944(TEnemyAIState *state) {
    if (field_0xC == 0) {
        if (field_0x4 != 0) {
            field_0x4->SetOwner(field_0x0);
            field_0x4->Exit();
        }
        if (state != 0) {
            field_0x8 = field_0x4;
            field_0x4 = state;
            field_0x4->SetOwner(field_0x0);
            field_0x4->Enter();
        }
    }
}

void Unk8019F944::fn_8019F898() {
    fn_8019F944(field_0x8);
}

bool Unk8019F944::fn_8019F86C(TEnemyAIState *state) {
    if (field_0x4 != 0 && state != 0 && field_0x4 == state) {
        return true;
    }
    return false;
}

Unk8019F944::Unk8019F944() : field_0x0(0), field_0x4(0), field_0x8(0) {
    //! @bug The original tests this byte before clearing it in fn_8019F16C (USA (GUPE8P)
    //! 0x8019F188). A nonzero byte prevents the initial transition to the None state.
    //! Allow that transition in portable builds.
#ifndef SHADOW_MATCHING
    field_0xC = 0;
#endif
}

Unk8019F85C::Unk8019F85C() : field_0x0(0), field_0x8(0) {}

void Unk8019F85C::fn_8019F74C() {
    field_0x8 = 1;
    field_0xC = *field_0x4->fn_8017C3C8() - *fn_8017C690(field_0x0);
    Vector3 vector(field_0xC);
    vector.y = 0.0f;
    field_0x18 = vector.Length();
    if (field_0x18 > 0.1f) {
        field_0x1C = fn_8019B184(field_0x0, &field_0xC);
        vector = -field_0xC;
        field_0x20 = fn_8019B184(field_0x0, &vector);
        field_0x24 = std::atan2(-field_0xC.x, -field_0xC.z);
    } else {
        field_0x1C = 0.0f;
        field_0x20 = lbl_805FAD38;
        field_0x24 = fn_8017C684(field_0x0)->y;
    }
}

float Unk8019F85C::fn_8019F710() {
    if (field_0x8 == 0) {
        fn_8019F74C();
    }
    return field_0x18;
}

float Unk8019F85C::fn_8019F6D4() {
    if (field_0x8 == 0) {
        fn_8019F74C();
    }
    return field_0x24;
}

float Unk8019F85C::fn_8019F698() {
    if (field_0x8 == 0) {
        fn_8019F74C();
    }
    return field_0x20;
}

const Vector3 *Unk8019F85C::fn_8019F65C() {
    if (field_0x8 == 0) {
        fn_8019F74C();
    }
    return &field_0xC;
}

bool Unk8019F2D4::fn_8019F53C(const Vector3 *direction) {
    float yaw = std::atan2(-direction->x, -direction->z);
    float limit = field_0x8 * field_0x4->GetDeltaTime();
    float step = fn_8000A980(0.5f * NormalizeAngle(fn_8017C684(field_0x0)->y - yaw));
    step = limit < step ? limit : step;
    float minimum = DegreesToRadians(1.0f);
    step = step > minimum ? step : minimum;
    bool done = false;
    fn_8017C684(field_0x0)->y = fn_8012773C(yaw, fn_8017C684(field_0x0)->y, step);
    if (fn_8000A980(yaw - fn_8017C684(field_0x0)->y) < DegreesToRadians(1.0f)) {
        done = true;
    }
    return done;
}

bool Unk8019F2D4::fn_8019F2E0(const Vector3 *direction) {
    UnkRotation2 angles = ForwardToAngles(*direction);
    if (angles.x > DegreesToRadians(45.0f)) {
        angles.x = DegreesToRadians(45.0f);
    } else if (angles.x < DegreesToRadians(-45.0f)) {
        angles.x = DegreesToRadians(-45.0f);
    }
    float limit = field_0x8 * field_0x4->GetDeltaTime();
    float pitchStep = fn_8000A980(0.5f * NormalizeAngle(fn_8017C684(field_0x0)->x - angles.x));
    float yawStep = fn_8000A980(0.5f * NormalizeAngle(fn_8017C684(field_0x0)->y - angles.y));
    pitchStep = limit < pitchStep ? limit : pitchStep;
    float minimum = DegreesToRadians(1.0f);
    pitchStep = pitchStep > minimum ? pitchStep : minimum;
    yawStep = limit < yawStep ? limit : yawStep;
    yawStep = yawStep > minimum ? yawStep : minimum;
    fn_8017C684(field_0x0)->y = fn_8012773C(angles.y, fn_8017C684(field_0x0)->y, yawStep);
    fn_8017C684(field_0x0)->x = fn_8012773C(angles.x, fn_8017C684(field_0x0)->x, pitchStep);
    fn_8017C684(field_0x0)->z = fn_8012773C(0.0f, fn_8017C684(field_0x0)->z, limit);
    bool pitchDone = false;
    bool yawDone = false;
    if (fn_8000A980(angles.y - fn_8017C684(field_0x0)->y) < DegreesToRadians(1.0f)) {
        yawDone = true;
    }
    if (fn_8000A980(angles.x - fn_8017C684(field_0x0)->x) < DegreesToRadians(1.0f)) {
        pitchDone = true;
    }
    return pitchDone & yawDone;
}

// Matching workaround: auto_inline off for these four functions. The original calls Unk8019F2D4's
// constructor, fn_8019F160 and fn_8019F114 out of line from EnemyBaseAI's constructor (0x8019EE74,
// 0x8019EEA0, 0x8019EEB4). Without the pragma they are expanded there, and the constructor grows
// from 0x19C to 0x1B0 bytes. fn_8019F16C, defined between them, stays out of line either way (it
// calls fn_8019F944). Revisit when forms of these functions that stay out of line on their own are
// found.
#pragma auto_inline off
Unk8019F2D4::Unk8019F2D4() : field_0x0(0) {}

void Unk8019F944::fn_8019F16C(EnemyBaseAI *ai) {
    field_0x0 = ai;
    fn_8019F944(EnemyAIState_EnemyBaseAI_None::Instance());
    field_0xC = 0;
}

void Unk8019F85C::fn_8019F160(Enemy *enemy, EnemyBaseAI *ai) {
    field_0x0 = enemy;
    field_0x4 = ai;
}

void Unk8019F2D4::fn_8019F114(Enemy *enemy, EnemyBaseAI *ai) {
    field_0x0 = enemy;
    field_0x4 = ai;
    field_0x8 = field_0x0->m_parameter->fn_8019AD04();
}
#pragma auto_inline reset

EnemyBaseAI::EnemyBaseAI() {
    field_0x28.fn_8019F16C(this);
    field_0x38.fn_8019F160(m_enemy, this);
    field_0x60.fn_8019F114(m_enemy, this);
    boost::shared_ptr<EnemyCharInfo> charInfo = fn_8017D014(m_enemy).lock();
    if (charInfo) {
        charInfo->fn_8019FD64(CharCommandHandler(boost::bind(&EnemyBaseAI::fn_8019DC9C, this, _1)));
    }
}

void EnemyBaseAI::fn_8019B420() {
    fn_8019D4D8();
}

void EnemyBaseAI::fn_8019E798() {
    field_0x38.field_0x8 = 0;
    m_timer.Update(m_deltaTime);
    if (m_enemy->m_status->fn_8017B750()) {
        if (!m_enemy->m_status->fn_8017B778()) {
            field_0x28.fn_8019F9F0();
            fn_8019CCB4();
        }
    } else if (g_gameState.currentStage.IsStopped()) {
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Idle::Instance());
    } else if (m_enemy->m_status->fn_8017B83C()->Test(5)) {
        m_enemy->m_status->fn_8017B83C()->Reset(5);
        fn_8019CF6C();
    } else if (m_enemy->m_status->fn_8017B740()) {
        field_0x28.fn_8019F9F0();
        fn_8019CE10();
    } else if (!m_enemy->m_movement->fn_8019B450()) {
        if (m_enemy->m_status->fn_8017B748()) {
            field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_WaitFinishFalling::Instance());
        }
    }
}

void EnemyBaseAI::fn_8019E794() {}

void EnemyBaseAI::fn_8019B424(float dt) {
    m_deltaTime = dt;
    fn_8019E798();
    if (field_0x28.field_0x4 != 0) {
        field_0x28.field_0x4->SetOwner(field_0x28.field_0x0);
        field_0x28.field_0x4->Update();
    }
    fn_8019E794();
}

/* The character info's command handler (the constructor binds it when the enemy's character info
 * locks). Commands 0x201 to 0x20C call slots 0x34 to 0x60 in order; the second switch handles
 * commands by id. After the switches the command is passed to its slot 0x0C with a weak pointer
 * to the enemy's character info when bit 1 of its m_flags is clear (0x8019E4F0-0x8019E4F8 reload
 * and test the byte), so a command that arrives with the bit set is not passed on either. */
void EnemyBaseAI::fn_8019DC9C(CharCommand &command) {
    switch (command.m_type) {
    case 0x201:
        fn_8019D504();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x202:
        fn_8019D4D8();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x203:
        fn_8019D428();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x204:
        fn_8019D378();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x205:
        fn_8019D278();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x206:
        fn_8019D1C8();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x207:
        fn_8019D0C8();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x208:
        fn_8019CF6C();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x209:
        fn_8019CE10();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x20A:
        fn_8019CCB4();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x20B:
        fn_8019CCB0();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x20C:
        fn_8019CB4C();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }

    switch (command.m_type) {
    case 0x16:
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x19:
        field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_WarpWait::Instance());
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x1A:
        if (g_gameState.clock.stageFrameCount - m_enemy->field_0xF8 < 10 &&
            !m_enemy->m_status->fn_8017B83C()->Test(0xE) && !m_enemy->m_status->fn_8017B750()) {
            m_enemy->m_status->fn_8017B83C()->Set(0xE);
            field_0x28.fn_8019F9F0();
            field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_CaptureWait::Instance());
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x1B:
        // The original calls Set(0xE) here and tests the flags word through the returned object
        // (0x8019E07C), which is never zero after the Set; case 0x1A tests the same bit with Test
        // before setting it.
        if (m_enemy->m_status->fn_8017B83C()->Set(0xE).m_bits != 0 &&
            !m_enemy->m_status->fn_8017B750()) {
            field_0x28.fn_8019F9F0();
            fn_8019D428();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x10: {
        RecoverCommand &recover = static_cast<RecoverCommand &>(command);
        m_enemy->m_status->fn_8017B854(recover.m_amount);
        Matrix34 *matrix = m_enemy->m_display->fn_8019448C(m_enemy->m_parameter->fn_80192B58());
        if (matrix != 0) {
            fn_801A1ED8(matrix, 0x2AA);
            fn_8019AA40(m_enemy, 0xE02F, true);
        }
        if (!m_enemy->m_status->fn_8017B83C()->Test(0xD) && !recover.m_sender.expired()) {
            SetAdapter *owner = m_enemy->m_set->fn_8017D788();
            if (owner != 0 && !owner->TestFlags(SetAdapter::FLAG_RECOVERY_SCORED)) {
                owner->SetFlags(SetAdapter::FLAG_RECOVERY_SCORED);
                boost::shared_ptr<CharInfo> sender = recover.m_sender.lock();
                m_enemy->m_status->AddRecoveryScore(sender);
            }
        }
        fn_8019CB4C();
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 0x17: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);
        fn_8019AAA4(m_enemy, transparent.m_enable, transparent.field_0x1C);
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    case 0x14: {
        VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);
        boost::shared_ptr<EnemyRender> model = m_enemy->m_display->fn_80181038();
        if (model.get() != 0) {
            model->ClearMotionEventCallback();
            model->GetModel()->fn_801A3A44();
            if (fn_801A61E4(m_enemy->GetKind()) != 0) {
                model->PlayMotion(fn_801A61E4(m_enemy->GetKind()), 30.0f);
                model->GetMotion()->fn_801A4548(true);
                model->Show();
                RwFrame *frame = model->GetModel()->fn_801A3750();
                if (frame != 0) {
                    RwFrameUpdateObjects(frame);
                }
            }
            fn_8028CFC4(&vacuum, model, fn_8017C690(m_enemy), fn_8017C684(m_enemy), false);
            if (boost::shared_ptr<CharInfo> owner = fn_801DADFC(&vacuum).lock()) {
                m_enemy->m_status->AddKillScore(owner);
                if (fn_8021C958(owner)) {
                    m_enemy->m_status->fn_8017B83C()->Set(0xC);
                }
            }
            m_enemy->m_status->UpdateEnemyCounts(EnemyManager::COUNT_DEAD);
            m_enemy->m_status->fn_801A84DC();
            if (m_enemy->GetKind() == ENEMY_GUN_SOLDIER) {
                m_enemy->m_set->fn_80187CB8();
            } else {
                m_enemy->m_set->fn_8019B358();
            }
            m_enemy->m_set->fn_80180BE4();
        }
        command.m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    }
    }

    if (!(command.m_flags & CharCommand::FLAG_RECEIVED)) {
        command.fn_801D9CFC(fn_8017D014(m_enemy));
    }
}

const Vector3 *EnemyBaseAI::fn_8017C3C8() {
    boost::weak_ptr<CharInfo> target =
        PlayerManager::Instance()->GetNearestPlayer(fn_8017C690(m_enemy));
    if (!target.expired()) {
        boost::shared_ptr<CharInfo> character = target.lock();
        return &character->m_position;
    }
    return fn_8017C690(m_enemy);
}

const UnkRotation3 *EnemyBaseAI::fn_8019B428() {
    boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> character = target.lock();
    if (character) {
        return &character->m_rotation;
    }
    return fn_8017C684(m_enemy);
}

float EnemyBaseAI::fn_8019B430() {
    boost::weak_ptr<CharInfo> target = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> character = target.lock();
    if (character) {
        return character->m_rotation.y;
    }
    return fn_8017C684(m_enemy)->y;
}

/* When the character info nearest to the enemy (PlayerManager::GetNearestPlayer) has not expired
 * and its m_userID is not -1: returns its position, moved sideways by 30 or 50 when the enemy's
 * position projected for the view of the camera unit with that index (fn_8000F57C) lies outside -1
 * to 1 in x or y or above 0 in z (30 when its own projection lies inside), then by radius in a
 * random direction about the y axis when radius is above 0. Otherwise returns the enemy's position.
 * The original casts the character info to Player::PlayerBase and uses the result without testing
 * it. */
Vector3 EnemyBaseAI::fn_80196628(float radius) {
    boost::weak_ptr<CharInfo> target =
        PlayerManager::Instance()->GetNearestPlayer(fn_8017C690(m_enemy));
    if (!target.expired()) {
        boost::shared_ptr<Player::PlayerBase> player =
            boost::dynamic_pointer_cast<Player::PlayerBase>(target.lock());
        if (player->GetUserID() != -1) {
            const UnkCameraModePoints_8000AA70 &view =
                UnkManager_80009548::Instance()->GetView(player->GetUserID());

            Vector3 enemyScreen(fn_8000F57C(&view, fn_8017C690(m_enemy), 0));
            bool enemyVisible = true;
            if (enemyScreen.x < -1.0f || enemyScreen.x > 1.0f || enemyScreen.y < -1.0f ||
                enemyScreen.y > 1.0f || enemyScreen.z > 0.0f) {
                enemyVisible = false;
            }

            Vector3 playerScreen(fn_8000F57C(&view, &player->m_position, 0));
            bool playerVisible = true;
            if (playerScreen.x < -1.0f || playerScreen.x > 1.0f || playerScreen.y < -1.0f ||
                playerScreen.y > 1.0f || playerScreen.z > 0.0f) {
                playerVisible = false;
            }

            Vector3 result(player->m_position);
            if (!enemyVisible) {
                float distance;
                if (playerVisible) {
                    distance = 30.0f;
                } else {
                    distance = 50.0f;
                }
                Vector3 offset(*fn_8017C690(m_enemy) - player->m_position);
                offset.y = 0.0f;
                offset.Normalize();
                offset *= distance;
                if (playerScreen.z > enemyScreen.z) {
                    if (playerScreen.x > enemyScreen.x) {
                        result += RotateY(offset, fn_8000AB90(-90.0f));
                    } else {
                        result += RotateY(offset, fn_8000AB90(90.0f));
                    }
                } else {
                    if (playerScreen.x > enemyScreen.x) {
                        result += RotateY(offset, fn_8000AB90(90.0f));
                    } else {
                        result += RotateY(offset, fn_8000AB90(-90.0f));
                    }
                }
            }
            if (radius > 0.0f) {
                result +=
                    RotateY(Vector3(0.0f, 0.0f, radius), fn_8040EC80(0.0f, fn_8000AB90(360.0f)));
            }
            return result;
        }
    }
    return *fn_8017C690(m_enemy);
}

void EnemyBaseAI::fn_8019D504() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Idle::Instance());
}

void EnemyBaseAI::fn_8019D4D8() {
    fn_8019D428();
}

void EnemyBaseAI::fn_8019D428() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EnemyBaseAI::fn_8019D378() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EnemyBaseAI::fn_8019D278() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Caution::Instance());
}

void EnemyBaseAI::fn_8019D1C8() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EnemyBaseAI::fn_8019D0C8() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Wait::Instance());
}

void EnemyBaseAI::fn_8019CF6C() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Guard::Instance());
}

void EnemyBaseAI::fn_8019CE10() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_WaitFinishDamaged::Instance());
}

void EnemyBaseAI::fn_8019CCB4() {
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Dead::Instance());
}

void EnemyBaseAI::fn_8019CCB0() {}

void EnemyBaseAI::fn_8019CB4C() {
    field_0x28.fn_8019F9F0();
    field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_Recover::Instance());
}

void EnemyAIState_EnemyBaseAI_None::Enter() {}

void EnemyAIState_EnemyBaseAI_None::Update() {}

void EnemyAIState_EnemyBaseAI_None::Exit() {}

void EnemyAIState_EnemyBaseAI_Idle::Enter() {
    if (m_ai->m_enemy->m_status->fn_8017B6F8() != m_ai->m_enemy->m_parameter->fn_8017E14C()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
    }
    m_ai->field_0x28.fn_8019F9FC();
}

void EnemyAIState_EnemyBaseAI_Idle::Update() {
    if (!g_gameState.currentStage.IsStopped()) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->field_0x28.fn_8019F898();
    } else if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
    }
}

void EnemyAIState_EnemyBaseAI_Idle::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
}

void EnemyAIState_EnemyBaseAI_CaptureWait::Enter() {
    if (m_ai->m_enemy->m_status->fn_8017B6F8() != m_ai->m_enemy->m_parameter->fn_8017E14C()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
    }
    m_ai->m_enemy->m_status->fn_8017B7D8(0, 0);
    m_ai->m_enemy->m_status->fn_801A7F64(false);
    m_ai->m_enemy->m_status->fn_8017B788(0);
    m_ai->field_0x28.fn_8019F9FC();
}

void EnemyAIState_EnemyBaseAI_CaptureWait::Update() {
    m_ai->m_enemy->m_display->fn_8017F234(false);
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
    }
}

void EnemyAIState_EnemyBaseAI_CaptureWait::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
    m_ai->m_enemy->m_status->fn_801A7F64(true);
    m_ai->m_enemy->m_status->fn_8017B7D8(1, 1);
    m_ai->m_enemy->m_status->fn_8017B788(1);
}

void EnemyAIState_EnemyBaseAI_WarpWait::Enter() {
    if (m_ai->m_enemy->m_status->fn_8017B6F8() != m_ai->m_enemy->m_parameter->fn_8017E14C()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
    }
    m_ai->m_enemy->m_display->fn_8019B418();
    m_ai->m_enemy->m_status->fn_8017B7D8(0, 0);
    m_ai->m_enemy->m_status->fn_801A7F64(false);
    m_ai->m_enemy->m_status->fn_8017B83C()->Set(0xA);
    fn_8019AAD4(m_ai->m_enemy, 0.0f);
    m_ai->m_timer.Set(0.5f);
    m_ai->field_0x28.fn_8019F9FC();
}

void EnemyAIState_EnemyBaseAI_WarpWait::Update() {
    if (m_ai->m_timer.IsExpired()) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->fn_8019D4D8();
    } else {
        fn_8019AAD4(m_ai->m_enemy, 0.0f);
    }
}

void EnemyAIState_EnemyBaseAI_WarpWait::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
    m_ai->m_enemy->m_status->fn_801A7F64(true);
    m_ai->m_enemy->m_status->fn_8017B7D8(1, 1);
    m_ai->m_enemy->m_status->fn_8017B83C()->Reset(0xA);
}

void EnemyAIState_EnemyBaseAI_Caution::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), false);
    fn_8019B0B0(m_ai->m_enemy, m_ai->field_0x38.fn_8019F65C());
    m_ai->m_timer.Set(3.0f);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_EnemyBaseAI_Caution::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        m_ai->m_enemy->m_display->fn_80188E0C(0.2f);
        if (m_ai->m_enemy->fn_8019ABF4() || m_ai->m_timer.IsExpired()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8018019C(), false);
            m_ai->m_timer.Set(1.0f);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        if (m_ai->m_enemy->m_status->fn_8017B700() || m_ai->m_timer.IsExpired()) {
            m_ai->fn_8019D1C8();
            return;
        }
        break;
    }
    if (!m_ai->m_enemy->IsInBoundary(*m_ai->fn_8017C3C8())) {
        m_ai->field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
    }
}

void EnemyAIState_EnemyBaseAI_Caution::Exit() {}

void EnemyAIState_EnemyBaseAI_Guard::Enter() {
    if (m_ai->m_enemy->m_status->fn_8017B6F8() != m_ai->m_enemy->m_parameter->fn_8019B4D8()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8019B4D8(), true);
    }
    m_ai->m_timer.Set(1.0f);
}

void EnemyAIState_EnemyBaseAI_Guard::Update() {
    m_ai->field_0x60.fn_8019F53C(m_ai->field_0x38.fn_8019F65C());
    if (m_ai->m_enemy->m_status->fn_8017B700() || m_ai->m_timer.IsExpired()) {
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_EnemyBaseAI_Guard::Exit() {}

void EnemyAIState_EnemyBaseAI_Wait::Enter() {
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
    Vector3 offset(m_ai->m_enemy->field_0x6C - *fn_8017C690(m_ai->m_enemy));
    offset.y = 0.0f;
    if (fn_8019B298(m_ai->m_enemy, &m_ai->m_enemy->field_0x6C) < 10.0f &&
        fn_8000A980(fn_8019B184(m_ai->m_enemy, &offset)) < DegreesToRadians(1.0f)) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), false);
        m_ai->field_0x24 = 1;
    } else {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), false);
        m_ai->field_0x24 = 0;
    }
}

void EnemyAIState_EnemyBaseAI_Wait::Update() {
    if (fn_8019AF04(m_ai->m_enemy)) {
        m_ai->fn_8019D278();
        return;
    }
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_enemy->fn_8019AD0C()) {
            fn_8019B0F8(m_ai->m_enemy, &m_ai->m_enemy->field_0x60);
            m_ai->field_0x24++;
        }
        break;
    case 1:
        m_ai->m_enemy->m_display->fn_80188E0C(0.2f);
        if (m_ai->m_enemy->fn_8019ABF4()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), false);
            m_ai->field_0x24++;
        }
        break;
    case 2:
        if (m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), false);
        }
        break;
    }
}

void EnemyAIState_EnemyBaseAI_Wait::Exit() {}

/* Matching workaround: stands in for a function that the linker removed; the class has the evidence
 * (EnemyBaseAI.h). Known is its place and that it called GoHome's accessor. That it was the state's
 * Update is inferred: the calls of accessors in the functions of the other states are all in an
 * Update. What else it did is not known. */
void UnkEnemyAIState_8019BC58::Update() {
    m_ai->field_0x28.fn_8019F944(EnemyAIState_EnemyBaseAI_GoHome::Instance());
}

void EnemyAIState_EnemyBaseAI_GoHome::Enter() {
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017EE98(), true);
    m_ai->m_enemy->fn_8017DE10(m_ai->m_enemy->field_0x48);
}

void EnemyAIState_EnemyBaseAI_GoHome::Update() {
    if (m_ai->m_enemy->fn_8019AD0C()) {
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_EnemyBaseAI_GoHome::Exit() {}

void EnemyAIState_EnemyBaseAI_WaitFinishDamaged::Enter() {
    m_ai->field_0x28.fn_8019F9FC();
    m_ai->m_enemy->m_status->fn_8017B83C()->Set(2);
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8019B4D0(), true);
}

void EnemyAIState_EnemyBaseAI_WaitFinishDamaged::Update() {
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->fn_8019D428();
    }
}

void EnemyAIState_EnemyBaseAI_WaitFinishDamaged::Exit() {
    m_ai->m_enemy->m_status->fn_8017B83C()->Reset(2);
    m_ai->field_0x28.fn_8019F9F0();
}

void EnemyAIState_EnemyBaseAI_WaitFinishFalling::Enter() {
    m_ai->field_0x28.fn_8019F9FC();
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8019B4C8(), true);
}

void EnemyAIState_EnemyBaseAI_WaitFinishFalling::Update() {
    if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->field_0x28.fn_8019F9F0();
        m_ai->field_0x28.fn_8019F898();
    }
}

void EnemyAIState_EnemyBaseAI_WaitFinishFalling::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
}

void EnemyAIState_EnemyBaseAI_Dead::Enter() {
    m_ai->field_0x28.fn_8019F9FC();
    m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_80180C58(), true);
    m_ai->m_timer.Set(0.5f);
    m_ai->field_0x24 = 0;
}

void EnemyAIState_EnemyBaseAI_Dead::Update() {
    switch (m_ai->field_0x24) {
    case 0:
        if (m_ai->m_timer.IsExpired() || m_ai->m_enemy->m_status->fn_8017B700()) {
            m_ai->m_enemy->m_display->fn_801834D4();
            m_ai->m_enemy->m_set->fn_80180BE4();
            m_ai->field_0x24 = 1;
        }
        break;
    case 1:
        break;
    }
}

void EnemyAIState_EnemyBaseAI_Dead::Exit() {
    m_ai->field_0x28.fn_8019F9F0();
}

void EnemyAIState_EnemyBaseAI_Recover::Enter() {
    m_ai->m_enemy->m_status->fn_8017B83C()->Set(0xD);
    if (m_ai->m_enemy->m_status->fn_8017B6F8() != m_ai->m_enemy->m_parameter->fn_8017E14C()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
    }
    m_ai->m_enemy->m_status->fn_8017B7D8(0, 1);
    m_ai->m_timer.Set(60.0f);
}

void EnemyAIState_EnemyBaseAI_Recover::Update() {
    if (m_ai->m_timer.IsExpired() || m_ai->m_enemy->m_status->fn_8017B738()) {
        m_ai->fn_8019D428();
    } else if (m_ai->m_enemy->m_status->fn_8017B700()) {
        m_ai->m_enemy->m_status->fn_8017B61C(m_ai->m_enemy->m_parameter->fn_8017E14C(), true);
    }
}

void EnemyAIState_EnemyBaseAI_Recover::Exit() {
    m_ai->m_enemy->m_status->fn_8017B7D8(1, 1);
    m_ai->m_enemy->m_status->fn_8017B83C()->Reset(0xD);
}
