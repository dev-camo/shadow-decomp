/* EnemyMoveCommon is the original RTTI name. The file and helper names are inferred. */
#include "Game/Enemy/EnemyMoveCommon.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/NearZero.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

namespace {

enum WallCheckRate { CHECK_EVERY_16_FRAMES, CHECK_EVERY_OTHER_FRAME, CHECK_EVERY_FRAME };

} // namespace

bool FilterEnemyGround(const CollisionFilterRecord *record) {
    return (record->flags & 0x1AB3) != 0;
}

/* Take the first hit that did not start inside the range. Leave the outputs alone on a miss. */
unsigned int FindEnemyGround(const Vector3 *position, float *height, Vector3 *normal, int flags,
                             int group) {
    Vector3 end(position->x, position->y - 10000.0f, position->z);
    Line segment(*position, end);
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, flags, group, FilterEnemyGround, 0);
    unsigned int result = 0;
    if (hits && hits->Size() > 0) {
        for (CollisionResultIterator it(hits->Begin()); it != hits->End(); ++it) {
            CollisionDetail *detail = (*it)->GetDetail();
            if (detail && detail->GetKind() != COLLISION_HIT_INSIDE) {
                if (height) {
                    *height = detail->GetPoint().y;
                }
                if (normal) {
                    *normal = detail->GetFaceNormal();
                }
                result = (*it)->GetRangeFlags();
                break;
            }
        }
        delete hits;
    }
    return result;
}

void EnemyWallProbe::Update(const Vector3 &nextPosition) {
    m_displacement.Clear();
    bool touched = false;
    Vector3 difference = nextPosition - m_enemy->m_display->GetModelPosition();
    Matrix34 *matrix = m_enemy->m_display->GetNodeMatrix(m_enemy->m_parameter->GetCenterNodeId());
    if (matrix) {
        m_sphere.center = GetTranslation(matrix) + difference;
    } else {
        // Without the node the game uses the current position, before the move.
        m_sphere.center = m_enemy->GetPosition();
        m_sphere.center.y += m_enemy->m_parameter->GetDimensions()->wallSphereOffsetY;
    }
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    CollisionResultList *hits =
        collisionManager->FindHits(&m_sphere, COLLISION_QUERY_LAND, CULLING_GROUP_ALL, 0, 0, 0);
    if (hits) {
        RemoveSharedEdgeHits(hits);
        for (CollisionResultIterator it(hits->Begin()); it != hits->End(); ++it) {
            CollisionDetail *detail = (*it)->GetDetail();
            if (detail) {
                Vector3 normal = detail->GetFaceNormal();
                if (normal.y < 0.5f) {
                    Vector3 displacement = collisionManager->GetPushOutVector(
                        detail, &m_sphere.center, m_sphere.radius);
                    displacement.y = 0.0f;
                    m_displacement += displacement;
                    touched = true;
                }
            }
        }
        delete hits;
    }
    m_contact.Set(touched);
}

EnemyWallProbe::EnemyWallProbe() {
    m_displacement.Set(0.0f, 0.0f, 0.0f);
    m_contact.Reset(false);
}

void EnemyWallProbe::Setup(Enemy *enemy) {
    SetEnemy(enemy);
    m_sphere.center = m_enemy->GetPosition();
    m_sphere.radius = m_enemy->m_parameter->GetDimensions()->radius;
}

EnemyMoveCommon::EnemyMoveCommon() {
    m_wallProbe.Setup(m_enemy);
    m_nextPosition = m_enemy->GetPosition();
    m_heightAboveGround = 0.0f;
    m_groundHeight = -999999.0f;
    m_groundKind = 15;
    const Vector3 up(0.0f, 1.0f, 0.0f);
    m_groundNormal = up;
    m_wallCheckEnabled = true;
    m_knockbackActive = false;
    m_firstKnockbackFrame = false;
    m_onDeadlyGround = false;
    m_overDeadlyGround = false;
}

void EnemyMoveCommon::SetupMovement() {
    m_nextPosition = m_enemy->GetPosition();
    UpdateMovement(0.0f);
}

const Vector3 &EnemyWallProbe::GetDisplacement() const {
    return m_displacement;
}

void EnemyMoveCommon::UpdateMovement(float deltaTime) {
    if (IsFlyer()) {
        const Vector3 &currentPosition = m_enemy->GetPosition();
        m_enemy->m_boundary.SetMoveCenter(currentPosition);
    }
    if (m_knockbackActive) {
        m_enemy->GetMovementDelta() += UpdateKnockback(deltaTime);
    }
    Vector3 movement = m_enemy->GetMovementDelta() + m_enemy->m_display->GetRootMotionDelta();
    m_nextPosition = m_enemy->GetPosition() + movement;
    if (!m_enemy->m_boundary.IsInMoveRange(m_nextPosition)) {
        Vector3 fromOrigin = m_nextPosition - m_enemy->GetHomePosition();
        fromOrigin.y = 0.0f;
        fromOrigin.Normalize();
        fromOrigin *= m_enemy->GetMoveRange();
        m_nextPosition.x = fromOrigin.x + m_enemy->GetHomePosition().x;
        m_nextPosition.z = fromOrigin.z + m_enemy->GetHomePosition().z;
        movement.x = m_nextPosition.x - m_enemy->GetPosition().x;
        movement.z = m_nextPosition.z - m_enemy->GetPosition().z;
    }
    float distanceSquared = movement.LengthSquared();
    if (m_wallCheckEnabled) {
        WallCheckRate checkRate;
        if (m_wallProbe.IsTouchingWall() || !IsOnGround() || distanceSquared > 0.5f) {
            checkRate = CHECK_EVERY_FRAME;
        } else if (distanceSquared > 0.1f) {
            checkRate = CHECK_EVERY_OTHER_FRAME;
        } else {
            checkRate = CHECK_EVERY_16_FRAMES;
        }
        // Stagger the less frequent checks by registration ID.
        const unsigned int phase = g_gameState.clock.stageFrameCount + m_enemy->m_registrationId;
        if (checkRate == CHECK_EVERY_FRAME ||
            (checkRate == CHECK_EVERY_OTHER_FRAME && (phase & 1) != 0) ||
            (checkRate == CHECK_EVERY_16_FRAMES && (phase & 15) == 0)) {
            m_wallProbe.Update(m_nextPosition);
            movement += m_wallProbe.GetDisplacement();
        }
    }
    movement.y -= deltaTime * m_enemy->m_parameter->GetGravity();
    Vector3 probePosition = m_enemy->GetPosition() + movement;
    probePosition.y += m_enemy->m_parameter->GetDimensions()->groundProbeOffsetY;
    Vector3 position = probePosition;
    probePosition.y += 10.0f;
    m_groundHeight = -999999.0f;
    unsigned int flags = FindEnemyGround(&probePosition, &m_groundHeight, &m_groundNormal,
                                         COLLISION_QUERY_ALL, CULLING_GROUP_GROUND_SEARCH);
    if (flags != 0) {
        float groundHeight = m_groundHeight;
        position.y = position.y > groundHeight ? position.y : groundHeight;
    } else if (!IsFlyer()) {
        // Retry at the original XZ without the extra ten units of height.
        position.x = m_enemy->GetPosition().x;
        position.z = m_enemy->GetPosition().z;
        probePosition = position;
        m_groundHeight = -999999.0f;
        flags = FindEnemyGround(&probePosition, &m_groundHeight, &m_groundNormal,
                                COLLISION_QUERY_ALL, CULLING_GROUP_GROUND_SEARCH);
        if (flags != 0) {
            float groundHeight = m_groundHeight;
            position.y = position.y > groundHeight ? position.y : groundHeight;
        }
    }
    m_heightAboveGround = position.y - m_groundHeight;
    position.y -= m_enemy->m_parameter->GetDimensions()->groundProbeOffsetY;
    if ((flags & 0x20) != 0) {
        m_overDeadlyGround = true;
        if (m_heightAboveGround < 5.0f) {
            m_onDeadlyGround = true;
        } else {
            m_onDeadlyGround = false;
        }
    } else {
        m_overDeadlyGround = false;
        m_onDeadlyGround = false;
    }
    if (flags != 0) {
        m_groundKind = flags >> 28;
    } else {
        m_groundKind = 15;
    }
    m_nextPosition = position;
    if (!m_enemy->m_status->GetStatusFlags()->Test(EnemyStatFunc::BIT_WARP_WAIT)) {
        m_enemy->GetPosition() = m_nextPosition;
    }
    m_enemy->m_display->SetRootMotionEnabled(true);
}

bool EnemyMoveCommon::IsOnGround() {
    return m_heightAboveGround < 5.0f;
}

bool EnemyWallProbe::IsTouchingWall() const {
    return m_contact.GetCurrent();
}

bool EnemyMoveCommon::IsTouchingWall() {
    return m_wallProbe.IsTouchingWall();
}

void EnemyMoveCommon::StartKnockback() {
    m_knockbackActive = true;
    m_firstKnockbackFrame = true;
    Vector3 direction(
        0.0f, 0.0f,
        m_enemy->m_status->GetDamageDirection() == EnemyStatFunc::DAMAGE_FRONT ? 1.0f : -1.0f);
    m_knockbackVelocity = direction;
    m_knockbackVelocity = RotateY(m_knockbackVelocity, m_enemy->GetRotation().y);
    m_knockbackVelocity *= m_enemy->m_parameter->GetKnockbackParams()->speed;
    m_knockbackVelocity.y = m_enemy->m_parameter->GetGravity() *
                            m_enemy->m_parameter->GetKnockbackParams()->verticalScale;
}

Vector3 EnemyMoveCommon::UpdateKnockback(float deltaTime) {
    Vector3 displacement;
    displacement = m_knockbackVelocity * deltaTime;

    float vertical = m_knockbackVelocity.y - deltaTime * m_enemy->m_parameter->GetGravity();
    m_knockbackVelocity.y = vertical;
    if (vertical < 0.0f) {
        m_knockbackVelocity.y = 0.0f;
    }
    if (!m_firstKnockbackFrame && m_heightAboveGround < 0.1f) {
        // The cutoff is signed. Negative components always go to zero here.
        if ((m_knockbackVelocity.x *= 0.001f) < 0.0001f) {
            m_knockbackVelocity.x = 0.0f;
        }
        if ((m_knockbackVelocity.z *= 0.001f) < 0.0001f) {
            m_knockbackVelocity.z = 0.0f;
        }
    }
    if (IsZero(m_knockbackVelocity.LengthSquared())) {
        m_knockbackActive = false;
    }
    m_firstKnockbackFrame = false;
    return displacement;
}
