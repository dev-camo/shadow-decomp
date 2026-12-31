/* Enemy (file name inferred from RTTI class name Enemy and companion Enemy*Func base tables): enemy
 * collision data, kind names, sound helpers, movement and steering, and
 * default Enemy*Func base instances/implementations. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * Preconditions:
 * - GetEnemyCollisionData requires a live ResourceManager and a collision file index.
 * - GetEnemyKindName indexes the name table without checking the kind.
 * - One-shot sounds use AudioManager. PlayLoopSound registers loops with AudioLoopManager.
 *   Positional sounds require m_charInfo. Positional loops keep a pointer to its position.
 * - The movement and search methods require the character info and the components they
 *   use. CheckNearestPlayer requires a live PlayerManager. GetRandomPositionNearHome
 *   requires a non-null output pointer. */
#include "Game/Enemy/Enemy.h"

#include "Game/Math/AdjustAngle.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Enemy/EnemyCtrlFunc.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Enemy/EnemyMoveFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemySetFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"
#include "Game/System/Singleton.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/Math/Random.h"
#include "Game/Math/Geometry.h"
#include "Game/Math/NearZero.h"
#include "Game/Collision/RangeDesc.h"

static const u32 DEFAULT_COLLISION_FLAGS = 0x202;
const u32 g_enemyCollisionFlags[2] = {DEFAULT_COLLISION_FLAGS, 0};

static const char *s_enemyNames[16] = {
    "GUN_SOLDIER",  "GUN_BEETLE",   "GUN_BIGFOOT",       "GUN_ROBOT", "BK_GIANT", "BK_SOLDIER",
    "BK_WINGLARGE", "BK_WINGSMALL", "BK_WORM",           "BK_LARVA",  "BK_CHAOS", "BK_NINJA",
    "EGG_PAWN",     "EGG_PIERROT",  "EGG_SHADOWANDROID", 0,
};

#include "Game/Player/PlayerManager.h"
#include <cmath>

using SonicteamUSA::System::Range::RangeDesc;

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
    m_desiredRotation.x = angles.x;
    m_desiredRotation.y = angles.y;
    m_desiredRotation.z = 0.0f;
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
        m_display->SetRootMotionEnabled(true);
    } else if (IsNearZero(dir)) {
        m_display->SetRootMotionEnabled(false);
    } else {
        float dot = Dot(dir.Normalized(), RotateY(Vector3(0.0f, 0.0f, -1.0f), GetRotation().y));
        if (dot < 0.0f) {
            dot = 0.2f;
        }
        m_display->SetRootMotionScale(dot);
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

void Enemy::PlaySound(int id, bool positional) {
    if (positional) {
        AudioManager::Instance()->Play(id, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(id, 0, 0);
    }
}

void Enemy::PlayLimitedSound(int id, bool positional) {
    if (positional) {
        AudioManager::Instance()->Play(id, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(id, 0, 0);
    }
}

void Enemy::PlayVoice(int id, bool positional) {
    const u32 stageFrame = g_gameState.clock.stageFrameCount;
    if (m_lastVoiceFrame == stageFrame - m_creationFrame) {
        return;
    }

    m_lastVoiceFrame = stageFrame - m_creationFrame;
    if (positional) {
        AudioManager::Instance()->Play(id, &m_charInfo->m_position, 0, SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(id, 0, 0);
    }
}

AudioLoopHandle Enemy::PlayLoopSound(u16 id, bool positional) {
    if (positional) {
        return PlayLoopFollowingByTable(id, &m_charInfo->m_position, this);
    }
    return PlayLoop(id, this);
}

const char *GetEnemyKindName(EnemyKind kind) {
    return s_enemyNames[kind];
}

const RangeDesc *GetEnemyCollisionData(int key, int index) {
    RangeDesc *ranges = static_cast<RangeDesc *>(ResourceManager::Instance()->GetData(key, index));
    if (ranges) {
        for (RangeDesc *range = ranges; range->shape.data; ++range) {
            range->flags = DEFAULT_COLLISION_FLAGS;
        }
    }
    return ranges;
}

EnemyParaFunc g_defaultEnemyParaFunc;
EnemyStatFunc g_defaultEnemyStatFunc;
EnemyDispFunc g_defaultEnemyDispFunc;
EnemyMoveFunc g_defaultEnemyMoveFunc;
EnemyCtrlFunc g_defaultEnemyCtrlFunc;
EnemySetFunc g_defaultEnemySetFunc;
