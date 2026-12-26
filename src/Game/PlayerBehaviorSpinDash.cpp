/* Player::Behavior::SpinDash (class name from RTTI): spin-dash behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorSpinDash.h"
#include "Game/CharCommand.h"
#include "Game/EffectElement.h"
#include "Game/MetersToUnits.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/fn_80169BB0.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {
namespace Behavior {

static const char *s_name = "SpinDash";

/* The radius of the player's collision sphere while spinning, how much it changes per update, and
 * the movement per update below which the player counts as stuck (names inferred). */
static const float s_minRadius = MetersToUnits(0.2f);
static const float s_radiusStep = MetersToUnits(0.025f);
#if !defined(VERSION_GUPE8P)
static const float s_stuckDist = MetersToUnits(0.05f);
#endif

/* Upper limit on the parallel velocity component when transitioning to Fall (USA (GUPE8P)
 * .sdata:0x805E4484; name inferred). */
static float s_maxAirSpeed = 270.0f;

SpinDash::SpinDash(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x12) {}

SpinDash::~SpinDash() {}

bool SpinDash::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void SpinDash::Initialize(int, const InitializeArgs &) {
    m_player->m_status.Set(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Set(PlayerAbility::Jump);
    m_player->m_status.Set(PlayerStatus::Gravity);
    m_player->field_0x230->fn_8006CB7C(0xC, 5.0f);
    m_player->field_0x18.Clear();
    m_savedRadius = m_player->m_radius;
    m_chargeTimer = 0.0f;
#if !defined(VERSION_GUPE8P)
    m_stuckTimer = 0.0f;
#endif
    m_state = 0;
    m_released = false;
    m_sound = m_player->field_0x240->PlayLoopSound(0xC, this);
    m_effect =
        fn_800A2794(m_player->field_0x23C, &m_player->m_position, &m_player->m_rotation, 0x31F);
}

void SpinDash::fn_802EB454(int) {
    m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
    m_player->m_abilities.Reset(PlayerAbility::Jump);
    m_player->m_status.Reset(PlayerStatus::Gravity);
    m_player->m_status.Reset(PlayerStatus::SpinDash);
    m_player->SetRadius(m_savedRadius);
    fn_8008ECDC();
    m_sound.Stop();
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

void SpinDash::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x107:
        m_released = true;
        m_sound.Stop();
        command->m_flags |= CharCommand::FLAG_RECEIVED;
        break;
    case 0x104:
        if (!fn_8008EC04()) {
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    case 0x113:
        if (!fn_8008EC04()) {
            m_player->field_0x240->PlaySound(0);
            command->m_flags |= CharCommand::FLAG_RECEIVED;
        }
        break;
    }
}

void SpinDash::Update(float dt) {
    switch (m_state) {
    case 0:
        fn_8008F1AC(dt);
        break;
    case 1:
        fn_8008F044(dt);
        break;
    case 2:
        fn_8008ED8C(dt);
        break;
    }

    m_player->fn_80079720();
    fn_8009728C(m_player, 0);

    if (!m_effect.expired()) {
        boost::shared_ptr< ::Effect::System::EffectElement> effect = m_effect.lock();
        UnkMotionRecord_800AAB74 *motion = m_player->field_0x230->fn_800AA760(0);
        effect->SetBaseMatrix(*motion->field_0x0);
        if (m_player->fn_80073A20()) {
            effect->SetFlags(::Effect::System::ELEMENT_FLAG_8);
        } else {
            effect->ClearFlags(::Effect::System::ELEMENT_FLAG_8);
        }
    }

    if (m_state == 2) {
        Vector3 perp;
        Vector3 parallel;
        fn_8040F990(&parallel, &perp, m_player->field_0x18, m_player->field_0x1C8);
        if (parallel.LengthSquared() > perp.LengthSquared() && fn_8008EC04()) {
            if (parallel.LengthSquared() > s_maxAirSpeed * s_maxAirSpeed) {
                parallel = parallel.Normalized() * s_maxAirSpeed;
                m_player->field_0x18 = parallel + perp;
            }
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
#if !defined(VERSION_GUPE8P)
        if (m_player->m_status.Test(PlayerStatus::HasInput) &&
            DistanceSquared(m_player->m_position, m_player->field_0xD0) <
                s_stuckDist * s_stuckDist) {
            m_stuckTimer += dt;
            if (m_stuckTimer >= 0.1f && fn_8008EDB4()) {
                fn_8008ECDC();
                m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
            }
        } else {
            m_stuckTimer = 0.0f;
        }
#endif
    }

    if (m_player->m_status.Test(PlayerStatus::OnGround)) {
        m_player->m_abilities.Set(PlayerAbility::Jump);
    } else {
        m_player->m_abilities.Reset(PlayerAbility::Jump);
    }
}

void SpinDash::fn_8008F1AC(float) {
    if (fn_8008EC40(true)) {
        m_state = 1;
    }
}

void SpinDash::fn_8008F044(float dt) {
    m_chargeTimer += dt;
    if (m_chargeTimer > 10.0f) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
#if !defined(VERSION_GUPE8P)
        return;
#endif
    }
    fn_80093AF8(m_player, 2.0f * dt);
    if (m_released) {
        float charge = m_chargeTimer > 1.0f ? 1.0f : m_chargeTimer;
        m_player->m_status.Set(PlayerStatus::SpinDash);
        fn_8008ED2C();
        m_dashTimer = 2.0f * charge;
        m_player->field_0x18 = m_player->fn_800796DC() * (850.0f * charge + 150.0f);
        m_player->field_0x240->PlaySound(0xD);
        fn_8034DF48(1, m_player->field_0x54);
        m_player->m_status.Reset(PlayerStatus::UpFollowsGround);
        m_state = 2;
    }
}

void SpinDash::fn_8008ED8C(float dt) {
    if (m_player->m_status.Test(PlayerStatus::HasInput)) {
        UnkRotation3 rot = m_player->m_rotation;
        fn_80093AF8(m_player, 2.0f * dt);
        m_player->field_0x18 = RotateY(m_player->field_0x18, -rot.y);
        m_player->field_0x18 = RotateX(m_player->field_0x18, -rot.x);
        m_player->field_0x18 = RotateZ(m_player->field_0x18, -rot.z);
        m_player->field_0x18 = RotateZ(m_player->field_0x18, m_player->m_rotation.z);
        m_player->field_0x18 = RotateX(m_player->field_0x18, m_player->m_rotation.x);
        m_player->field_0x18 = RotateY(m_player->field_0x18, m_player->m_rotation.y);
        /* Matching workaround: nothing reads this copy, and the statement is inferred. The original
         * ends the branch with a call of the player pointer's operator-> whose result it does not
         * use: USA (GUPE8P) 0x8008EED0, and 0x395AC8 in the PS2 release (SLUS-21261) and 0x8008E54C
         * in the RC1 prototype (disc ID GUPP8P). A copy of the rotation leaves this call when its
         * loads are dropped, as in StoneStatue::UpdateBody (0x800DCBF4), where only y is read. A
         * call of an inline member of the player would leave the same. Revisit if the original's
         * statement is found. */
        rot = m_player->m_rotation;
    } else {
        fn_80093BA0(m_player, m_player->field_0x18, 2.0f * dt);
    }

    if (Dot(m_player->field_0x18, m_player->field_0x1C8) >= 0.0f) {
        PlayerBase *player = m_player.get();
        Vector3 proj(player->field_0x1C8 * Dot(player->field_0x18, player->field_0x1C8));
        m_player->field_0x18 -= proj;
    }

    float speedSq = m_player->field_0x18.LengthSquared();
    m_dashTimer -= dt;
    if (m_dashTimer <= 0.0f || speedSq < 22500.0f) {
        if (fn_800A9E1C(m_player) && fn_8008EC04()) {
            fn_8008ECDC();
            m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
        } else {
            m_player->field_0x18 = m_player->field_0x18.Normalized() * 150.0f;
            m_dashTimer = 0.0f;
        }
    }
}

void SpinDash::fn_8008ED2C() {
    fn_800A2D54(m_player->field_0x23C, s_minRadius - MetersToUnits(0.01f));
    m_player->m_status.Set(PlayerStatus::BehaviorAttack);
    fn_80077950(m_player->field_0x234, 5);
}

void SpinDash::fn_8008ECDC() {
    fn_800A2D30(m_player->field_0x23C);
    m_player->m_status.Reset(PlayerStatus::BehaviorAttack);
    fn_8007792C(m_player->field_0x234);
}

bool SpinDash::fn_8008EC40(bool lower) {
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

bool SpinDash::fn_8008EC04() {
    return fn_80096D3C(m_player, 2.0f * m_savedRadius - m_player->m_radius);
}

#if !defined(VERSION_GUPE8P)
bool SpinDash::fn_8008EDB4() {
    return fn_80096FF0(m_player, 2.0f * m_savedRadius - m_player->m_radius);
}
#endif

void SpinDash::fn_80076CA4() {}

Behavior *SpinDash::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new SpinDash(player);
}

} // namespace Behavior
} // namespace Player

/* The record's second function, an empty function (only blr). Parameter and void return follow
 * UnkBehaviorRecord_80521CC8::field_0x4. */
extern "C" void fn_8008EBB4(const boost::shared_ptr<Player::PlayerBase> &) {}

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0DB4 = {
    Player::Behavior::SpinDash::Create, fn_8008EBB4, 0};
