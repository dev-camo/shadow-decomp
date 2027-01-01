/* The Boss::Diablon::Parts::Barrier part (behaviour in the class comment). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callback of the attack object is a boost::function object built with
 * boost::bind(&Barrier::OnDamage, this, _1); its manager, invoker and copy functions come from the
 * boost headers. */
#include "Game/Boss/Diablon/DiablonPartsBarrier.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Common/CharInfo.h"
#include "Game/Boss/Diablon/DiablonEffect.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* The radius of the base collision sphere and the vertical offset added to *m_matrixSrc's
 * translation (names inferred from their uses). */
static const float s_baseRadius = MetersToUnits(4.0f);
static const float s_yOffset = MetersToUnits(1.5f);

namespace Boss {
namespace Diablon {
namespace Parts {

Barrier::Barrier(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix)
    : PartsBase(parent, "Barrier", diablon) {
    m_matrixSrc = matrix;
    //! @bug CreateCollision calls UpdateCollision before m_scale is set and before the first
    //! Update populates m_position, leaving its position and radius uninitialised until
    //! activation. Portable builds start both at zero.
#ifndef SHADOW_MATCHING
    m_position.Clear();
    m_scale = 0.0f;
#endif
    CreateCollision();
    m_hitDir = Vector3(0.0f, 1.0f, 0.0f);
    m_effectTimer = 0.0f;
    m_state = STATE_DISABLE;
    m_scale = 0.0f;
}

Barrier::~Barrier() {
    DestroyCollision();
    if (!m_effect.expired()) {
        m_effect.lock()->Deactivate();
    }
}

void Barrier::Update(float dt) {
    m_position = GetTranslation(m_matrixSrc);
    m_position.y += s_yOffset;

    switch (m_state) {
    case STATE_DISABLE:
        m_diablon->m_flags.Reset(Diablon::FLAG_BARRIER_ACTIVE);
        m_colli->Disable(-1);
        m_scale = 0.0f;
        m_state++;
        break;
    case STATE_IDLE:
        if (m_diablon->m_flags.Test(Diablon::FLAG_BARRIER_REQUESTED)) {
            m_state = STATE_DELAY;
            m_delayTimer = m_diablon->m_params->barrierDelay;
        }
        break;
    case STATE_DELAY:
        m_delayTimer -= dt;
        if (m_delayTimer <= 0.0f) {
            m_state++;
        }
        break;
    case STATE_ENABLE:
        m_diablon->m_flags.Set(Diablon::FLAG_BARRIER_ACTIVE);
        m_colli->Enable(-1);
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
        if (!m_diablon->m_flags.Test(Diablon::FLAG_BARRIER_REQUESTED)) {
            m_state = STATE_DISABLE;
        }
        break;
    }

    if (m_diablon->m_flags.Test(Diablon::FLAG_BARRIER_ACTIVE)) {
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
    m_matrix = Matrix34::Translation(m_position);
    Angle2 angles;
    angles = ForwardToAngles(m_hitDir);
    m_matrix.RotateY(angles.y);
    m_matrix.RotateX(angles.x);
    m_matrix.Scale(m_scale, m_scale, m_scale);
}

void Barrier::UpdateCollision() {
    if (m_colli) {
        m_colli->SetPosition(m_position);
        m_colli->SetSize(m_scale * s_baseRadius, 0.0f, 0.0f, -2);
    }
}

void Barrier::CreateCollision() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    if (m_colli) {
        DestroyCollision();
    }

    Vector3 pos;
    //! @bug Vector3's default constructor leaves pos uninitialised before CreateSphere creates the
    //! collision sphere. Portable builds start pos at zero.
#ifndef SHADOW_MATCHING
    pos.Clear();
#endif
    m_colli = manager->CreateSphere(pos, s_baseRadius, 0x202, CULLING_GROUP_BOSS, 0, m_diablon,
                                    g_zeroVector);
    m_colli->SetWantsHitInfo(true);

    m_attack = manager->CreateAttack(m_colli);
    boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());
    if (attack) {
        attack->SetDamageCallback(ATTACK_LEVEL_1,
                                  AttackCallback(boost::bind(&Barrier::OnDamage, this, _1)));
    }

    UpdateCollision();
}

void Barrier::DestroyCollision() {
    if (m_colli) {
        m_colli.reset();
    }
}

void Barrier::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    m_effectTimer = 0.25f;
    m_hitDir = (m_position - param.m_point).Normalized();
    UpdateMatrix();
    if (m_effect.expired()) {
        m_effect = m_diablon->m_effect->RequestEffect(&m_matrix, DIABLON_EFFECT_BARRIER);
    }
    m_diablon->m_flags.Set(Diablon::FLAG_BARRIER_HIT);
    AudioManager::Instance()->Play(SE_ZE064_SHIELDING, &m_diablon->m_position, 0,
                                   SE_OPTION_POSITION);
}

PartsBase *CreateBarrier(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                         Matrix34 *matrix) {
    return new Barrier(parent, diablon, matrix);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
