/* EnemyMoveCommon (RTTI name) and collision helpers; original filename unknown. */
#include "Game/EnemyMoveCommon.h"
#include "Game/Enemy.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/EnemyDispFunc.h"
#include "Game/GameState.h"
#include "Game/NearZero.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionResultList;

bool fn_801A61D0(const UnkProbeFilterRecord *record);
unsigned int fn_801A609C(const Vector3 *position, float *height, Vector3 *normal, int flags,
                         int group);

bool fn_801A61D0(const UnkProbeFilterRecord *record) {
    return (record->flags & 0x1AB3) != 0;
}

unsigned int fn_801A609C(const Vector3 *position, float *height, Vector3 *normal, int flags,
                         int group) {
    Vector3 end(position->x, position->y - 10000.0f, position->z);
    Line segment(*position, end);
    CollisionResultList *hits =
        ProbeWorldSingleton::Instance()->fn_80021FE4(&segment, flags, group, fn_801A61D0, 0);
    unsigned int result = 0;
    if (hits != 0 && hits->Size() > 0) {
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); ++it) {
            UnkProbeHit_8001E9BC *hit = it.node->GetHit();
            if (hit != 0 && hit->GetKind() != PROBE_HIT_INSIDE) {
                if (height != 0) {
                    *height = hit->GetPoint().y;
                }
                if (normal != 0) {
                    *normal = hit->GetFaceNormal();
                }
                result = it.node->GetRangeFlags();
                break;
            }
        }
        delete hits;
    }
    return result;
}

void Unk801A5E50::fn_801A5EA8(const Vector3 &position) {
    field_0x14.Clear();
    bool touched = false;
    Vector3 difference = position - m_enemy->m_display->fn_8019B3DC();
    Matrix34 *matrix = m_enemy->m_display->fn_8019448C(m_enemy->m_parameter->GetCenterNodeId());
    if (matrix != 0) {
        m_sphere.m_center = GetTranslation(matrix) + difference;
    } else {
        m_sphere.m_center = m_enemy->GetPosition();
        m_sphere.m_center.y += m_enemy->m_parameter->GetDimensions()->wallSphereOffsetY;
    }
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    CollisionResultList *hits = world->fn_80021CA4(&m_sphere, 1, CULLING_GROUP_ALL, 0, 0, 0);
    if (hits != 0) {
        fn_8001E9F8(hits);
        for (UnkProbeIterator_80027374 it(hits->Begin()); it != hits->End(); ++it) {
            UnkProbeHit_8001E9BC *hit = it.node->GetHit();
            if (hit != 0) {
                Vector3 normal = hit->GetFaceNormal();
                if (normal.y < 0.5f) {
                    Vector3 displacement =
                        world->fn_8001E858(hit, &m_sphere.m_center, m_sphere.m_radius);
                    displacement.y = 0.0f;
                    field_0x14 += displacement;
                    touched = true;
                }
            }
        }
        delete hits;
    }
    field_0x20.Set(touched);
}

Unk801A5E50::Unk801A5E50() {
    field_0x14.Set(0.0f, 0.0f, 0.0f);
    field_0x20.Reset(false);
}

void Unk801A5E50::fn_801A5DF0(Enemy *enemy) {
    SetEnemy(enemy);
    m_sphere.m_center = m_enemy->GetPosition();
    m_sphere.m_radius = m_enemy->m_parameter->GetDimensions()->radius;
}

EnemyMoveCommon::EnemyMoveCommon() {
    field_0x8.fn_801A5DF0(m_enemy);
    field_0x2C = m_enemy->GetPosition();
    field_0x38 = 0.0f;
    field_0x3C = -999999.0f;
    field_0x4C = 15;
    Vector3 up(0.0f, 1.0f, 0.0f);
    field_0x40 = up;
    field_0x5C = true;
    field_0x5D = false;
    field_0x5E = false;
    field_0x5F = false;
    field_0x60 = false;
}

void EnemyMoveCommon::fn_8019B438() {
    field_0x2C = m_enemy->GetPosition();
    fn_8019B43C(0.0f);
}

const Vector3 &Unk801A5E50::fn_801A5CB4() const {
    return field_0x14;
}

void EnemyMoveCommon::fn_8019B43C(float delta) {
    if (fn_8019B450()) {
        const Vector3 &currentPosition = m_enemy->GetPosition();
        m_enemy->m_boundary.SetMoveCenter(currentPosition);
    }
    if (field_0x5D) {
        m_enemy->GetMovementDelta() += fn_801A54E8(delta);
    }
    Vector3 movement = m_enemy->GetMovementDelta() + m_enemy->m_display->fn_8019B3BC();
    field_0x2C = m_enemy->GetPosition() + movement;
    if (!m_enemy->m_boundary.IsInMoveRange(field_0x2C)) {
        Vector3 fromOrigin = field_0x2C - m_enemy->GetHomePosition();
        fromOrigin.y = 0.0f;
        fromOrigin.Normalize();
        fromOrigin *= m_enemy->GetMoveRange();
        field_0x2C.x = fromOrigin.x + m_enemy->GetHomePosition().x;
        field_0x2C.z = fromOrigin.z + m_enemy->GetHomePosition().z;
        movement.x = field_0x2C.x - m_enemy->GetPosition().x;
        movement.z = field_0x2C.z - m_enemy->GetPosition().z;
    }
    float distanceSquared = movement.LengthSquared();
    if (field_0x5C) {
        int mode;
        if (field_0x8.fn_801A5758() || !IsOnGround() || distanceSquared > 0.5f) {
            mode = 2;
        } else if (distanceSquared > 0.1f) {
            mode = 1;
        } else {
            mode = 0;
        }
        unsigned int phase = g_gameState.clock.stageFrameCount + m_enemy->m_registrationId;
        if (mode == 2 || (mode == 1 && (phase & 1) != 0) || (mode == 0 && (phase & 15) == 0)) {
            field_0x8.fn_801A5EA8(field_0x2C);
            movement += field_0x8.fn_801A5CB4();
        }
    }
    movement.y -= delta * m_enemy->m_parameter->fn_8019B4E0();
    Vector3 probePosition = m_enemy->GetPosition() + movement;
    probePosition.y += m_enemy->m_parameter->GetDimensions()->groundProbeOffsetY;
    Vector3 position = probePosition;
    probePosition.y += 10.0f;
    field_0x3C = -999999.0f;
    unsigned int flags =
        fn_801A609C(&probePosition, &field_0x3C, &field_0x40, 3, CULLING_GROUP_GROUND_SEARCH);
    if (flags != 0) {
        float groundHeight = field_0x3C;
        position.y = position.y > groundHeight ? position.y : groundHeight;
    } else if (!fn_8019B450()) {
        position.x = m_enemy->GetPosition().x;
        position.z = m_enemy->GetPosition().z;
        probePosition = position;
        field_0x3C = -999999.0f;
        flags =
            fn_801A609C(&probePosition, &field_0x3C, &field_0x40, 3, CULLING_GROUP_GROUND_SEARCH);
        if (flags != 0) {
            float groundHeight = field_0x3C;
            position.y = position.y > groundHeight ? position.y : groundHeight;
        }
    }
    field_0x38 = position.y - field_0x3C;
    position.y -= m_enemy->m_parameter->GetDimensions()->groundProbeOffsetY;
    if ((flags & 0x20) != 0) {
        field_0x60 = true;
        if (field_0x38 < 5.0f) {
            field_0x5F = true;
        } else {
            field_0x5F = false;
        }
    } else {
        field_0x60 = false;
        field_0x5F = false;
    }
    if (flags != 0) {
        field_0x4C = flags >> 28;
    } else {
        field_0x4C = 15;
    }
    field_0x2C = position;
    if (!m_enemy->m_status->fn_8017B83C()->Test(10)) {
        m_enemy->GetPosition() = field_0x2C;
    }
    m_enemy->m_display->fn_8017F234(1);
}

bool EnemyMoveCommon::IsOnGround() {
    return field_0x38 < 5.0f;
}

bool Unk801A5E50::fn_801A5758() const {
    return field_0x20.GetCurrent();
}

bool EnemyMoveCommon::fn_8019B448() {
    return field_0x8.fn_801A5758();
}

void EnemyMoveCommon::fn_8019B460() {
    field_0x5D = true;
    field_0x5E = true;
    Vector3 direction(
        0.0f, 0.0f,
        m_enemy->m_status->GetDamageDirection() == EnemyStatFunc::DAMAGE_FRONT ? 1.0f : -1.0f);
    field_0x50 = direction;
    field_0x50 = RotateY(field_0x50, m_enemy->GetRotation().y);
    field_0x50 *= m_enemy->m_parameter->fn_8019B4F0()[0];
    field_0x50.y = m_enemy->m_parameter->fn_8019B4E0() * m_enemy->m_parameter->fn_8019B4F0()[1];
}

Vector3 EnemyMoveCommon::fn_801A54E8(float delta) {
    const Vector3 &scaled = field_0x50 * delta;
    Vector3 result;
    result = scaled;

    float vertical = field_0x50.y - delta * m_enemy->m_parameter->fn_8019B4E0();
    field_0x50.y = vertical;
    if (vertical < 0.0f) {
        field_0x50.y = 0.0f;
    }
    if (!field_0x5E && field_0x38 < 0.1f) {
        if ((field_0x50.x *= 0.001f) < 0.0001f) {
            field_0x50.x = 0.0f;
        }
        if ((field_0x50.z *= 0.001f) < 0.0001f) {
            field_0x50.z = 0.0f;
        }
    }
    if (IsZero(field_0x50.LengthSquared())) {
        field_0x5D = false;
    }
    field_0x5E = false;
    return result;
}
