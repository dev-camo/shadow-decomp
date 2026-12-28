/* Enemy (file name inferred from RTTI class name Enemy and companion Enemy*Func base tables): enemy
 * resource-table patcher, enemy-type name lookup, sound helpers, movement/steering helpers, and
 * default Enemy*Func base instances/implementations. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * Preconditions:
 * - fn_8019A890: ResourceManager::Instance() must return a valid resource manager; when
 * ResourceManager::GetData returns non-null, the buffer must be a 16-byte-record array terminated
 * by a record with word 0x4 == 0.
 * - fn_8019A8F4: index must be in [0, 15] (s_enemyNames is indexed unchecked).
 * - fn_8019A908, fn_8019A954, fn_8019A9DC, fn_8019AA40: enemy must be non-null; when flag is true,
 *   enemy->m_charInfo must be non-null (and for fn_8019A908, stay alive while the sound handle is
 *   active); AudioManager::Instance() must return non-null.
 * - The movement and search methods require the character info and the components they
 *   use. CheckNearestPlayer requires a live PlayerManager. GetRandomPositionNearHome
 *   requires a non-null output pointer. */
#include "Game/Enemy.h"

#include "Game/AdjustAngle.h"
#include "Game/AngleConversion.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/Singleton.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/AudioLoopHandle.h"
#include "Game/AudioManager.h"
#include "Game/EnemyManager.h"
#include "Game/Random.h"
#include "Game/Geometry.h"
#include "Game/NearZero.h"
#include "layout_check.h"

struct UnkEnemyResourceEntry_8019A890 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u32 field_0x8;
    /* 0xC */ u32 field_0xC;
};
CHECK_SIZEOF(UnkEnemyResourceEntry_8019A890, 0x10);

const u32 g_unk_805F56D0[2] = {0x202, 0};

static const char *s_enemyNames[16] = {
    "GUN_SOLDIER",  "GUN_BEETLE",   "GUN_BIGFOOT",       "GUN_ROBOT", "BK_GIANT", "BK_SOLDIER",
    "BK_WINGLARGE", "BK_WINGSMALL", "BK_WORM",           "BK_LARVA",  "BK_CHAOS", "BK_NINJA",
    "EGG_PAWN",     "EGG_PIERROT",  "EGG_SHADOWANDROID", 0,
};

#include "Game/PlayerManager.h"
#include <cmath>

float Enemy::GetHorizontalDistance(const Vector3 &target) {
    Vector3 diff(GetPosition());
    diff -= target;
    diff.y = 0.0f;
    return diff.Length();
}

float Enemy::GetDistance(const Vector3 &point) {
    Vector3 diff(GetPosition());
    diff -= point;
    return diff.Length();
}

float Enemy::GetDistanceSquared(const Vector3 &point) {
    Vector3 diff(GetPosition());
    diff -= point;
    return diff.LengthSquared();
}

float Enemy::GetDirectionYaw(const Vector3 &direction) const {
    return std::atan2(direction.x, direction.z);
}

float Enemy::GetYawDifference(const Vector3 &direction) {
    float angle = GetDirectionYaw(direction);
    return NormalizeAngle(GetRotation().y - angle);
}

void Enemy::SetDesiredRotation(const Angle3 &rotation) {
    Matrix34 mtx;
    //! @bug The original rotates an uninitialized matrix before transforming the forward
    //! vector. Portable builds start with the identity matrix.
#ifndef SHADOW_MATCHING
    mtx.SetIdentity();
#endif
    Vector3 forward(0.0f, 0.0f, -1.0f);
    RotateMatrix(&mtx, &rotation, ROTATE_ORDER_ZXY);
    forward = mtx * forward;
    m_rotatedForward = forward;
    m_desiredRotation = rotation;
}

void Enemy::SetDesiredDirection(const Vector3 &direction) {
    Angle2 angles = ForwardToAngles(direction);
    m_desiredRotation.Set(angles.x, angles.y, 0.0f);
}

void Enemy::GetRandomPositionNearHome(Vector3 *out, float range) const {
    float maxRange = GetMoveRange();
    if (0.0f < range && range < maxRange) {
        maxRange = range;
    }
    Vector3 offset(0.0f, 0.0f, RandomRange(0.0f, maxRange));
    *out = GetHomePosition();
    *out += RotateY(offset, RandomRange(0.0f, ToRadians(360.0f)));
}

bool Enemy::CheckNearestPlayer() {
    boost::weak_ptr<CharInfo> nearest = PlayerManager::Instance()->GetNearestPlayer(&GetPosition());
    boost::shared_ptr<CharInfo> locked = nearest.lock();
    if (locked && IsInBoundary(locked->m_position)) {
        m_nearestPlayer = nearest;
        return true;
    }
    m_nearestPlayer = nearest;
    return false;
}

float Enemy::GetDestinationDistance() {
    return GetHorizontalDistance(GetDestination());
}

bool Enemy::MoveToDestination() {
    if (GetDestinationDistance() < 10.0f) {
        return true;
    }
    Vector3 dir = GetDestination() - GetPosition();
    dir.y = 0.0f;
    SetDesiredDirection(dir);
    if (TurnToDesiredYaw()) {
        float dt = GetDeltaTime();
        float speed = m_parameter->GetMoveSpeed();
        float step = speed * dt;
        float dist = dir.Length();
        if (step > dist) {
            step = dist;
        }
        dir.Normalize();
        dir *= step;
        GetMovementDelta() += dir;
        m_display->fn_8017F234(true);
    } else if (IsNearZero(dir)) {
        m_display->fn_8017F234(false);
    } else {
        float dot = Dot(dir.Normalized(), RotateY(Vector3(0.0f, 0.0f, -1.0f), GetRotation().y));
        if (dot < 0.0f) {
            dot = 0.2f;
        }
        m_display->fn_80188E0C(dot);
    }
    return false;
}

bool Enemy::TurnToDesiredYaw() {
    float dt = GetDeltaTime();
    float turnSpeed = m_parameter->GetTurnSpeed();
    float maxStep = turnSpeed * dt;
    float halfDiff = std::fabs(0.5f * NormalizeAngle(m_desiredRotation.y - GetRotation().y));
    float step = maxStep < halfDiff ? maxStep : halfDiff;
    float minStep = DegreesToRadians(1.0f);
    float turnStep = step > minStep ? step : minStep;
    float newY = AdjustAngle(m_desiredRotation.y, GetRotation().y, turnStep);
    GetRotation().y = newY;
    float tol = DegreesToRadians(1.0f);
    if (std::fabs(m_desiredRotation.y - GetRotation().y) < tol) {
        return true;
    }
    return false;
}

Vector3 Enemy::GetRandomPositionAround(const Vector3 &center, float range) {
    float len = RandomRange(0.5f * range, range);
    Vector3 offset(0.0f, 0.0f, len);
    float angle = RandomRange(0.0f, DegreesToRadians(360.0f));
    offset = center + RotateY(offset, angle);
    if (!m_boundary.IsInMoveRange(offset)) {
        Vector3 diff = offset - GetHomePosition();
        diff.y = 0.0f;
        diff.Normalize();
        diff *= GetMoveRange() - 1.0f;
        offset.x = diff.x + GetHomePosition().x;
        offset.z = diff.z + GetHomePosition().z;
    }
    return offset;
}

void Enemy::SetAlpha(float alpha) {
    m_alpha = alpha;
}

void Enemy::SetCameraTransparency(float value, int cameraIndex) {
    m_cameraTransparency = value;
    // A nonnegative index must be below 32 in C++. PowerPC slw uses the low six bits
    // of the count and shifts out the entire word for counts from 32 to 63.
    if (cameraIndex >= 0) {
        m_cameraTransparencyMask |= 1u << cameraIndex;
    } else {
        m_cameraTransparencyMask = 0;
    }
}

extern "C" void fn_8019AA40(Enemy *enemy, int id, bool flag) {
    if (flag) {
        AudioManager::Instance()->Play(id, &enemy->m_charInfo->m_position, 0, SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(id, 0, 0);
    }
}

extern "C" void fn_8019A9DC(Enemy *enemy, int id, bool flag) {
    if (flag) {
        AudioManager::Instance()->Play(id, &enemy->m_charInfo->m_position, 0, SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(id, 0, 0);
    }
}

extern "C" void fn_8019A954(Enemy *enemy, int id, bool flag) {
    u32 frame = g_gameState.clock.stageFrameCount;
    if (enemy->field_0xFC != frame - enemy->field_0x2C) {
        enemy->field_0xFC = frame - enemy->field_0x2C;
        if (flag) {
            AudioManager::Instance()->Play(id, &enemy->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(id, 0, 0);
        }
    }
}

extern "C" AudioLoopHandle fn_8019A908(Enemy *enemy, u16 id, bool flag) {
    if (flag) {
        return PlayLoopFollowingByTable(id, &enemy->m_charInfo->m_position, enemy);
    }
    return PlayLoop(id, enemy);
}

extern "C" const char *fn_8019A8F4(int index) {
    return s_enemyNames[index];
}

extern "C" void *fn_8019A890(int key, int index) {
    UnkEnemyResourceEntry_8019A890 *entries = static_cast<UnkEnemyResourceEntry_8019A890 *>(
        ResourceManager::Instance()->GetData(key, index));
    if (entries != 0) {
        UnkEnemyResourceEntry_8019A890 *entry = entries;
        while (entry->field_0x4 != 0) {
            entry->field_0x8 = 0x202;
            ++entry;
        }
    }
    return entries;
}

EnemyParaFunc lbl_805EF6E8;
EnemyStatFunc lbl_805EF6EC;
EnemyDispFunc lbl_80580F78;
EnemyMoveFunc lbl_805EF6F0;
EnemyCtrlFunc lbl_80580F88;
EnemySetFunc lbl_805EF6F4;
