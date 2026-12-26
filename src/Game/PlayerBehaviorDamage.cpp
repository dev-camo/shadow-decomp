/* Player::Behavior::Damage (class name from RTTI): player damage/knockback behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorDamage.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerCharaColli.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerUtility.h"
#include "Game/SoundBase.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "Damage";

/* The knockback speed used when the status bit SuperFlight is set (name inferred from that use). */
static const float s_flag25KnockbackSpeed = MetersToUnits(70.0f);

Damage::Damage(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, Type::Damage) {}

Damage::~Damage() {}

void Damage::OnCommand(CharCommand *) {}

bool Damage::CanInitialize(Type::Id, const InitializeArgs &) {
    return true;
}

void Damage::Initialize(Type::Id, const InitializeArgs &args) {
    const InitializeArgsDamage &damageArgs = dynamic_cast<const InitializeArgsDamage &>(args);
    m_player->DropHeldObject();
    m_player->m_status.Set(PlayerStatus::Damage);
    m_player->m_status.Set(PlayerStatus::NoTarget);
    m_player->m_charaColli->Disable();

    if (!(damageArgs.field_0x8.x * damageArgs.field_0x8.x +
              damageArgs.field_0x8.y * damageArgs.field_0x8.y +
              damageArgs.field_0x8.z * damageArgs.field_0x8.z <
          0.0001f)) {
        TurnToDirection(m_player, -damageArgs.field_0x8, 1.0f);
    }

    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        m_player->m_motion->SetMotion(PlayerMotion::STATE_SUPER_DAMAGE, 5.0f);
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->field_0x18 = m_player->GetForward() * -s_flag25KnockbackSpeed;
    } else {
        m_player->m_status.Set(PlayerStatus::Gravity);
        m_player->m_motion->SetMotion(PlayerMotion::STATE_DAMAGE, 5.0f);
        m_player->m_status.Reset(PlayerStatus::OnGround);
        m_player->field_0x18 = m_player->GetUp() * 100.0f - m_player->GetForward() * 100.0f;
        ScatterRings(m_player, 10);
    }

    m_player->m_sound->PlaySound(0xF);
    fn_8034DF48(4, m_player->field_0x54);
    m_state = 0;
    m_subState = 0;
    m_timer = 0.0f;
}

void Damage::Finalize(Type::Id) {
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::Damage);
    m_player->m_status.Reset(PlayerStatus::NoTarget);
    m_player->SetInvincibleTime(2.0f);
}

void Damage::Update(float dt) {
    m_timer += dt;
    switch (m_state) {
    case 0:
        m_state = 1;
        m_subState = 0;
        break;
    case 1:
        if (!m_player->m_status.Test(PlayerStatus::SuperFlight) &&
            !m_player->m_status.Test(PlayerStatus::OnGround) && m_timer >= 1.5f) {
            m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
        } else if (IsMotionEnd(m_player)) {
            m_state = 2;
            m_subState = 0;
        }
        break;
    case 2:
        fn_8007C9F4();
        break;
    }

    m_player->UpdatePosition();
    MoveWithCollision(m_player, 0);
}

void Damage::fn_8007C9F4() {
    if (m_player->m_status.Test(PlayerStatus::SuperFlight)) {
        m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Super));
    } else {
        m_player->SetInvincibleTime(2.0f);
        switch (m_subState) {
        case 0: {
            m_player->m_status.Reset(PlayerStatus::OnGround);
            m_player->field_0x18 += m_player->m_up * 130.0f;
            Vector3 groundVel(m_player->GetRideVelocity());
            if (Dot(groundVel, m_player->field_0x18) >= 0.0f) {
                m_player->field_0x18 += groundVel;
            }
            m_player->m_motion->SetMotion(PlayerMotion::STATE_SPIN, 15.0f);
            m_subState++;
            break;
        }
        case 1:
            if (IsPlayerFalling(m_player) || m_player->m_status.Test(PlayerStatus::OnGround)) {
                m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall));
                m_subState++;
            }
            break;
        }
    }
}

Behavior *Damage::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new Damage(player);
}

void Damage::OnFactoryCreate(const boost::shared_ptr<PlayerBase> &) {}

const BehaviorDesc g_damageBehaviorDesc = {Damage::Create, Damage::OnFactoryCreate, 0};

} // namespace Behavior
} // namespace Player
