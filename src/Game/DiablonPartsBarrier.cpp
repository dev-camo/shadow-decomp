/* The Boss::Diablon::Parts::Barrier part (behaviour in the class comment). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callback of the attack object is a boost::function object built with
 * boost::bind(&Barrier::OnAttack, this, _1); its manager, invoker and copy functions come from the
 * boost headers. */
#include "Game/DiablonPartsBarrier.h"
#include "Game/CharInfo.h"
#include "Game/DiablonEffect.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* Base collision sphere radius (40.0f) and vertical offset added to *m_matrixSrc's translation
 * (15.0f) (names inferred from their uses).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the original type of these
 * variables. The original sets them with a start-up function in .ctors (USA 0x802E96EC), and the
 * shared stand-in reproduces that function; plain float initialisers would place the values in
 * initialised data instead. Revisit when the original wrapper type is found. */
static UnkStartupFloat_800E2570 s_baseRadius(40.0f);
static UnkStartupFloat_800E2570 s_yOffset(15.0f);

namespace Boss {
namespace Diablon {
namespace Parts {

Barrier::Barrier(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                 Fn8040Matrix34 *matrix)
    : PartsBase(parent, "Barrier", diablon) {
    m_matrixSrc = matrix;
    CreateCollision();
    m_hitDir = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    m_effectTimer = 0.0f;
    m_state = STATE_DISABLE;
    m_scale = 0.0f;
}

Barrier::~Barrier() {
    DestroyCollision();
    if (!m_effect.expired()) {
        m_effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
}

void Barrier::Update(float dt) {
    m_position = fn_8040FB08(m_matrixSrc);
    m_position.y += s_yOffset.value;

    switch (m_state) {
    case STATE_DISABLE:
        m_diablon->field_0x88.Clear(2);
        m_probe->UnkSlot2(-1);
        m_scale = 0.0f;
        m_state++;
        break;
    case STATE_IDLE:
        if (m_diablon->field_0x88.Test(3)) {
            m_state = STATE_DELAY;
            m_delayTimer = m_diablon->m_params->field_0x08;
        }
        break;
    case STATE_DELAY:
        m_delayTimer -= dt;
        if (m_delayTimer <= 0.0f) {
            m_state++;
        }
        break;
    case STATE_ENABLE:
        m_diablon->field_0x88.Set(2);
        m_probe->UnkSlot1(-1);
        m_scale = 0.01f;
        m_state++;
        break;
    case STATE_GROWING:
        m_scale += dt / 0.5f;
        if (m_scale >= 1.0f) {
            m_scale = 1.0f;
            m_state++;
        }
    case STATE_ACTIVE:
        if (!m_diablon->field_0x88.Test(3)) {
            m_state = STATE_DISABLE;
        }
        break;
    }

    if (m_diablon->field_0x88.Test(2)) {
        UpdateCollision();
    }

    UpdateEffect(dt);
}

void Barrier::UpdateEffect(float dt) {
    if (!m_effect.expired()) {
        UpdateMatrix();
        m_effectTimer -= dt;
        if (m_effectTimer <= 0.0f) {
            m_effectTimer = 0.0f;
            m_effect.lock()->RequestStop();
            m_effect.reset();
        }
    }
}

void Barrier::UpdateMatrix() {
    m_matrix = fn_8040B034(m_position);
    Fn8040Vector2 angles = fn_8040F760(m_hitDir);
    fn_8040B848(&m_matrix, angles.y);
    fn_8040B884(&m_matrix, angles.x);
    fn_8040B720(&m_matrix, m_scale, m_scale, m_scale);
}

void Barrier::UpdateCollision() {
    if (m_probe.get() != 0) {
        m_probe->SetPosition(&m_position);
        m_probe->SetSize(m_scale * s_baseRadius.value, -2, 0.0f, 0.0f);
    }
}

void Barrier::CreateCollision() {
    UnkWorld_80021B08 *world = WorldSingleton::Instance();

    if (m_probe.get() != 0) {
        DestroyCollision();
    }

    Fn8040Vector3 pos;
    m_probe = fn_800C7EA8(world, &pos, s_baseRadius.value, 0x202, 4, 0, m_diablon, &lbl_805E07A0);
    m_probe->SetField0x2C(1);

    m_attack = fn_800C4374(world, m_probe);
    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());
    if (attack.get() != 0) {
        attack->fn_80096B64(1, AttackCallback(boost::bind(&Barrier::OnAttack, this, _1)));
    }

    UpdateCollision();
}

void Barrier::DestroyCollision() {
    if (m_probe.get() != 0) {
        m_probe.reset();
    }
}

void Barrier::OnAttack(AttackCallbackParam &param) {
    param.field_0x54 = 5;
    m_effectTimer = 0.25f;
    m_hitDir = fn_8040CEE8(m_position - param.field_0x18);
    UpdateMatrix();
    if (m_effect.expired()) {
        m_effect = m_diablon->m_effect->fn_802DC998(&m_matrix, 10);
    }
    m_diablon->field_0x88.Set(5);
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E40, &m_diablon->m_position, 0,
                1);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" Boss::Diablon::Parts::PartsBase *
fn_802E8938(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix) {
    return new Boss::Diablon::Parts::Barrier(parent, diablon, matrix);
}
