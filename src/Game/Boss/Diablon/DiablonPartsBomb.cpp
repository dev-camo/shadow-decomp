/* The Boss::Diablon::Parts::Bomb part (behaviour in the class comment). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The two callbacks of the attack object are boost::function objects built with
 * boost::bind(&Bomb::..., this, _1); their manager, invoker and copy functions come from the boost
 * headers. */
#include "Game/Boss/Diablon/DiablonPartsBomb.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Common/CharInfo.h"
#include "Game/Boss/Diablon/DiablonEffect.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/MinMax.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* The radius at which UpdateMatrix leaves the matrix unscaled, and the radius that the bomb starts
 * with and grows from (names inferred from their uses). */
static const float s_baseRadius = MetersToUnits(6.0f);
static const float s_startRadius = MetersToUnits(6.0f);

namespace Boss {
namespace Diablon {
namespace Parts {

Bomb::Bomb(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix)
    : PartsBase(parent, "Bomb", diablon) {
    m_position = GetTranslation(matrix);
    m_radius = s_startRadius;
    m_state = STATE_START;
}

Bomb::~Bomb() {
    StopEffect();
}

void Bomb::Update(float dt) {
    switch (m_state) {
    case STATE_START:
        StartEffect();
        StartGroundEffect();
        m_state++;
        break;
    case STATE_EXPLODE:
        Explode();
        m_state++;
        break;
    case STATE_GROWING: {
        const DiablonParams *params = m_diablon->m_params;

        m_radius += dt * (params->bombMaxRadius - s_startRadius) / params->bombGrowDuration;
        m_radius = Min(m_radius, params->bombMaxRadius);
        break;
    }
    case STATE_STOP:
        StopEffect();
        m_state++;
        break;
    case STATE_FINISHED:
        m_finished = 1;
        return;
    }

    UpdateMatrix();
    UpdateColli();
}

void Bomb::OnAction(const Action &action) {
    switch (action.m_type) {
    case Action::TYPE_BOMB_EXPLODE:
        if (m_state < STATE_EXPLODE) {
            m_state = STATE_EXPLODE;
        }
        break;
    case Action::TYPE_BOMB_END:
        if (m_state < STATE_STOP) {
            m_state = STATE_STOP;
        }
        break;
    }
}

void Bomb::StartEffect() {
    m_effect = m_diablon->m_effect->RequestEffect(&m_matrix, DIABLON_EFFECT_EBALL);
    m_sound = PlayLoopFollowing(SE_ZE051_CHARGING_LP, &m_diablon->m_position, this);
}

void Bomb::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }

    m_sound.Stop();
}

void Bomb::UpdateMatrix() {
    float scale = m_radius / s_baseRadius;
    m_matrix = Matrix34::Translation(m_position);
    m_matrix.Scale(scale, scale, scale);
}

void Bomb::StartGroundEffect() {
    boost::weak_ptr< ::Effect::System::EffectElement> weakEffect;
    boost::shared_ptr< ::Effect::System::EffectElement> effect;

    weakEffect = m_diablon->m_effect->RequestEffect(DIABLON_EFFECT_EBALL_RING);
    effect = weakEffect.lock();

    if (effect) {
        Matrix34 matrix(Matrix34::Translation(Vector3(m_position.x, 0.0f, m_position.z)));
        effect->SetBaseMatrix(matrix);
    }
}

void Bomb::Explode() {
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();

    m_colli = manager->CreateSphere(g_zeroVector, 0.0f, 0x40000, CULLING_GROUP_ENEMY_ATTACK, 0,
                                    m_diablon, g_zeroVector);

    if (m_colli) {
        m_colli->SetWantsHitInfo(true);
        m_attack = manager->CreateAttack(m_colli);

        boost::shared_ptr<CharaColliAttack> attack(m_attack.lock());

        if (attack) {
            attack->SetAttack(ATTACK_LEVEL_4, 1.0f, ATTACK_KIND_LASER,
                              AttackCallback(boost::bind(&Bomb::OnHitBefore, this, _1)),
                              AttackCallback(boost::bind(&Bomb::OnHitAfter, this, _1)));
            attack->m_owner = m_diablon;
        }
    }

    m_sound.Stop();
    AudioManager::Instance()->Play(SE_ZE052_ELECEXPL, &m_diablon->m_position, 0,
                                   SE_OPTION_POSITION);
    Vibration::StartWithPos(7, &m_diablon->m_position, Vibration::PAD_ALL);
}

void Bomb::UpdateColli() {
    if (m_colli) {
        m_colli->SetPosition(m_position);
        m_colli->SetSize(m_radius, 0.0f, 0.0f, -2);
    }
}

void Bomb::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = (param.m_point - m_diablon->m_position).Normalized();
    param.m_speed = 1.0f;
    param.m_damage = 1.0f;
}

void Bomb::OnHitAfter(AttackCallbackParam &param) {}

PartsBase *CreateBomb(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                      Matrix34 *matrix) {
    return new Bomb(parent, diablon, matrix);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
