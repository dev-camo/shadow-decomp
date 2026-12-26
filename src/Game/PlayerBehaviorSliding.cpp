/* Player::Behavior::Sliding (class name from RTTI): sliding behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorSliding.h"
#include "Game/CharCommand.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Sliding";

/* The radius of the player's collision sphere while sliding, and how much it changes per update
 * (names inferred). */
static const float s_minRadius = MetersToUnits(0.2f);
static const float s_radiusStep = MetersToUnits(1.0f);

Sliding::Sliding(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::Sliding) {}

Sliding::~Sliding() {}

bool Sliding::CanInitialize(Type::Id previousId, const InitializeArgs &) {
    return previousId != Type::Sliding;
}

void Sliding::Initialize(Type::Id, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->m_status.Set(PlayerStatus::Sliding);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_motion->SetMotion(PlayerMotion::STATE_SLIDING, 10.0f);
    m_player->m_motion->SetMotionParameter(1.0f);
    m_savedRadius = m_player->m_radius;
    m_state = 0;
    m_slowFrames = 0;
    m_player->m_sound->PlaySound(9);
    fn_8008D9B0();
}

void Sliding::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Sliding);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->SetRadius(m_savedRadius);
    fn_8008D960();
}

void Sliding::OnCommand(CharCommand *command) {
    switch (command->m_type) {
    case 0x104:
        if (fn_8008D888()) {
            Vector3 jumpDir(m_player->GetUp() * 2.0f - m_player->GetForward());
            jumpDir.Normalize();
            m_player->m_executer->ChangeBehavior(InitializeArgsJump(jumpDir));
        }
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x113:
        if (!fn_8008D888()) {
            m_player->m_sound->PlaySound(0);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    }
}

void Sliding::Update(float dt) {
    switch (m_state) {
    case 0:
        fn_8008DA84(dt);
        break;
    case 1:
        fn_8008DA10(dt);
        break;
    }

    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    } else {
        m_player->m_abilities.Reset(PlayerAbility::Jump);
    }

    Vector3 perp;
    Vector3 parallel;
    fn_8040F990(&parallel, &perp, m_player->field_0x18, m_player->m_normal);
    if (parallel.LengthSquared() > perp.LengthSquared()) {
        if (m_player->m_status.Test(PlayerStatus::OnGround)) {
            m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
        } else {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        }
    }
}

void Sliding::fn_8008DA84(float dt) {
    fn_8008D8C4(true);
    if (m_player->m_status.Test(PlayerStatus::HasInput)) {
        UnkRotation3 rot = m_player->m_rotation;
        TurnToMoveDirection(m_player, 2.0f * dt);
        m_player->field_0x18 = RotateY(m_player->field_0x18, -rot.y);
        m_player->field_0x18 = RotateX(m_player->field_0x18, -rot.x);
        m_player->field_0x18 = RotateZ(m_player->field_0x18, -rot.z);
        m_player->field_0x18 = RotateZ(m_player->field_0x18, m_player->m_rotation.z);
        m_player->field_0x18 = RotateX(m_player->field_0x18, m_player->m_rotation.x);
        m_player->field_0x18 = RotateY(m_player->field_0x18, m_player->m_rotation.y);
    } else {
        TurnToDirection(m_player, m_player->field_0x18, 2.0f * dt);
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
    if (IsMotionEnd(m_player)) {
        m_slowFrames++;
    }
    if (m_slowFrames > 0 && m_player->field_0x18.LengthSquared() < 22500.0f) {
        if (fn_8008D888()) {
            fn_8008D960();
            m_player->m_motion->SetMotion(PlayerMotion::STATE_IDLE, 5.0f);
            m_state = 1;
        } else {
            m_player->field_0x18 = m_player->field_0x18.Normalized() * 150.0f;
        }
    }
}

void Sliding::fn_8008DA10(float) {
    if (fn_8008D8C4(false)) {
        m_player->m_executer->ChangeBehavior(InitializeArgsGround(false));
    }
    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
}

void Sliding::fn_8008D9B0() {
    fn_800A2D54(m_player->m_effect, s_minRadius - MetersToUnits(0.01f));
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    m_player->m_attack->Start(Attack::KIND_SLIDING);
}

void Sliding::fn_8008D960() {
    fn_800A2D30(m_player->m_effect);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    m_player->m_attack->End();
}

bool Sliding::fn_8008D8C4(bool lower) {
    bool reached = false;
    float radius = m_player->m_radius;
    if (lower) {
        radius -= s_radiusStep;
        if (radius <= s_minRadius) {
            radius = s_minRadius;
            reached = true;
        }
    } else {
        radius += s_radiusStep;
        if (radius >= m_savedRadius) {
            radius = m_savedRadius;
            reached = true;
        }
    }
    m_player->SetRadius(radius);
    return reached;
}

bool Sliding::fn_8008D888() {
    return HasHeadroom(m_player, 2.0f * m_savedRadius - m_player->m_radius);
}

void Sliding::PrintDebug() {}

Behavior *Sliding::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Sliding(player);
}

void Sliding::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_slidingBehaviorDesc = {Sliding::Create, Sliding::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
