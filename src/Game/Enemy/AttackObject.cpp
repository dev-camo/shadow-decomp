/* AttackObject and FlyingObject (classes described in AttackObject.h). File name inferred from
 * the classes. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callbacks it hands to the collision object's attack object are boost::function objects built
 * with boost::bind(&AttackObject::method, this, _1); their manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Enemy/AttackObject.h"
#include "Game/Common/CharInfo.h"
#include "Game/GameState/GameState.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResult;

AttackObject::AttackObject(const AttackObjectParams &params) : m_params(params) {
    if (m_params.lifetime < 0.0f) {
        m_params.lifetime = 1.0f / 60.0f;
    }
    m_elapsedTime = 0.0f;
    m_finished = false;
    m_position = m_previousPosition = m_params.position;
    m_rotation = field_0x28 = m_params.rotation;
    field_0x71 = 0;
    field_0x72 = 0;
    field_0x74 = 0;

    if (m_params.ranges) {
        m_colli = CharaColliManagerSingleton::Instance()->Create(
            m_params.ranges, m_position, m_rotation, m_params.rotateOrder, m_params.cullingGroup, 0,
            g_noOwner);

        if (m_colli) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                CharaColliManagerSingleton::Instance()->CreateAttack(m_colli);

            if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
                attack->SetAttack(m_params.strength, m_params.damage, m_params.kindFlags,
                                  AttackCallback(boost::bind(&AttackObject::OnHitBefore, this, _1)),
                                  AttackCallback(boost::bind(&AttackObject::OnHitAfter, this, _1)));

                if (m_params.defense != ATTACK_LEVEL_6) {
                    attack->SetDamageCallback(
                        m_params.defense,
                        AttackCallback(boost::bind(&AttackObject::OnDamage, this, _1)));
                }
            }
        }
    }
}

AttackObject::~AttackObject() {
    ReleaseCollision();
}

void AttackObject::ReleaseCollision() {
    if (m_colli) {
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
    }
}

void AttackObject::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = (param.m_point - m_position).Normalized();
    OnHitTarget(param);
}

void AttackObject::OnHitAfter(AttackCallbackParam &param) {}

void AttackObject::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
    OnHitByAttack(param);
}

bool AttackObject::CheckLandCollision() {
    bool hit = false;
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    Line segment(m_previousPosition, m_position);
    CollisionResult *node = collisionManager->FindNearestHit(&segment, COLLISION_QUERY_LAND,
                                                             CULLING_GROUP_ENEMY_ATTACK, 0, 0);

    if (node) {
        /* The hit is read before GetRangeFlags is called, as in the original (USA (GUPE8P)
         * 0x80198E30). */
        CollisionDetail *detail = node->GetDetail();

        hit = OnHitLand(detail, node->GetRangeFlags());
        delete node;
    }
    return hit;
}

void AttackObject::UpdateLifetime() {
    // Lifetime uses character time. The displacement uses the time step passed to Move.
    m_elapsedTime += g_gameState.frameTime.character.time;
    if (m_elapsedTime > m_params.lifetime) {
        FinishAttack();
    }
}

void AttackObject::FinishAttack() {
    MarkFinished();
}

void FlyingObject::Move(float dt) {
    UpdateLifetime();
    if (m_flight.field_0x14 >= 0) {
        BeforeMove();
    }
    m_previousPosition = m_position;

    Vector3 move(0.0f, 0.0f, dt * -GetSpeed());
    move = RotateZ(move, m_rotation.z);
    move = RotateX(move, m_rotation.x);
    move = RotateY(move, m_rotation.y);
    m_position += move;

    if (m_flight.fallSpeed != 0.0f) {
        m_position.y -= m_flight.fallSpeed * dt;
    }
    if (m_flight.flags & FlyingObjectParams::CHECK_LAND) {
        CheckLandCollision();
    }
    if (m_colli) {
        m_colli->SetPosition(m_position);
        m_colli->SetRotation(m_rotation);
    }
}
