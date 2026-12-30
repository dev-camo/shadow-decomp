/* File name inferred from the RTTI name Boss::Diablon::Parts::Beam. */
#include "Game/DiablonPartsBeam.h"
#include "Game/AngleConversion.h"
#include "Game/BossEffectId.h"
#include "Game/DiablonEffect.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include <cmath>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The model's length at scale 1 and the length up to which the beam grows (names inferred). */
static const float s_baseLength = MetersToUnits(10.0f);
static const float s_maxLength = MetersToUnits(300.0f);

namespace Boss {
namespace Diablon {
namespace Parts {

Beam::Beam(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix)
    : PartsBase(parent, "Beam", diablon), m_sourceMatrix(matrix) {
    m_targetPosition = GetTranslation(m_sourceMatrix);
    m_length = 0.0f;
    m_elapsed = 0.0f;
    m_aimDelay = m_diablon->m_params->beamAimDelay;
    m_state = STATE_START;
}

Beam::~Beam() {
    if (!m_beamEffect.expired()) {
        m_beamEffect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    if (!m_chargeEffect.expired()) {
        m_chargeEffect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    if (!m_hitEffect.expired()) {
        m_hitEffect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
}

void Beam::Update(float dt) {
    m_position = GetTranslation(m_sourceMatrix);
    if (m_aimDelay > 0.0f) {
        m_aimDelay -= dt;
        if (m_aimDelay <= 0.0f) {
            UpdateTargetPosition();
        }
    }

    switch (m_state) {
    case STATE_START:
        StartChargeEffect();
        m_state++;
        break;
    case STATE_WAITING:
        break;
    case STATE_AIM:
        if (m_aimDelay > 0.0f) {
            UpdateTargetPosition();
            m_aimDelay = 0.0f;
        }
        Aim();
        m_state++;
        break;
    case STATE_FIRE:
        StartBeam();
        m_state++;
        /* Fall through: the first sweep happens in the firing update. */
    case STATE_SWEEP: {
        m_length += s_maxLength * dt / 0.35f;
        m_length = Min(m_length, s_maxLength);

        const DiablonParams *params = m_diablon->m_params;
        float angle = DegreesToRadians(dt * params->beamSweepAngleDeg / params->beamSweepDuration);
        Matrix34 rotation = AxisAngleToMatrix(m_axis, angle);
        m_direction = rotation * m_direction;

        Vector3 position;
        Vector3 hitNormal;
        if (Probe(position, hitNormal)) {
            UpdateHitEffect(position, hitNormal);
        } else {
            StopHitEffect();
        }

        m_elapsed += dt;
        if (m_elapsed >= m_diablon->m_params->beamSweepDuration) {
            m_state = STATE_STOP;
        }
        break;
    }
    case STATE_STOP:
        StopChargeEffect();
        StopHitEffect();
        if (!m_beamEffect.expired()) {
            m_beamEffect.lock()->RequestStop();
            m_beamEffect.reset();
        }
        m_state++;
        break;
    case STATE_FINISHED:
        m_finished = 1;
        return;
    }

    UpdateMatrix();
    ApplyAttack();
}

void Beam::OnAction(const Action &action) {
    switch (action.m_type) {
    case Action::TYPE_BEAM_AIM:
        if (m_state < STATE_AIM) {
            m_state = STATE_AIM;
        }
        break;
    case Action::TYPE_BEAM_END:
        if (m_state < STATE_STOP) {
            m_state = STATE_STOP;
        }
        break;
    }
}

void Beam::StartBeam() {
    m_beamEffect = m_diablon->m_effect->RequestEffect(&m_matrix, DIABLON_EFFECT_BEAM);
    CreateAttack();
    AudioManager::Instance()->Play(SE_ZE049_ELECSHOT, &m_diablon->m_position, 0,
                                   SE_OPTION_POSITION);
}

void Beam::UpdateMatrix() {
    m_matrix = Matrix34::Translation(m_position);

    Angle3 angles = ZAxisToRotation(&m_direction);
    m_matrix.RotateY(angles.y);
    m_matrix.RotateX(angles.x);
    m_matrix.Scale(1.0f, 1.0f, m_length / s_baseLength);
}

void Beam::UpdateTargetPosition() {
    boost::shared_ptr<CharInfo> target(m_diablon->m_target.lock());
    if (target.get() != 0) {
        m_targetPosition = target->m_position;
    } else {
        m_targetPosition = *m_sourceMatrix * Vector3(0.0f, 0.0f, 1.0f);
    }
}

void Beam::Aim() {
    Vector3 offset(m_targetPosition - m_position);
    m_direction.x = 0.0f;
    m_direction.y = offset.y;
    offset.y = 0.0f;
    m_direction.z = -offset.Length();
    m_direction.Normalize();

    float limit = DegreesToRadians(m_diablon->m_params->beamMaxPitchDeg);
    float cosine = std::cos(limit);
    if (-m_direction.z < cosine) {
        m_direction.z = -cosine;
        float sign = m_direction.y > 0.0f ? 1.0f : -1.0f;
        m_direction.y = sign * std::sin(limit);
        m_direction.Normalize();
    }

    m_direction = RotateY(m_direction, m_diablon->m_rotation.y);
    Vector3 side(Cross(m_direction, Vector3(0.0f, 1.0f, 0.0f)));
    m_axis = Cross(side, m_direction);
    m_axis.Normalize();

    Matrix34 rotation =
        AxisAngleToMatrix(m_axis, ToRadians(-m_diablon->m_params->beamSweepAngleDeg / 2.0f));
    m_direction = rotation * m_direction;
}

bool Beam::Probe(Vector3 &position, Vector3 &hitNormal) {
    Line segment(m_position, m_position + m_direction * m_length);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_ENEMY_ATTACK, 0, 0);
    if (hits != 0) {
        CollisionDetail *detail = hits->GetFirst()->GetDetail();
        position = detail->GetPoint();
        hitNormal = detail->GetNormal();
        float distance = (position - m_position).Length();
        if (m_length > distance) {
            m_length = distance;
        }
        delete hits;
        return true;
    }
    return false;
}

void Beam::CreateAttack() {
    m_attack = boost::shared_ptr<CharaColliAttack>(new CharaColliAttack);
    if (m_attack.get() != 0) {
        m_attack->SetAttack(ATTACK_LEVEL_4, 1.0f, ATTACK_KIND_LASER,
                            AttackCallback(boost::bind(&Beam::OnHitBefore, this, _1)),
                            AttackCallback(boost::bind(&Beam::OnHitAfter, this, _1)));
        m_attack->m_owner = m_diablon;
    }
}

void Beam::ApplyAttack() {
    if (m_attack.get() != 0) {
        Line segment(m_position, m_position + m_direction * m_length);
        CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
        CharaColliManager *manager = CharaColliManagerSingleton::Instance();
        CollisionResultList *hits = collisionManager->FindHits(&segment, COLLISION_QUERY_ALL,
                                                               CULLING_GROUP_ENEMY_ATTACK, 0, 0);
        if (hits != 0) {
            CollisionResultIterator iterator(hits->Begin());
            while (iterator != hits->End()) {
                CollisionResult *result = *iterator;
                manager->RunAttackCallbacks(m_attack, result, 0);
                iterator++;
            }
            delete hits;
        }
    }
}

void Beam::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_direction;
    param.m_speed = 1.0f;
    param.m_damage = 1.0f;
}

void Beam::OnHitAfter(AttackCallbackParam &param) {}

void Beam::StartChargeEffect() {
    m_chargeEffect = m_diablon->m_effect->RequestEffect(m_sourceMatrix, DIABLON_EFFECT_EBEAM);
    AudioManager::Instance()->Play(SE_ZE048_CHARGING, &m_diablon->m_position, 0,
                                   SE_OPTION_POSITION);
}

void Beam::StopChargeEffect() {
    if (!m_chargeEffect.expired()) {
        m_chargeEffect.lock()->RequestStop();
        m_chargeEffect.reset();
    }
}

void Beam::UpdateHitEffect(const Vector3 &position, const Vector3 &hitNormal) {
    if (m_hitEffect.expired()) {
        m_hitEffect = m_diablon->m_effect->RequestEffect(DIABLON_EFFECT_BEAM_HIT);
    }
    if (!m_hitEffect.expired()) {
        boost::shared_ptr< ::Effect::System::EffectElement> effect(m_hitEffect.lock());
        effect->SetBasePosition(position);
    }
}

void Beam::StopHitEffect() {
    if (!m_hitEffect.expired()) {
        m_hitEffect.lock()->RequestStop();
        m_hitEffect.reset();
    }
}

PartsBase *CreateBeam(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                      Matrix34 *matrix) {
    return new Beam(parent, diablon, matrix);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
