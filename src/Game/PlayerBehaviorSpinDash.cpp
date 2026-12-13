/* Player::Behavior::SpinDash (class name from RTTI): spin-dash behaviour. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PlayerBehaviorSpinDash.h"
#include "Game/CharCommand.h"
#include "Game/EffectElement.h"
#include "Game/Player.h"
#include "Game/PlayerAttack.h"
#include "Game/PlayerBehaviorLanding.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_8040_vector_types.h"

#if !defined(VERSION_GUPE8P)
/* Japan (GUPJ8P) 0x80096FF0 / PAL (GUPP8P) 0x8009702C: overhead clearance helper used by
 * SpinDash's stuck-check path (signature and bool return inferred from SpinDash::fn_8008EDB4). */
extern "C" bool fn_80096FF0(const boost::shared_ptr<Player::PlayerBase> &player, float arg1);
#endif

namespace Player {
namespace Behavior {

static const char *s_name = "SpinDash";

/* Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializers
 * in __sinit_PlayerBehaviorSpinDash_cpp (USA (GUPE8P) 0x8008F7B4) and .ctors entry (0x804A9CD4),
 * placing s_minHeight (2.0f) and s_heightStep (0.25f) (and s_stuckDist = 0.5f in Japan (GUPJ8P)
 * and PAL (GUPP8P)) in .sbss instead of folding them into .sdata2. Revisit when the original
 * startup initializer expression is identified. */
static const float s_minHeight = UnkStartupFloat_800E2570(2.0f).value;
static const float s_heightStep = UnkStartupFloat_800E2570(0.25f).value;
#if !defined(VERSION_GUPE8P)
static const float s_stuckDist = UnkStartupFloat_800E2570(0.5f).value;
#endif

/* Upper limit on the parallel velocity component when transitioning to Fall (USA (GUPE8P)
 * .sdata:0x805E4484; name inferred). */
static float s_maxAirSpeed = 270.0f;

SpinDash::SpinDash(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0x12) {}

SpinDash::~SpinDash() {}

bool SpinDash::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void SpinDash::fn_802EB4B8(int, const InitializeArgs &) {
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x3E);
    m_player->field_0xA0.Set(1);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
    m_player->field_0x230->fn_8006CB7C(0xC, 5.0f);
    fn_8040CE60(&m_player->field_0x18);
    m_savedHeight = m_player->field_0x274;
    m_chargeTimer = 0.0f;
#if !defined(VERSION_GUPE8P)
    m_stuckTimer = 0.0f;
#endif
    m_state = 0;
    m_released = false;
    m_sound = m_player->field_0x240->fn_80305C50(0xC, this);
    m_effect =
        fn_800A2794(m_player->field_0x23C, &m_player->m_position, &m_player->m_rotation, 0x31F);
}

void SpinDash::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x3E);
    m_player->field_0xA0.Reset(1);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 9);
    m_player->SetField0x274(m_savedHeight);
    fn_8008ECDC();
    m_sound.fn_801D455C();
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

void SpinDash::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x107:
        m_released = true;
        m_sound.fn_801D455C();
        command->m_flags |= 0x2;
        break;
    case 0x104:
        if (!fn_8008EC04()) {
            command->m_flags |= 0x2;
        }
        break;
    case 0x113:
        if (!fn_8008EC04()) {
            m_player->field_0x240->fn_80305CA8(0);
            command->m_flags |= 0x2;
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

    fn_80079720(m_player.get());
    fn_8009728C(m_player, 0);

    if (!m_effect.expired()) {
        boost::shared_ptr< ::Effect::System::EffectElement> effect = m_effect.lock();
        UnkMotionRecord_800AAB74 *motion = m_player->field_0x230->fn_800AA760(0);
        fn_80425E68(effect.get(), *motion->field_0x0);
        if (m_player->fn_80073A20()) {
            effect->SetFlags(::Effect::System::ELEMENT_FLAG_8);
        } else {
            effect->ClearFlags(::Effect::System::ELEMENT_FLAG_8);
        }
    }

    if (m_state == 2) {
        Fn8040Vector3 perp;
        Fn8040Vector3 parallel;
        fn_8040F990(&parallel, &perp, m_player->field_0x18, m_player->field_0x1C8);
        if (fn_8040CF2C(parallel) > fn_8040CF2C(perp) && fn_8008EC04()) {
            if (fn_8040CF2C(parallel) > s_maxAirSpeed * s_maxAirSpeed) {
                parallel = fn_8040CEE8(parallel) * s_maxAirSpeed;
                m_player->field_0x18 = parallel + perp;
            }
            m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
            return;
        }
#if !defined(VERSION_GUPE8P)
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B) &&
            fn_8040D180(&m_player->m_position, &m_player->field_0xD0) < s_stuckDist * s_stuckDist) {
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

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        m_player->field_0xA0.Set(1);
    } else {
        m_player->field_0xA0.Reset(1);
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
        fn_80076CA8(m_player->field_0xA8.field_0x0, 9);
        fn_8008ED2C();
        m_dashTimer = 2.0f * charge;
        m_player->field_0x18 = fn_800796DC(m_player.get()) * (850.0f * charge + 150.0f);
        m_player->field_0x240->fn_80305CA8(0xD);
        fn_8034DF48(1, m_player->field_0x54);
        fn_80076CC8(m_player->field_0xA8.field_0x0, 0x3E);
        m_state = 2;
    }
}

void SpinDash::fn_8008ED8C(float dt) {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
        UnkRotation3 rot = m_player->m_rotation;
        fn_80093AF8(m_player, 2.0f * dt);
        m_player->field_0x18 = fn_8040D0AC(m_player->field_0x18, -rot.y);
        m_player->field_0x18 = fn_8040D118(m_player->field_0x18, -rot.x);
        m_player->field_0x18 = fn_8040D044(m_player->field_0x18, -rot.z);
        m_player->field_0x18 = fn_8040D044(m_player->field_0x18, m_player->m_rotation.z);
        m_player->field_0x18 = fn_8040D118(m_player->field_0x18, m_player->m_rotation.x);
        m_player->field_0x18 = fn_8040D0AC(m_player->field_0x18, m_player->m_rotation.y);
    } else {
        fn_80093BA0(m_player, m_player->field_0x18, 2.0f * dt);
    }

    if (fn_8040CF90(m_player->field_0x18, m_player->field_0x1C8) >= 0.0f) {
        PlayerBase *player = m_player.get();
        Fn8040Vector3 proj(player->field_0x1C8 *
                           fn_8040CF90(player->field_0x18, player->field_0x1C8));
        SubtractVector(&m_player->field_0x18, proj);
    }

    float speedSq = fn_8040CF2C(m_player->field_0x18);
    m_dashTimer -= dt;
    if (m_dashTimer <= 0.0f || speedSq < 22500.0f) {
        if (fn_800A9E1C(m_player) && fn_8008EC04()) {
            fn_8008ECDC();
            m_player->field_0x22C->fn_800A7F14(InitializeArgsGround(false));
        } else {
            m_player->field_0x18 = fn_8040CEE8(m_player->field_0x18) * 150.0f;
            m_dashTimer = 0.0f;
        }
    }
}

void SpinDash::fn_8008ED2C() {
    fn_800A2D54(m_player->field_0x23C, s_minHeight - 0.01f * 10.0f);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x35);
    fn_80077950(m_player->field_0x234, 5);
}

void SpinDash::fn_8008ECDC() {
    fn_800A2D30(m_player->field_0x23C);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x35);
    fn_8007792C(m_player->field_0x234);
}

bool SpinDash::fn_8008EC40(bool lower) {
    bool reached = false;
    float height = m_player->field_0x274;
    if (lower) {
        height -= s_heightStep;
        if (height <= s_minHeight) {
            height = s_minHeight;
            reached = true;
        }
    } else {
        height += s_heightStep;
        if (height >= m_savedHeight) {
            height = m_savedHeight;
            reached = true;
        }
    }
    m_player->SetField0x274(height);
    return reached;
}

bool SpinDash::fn_8008EC04() {
    return fn_80096D3C(m_player, 2.0f * m_savedHeight - m_player->field_0x274);
}

#if !defined(VERSION_GUPE8P)
bool SpinDash::fn_8008EDB4() {
    return fn_80096FF0(m_player, 2.0f * m_savedHeight - m_player->field_0x274);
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
