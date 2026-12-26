/* Functions that move and turn the player and look for the ground below (file name inferred from
 * the contents; it stands between PlayerBehaviorWallJump.cpp and PlayerCharaColliMove.cpp in the
 * alphabetical link order). */
#include "Game/PlayerCalc.h"
#include "Game/CameraModeUser.h"
#include "Game/GroundRecord.h"
#include "Game/MetersToUnits.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerCharaColli.h"
#include "Game/SharedConstants.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/SafeAcos.h"
#include "Game/fn_8004962C.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <cmath>
#include <dolphin/types.h>

using Sonicteam::System::Geometry::Line;

namespace {

/* How strongly the velocity decays (IntegrateDampedMotion): in the air across and along the up
 * vector, during an attack in the air, on the ground, and while sliding or in a spin dash. */
float s_airDamping = 3.0f;
float s_fallDamping = 1.0f;
float s_airAttackDamping = 10.0f;
float s_groundDamping = 20.0f;
float s_slidingDamping = 1.0f;
/* In degrees. */
float s_standStillMaxSlope = 30.0f;
/* In units a second. */
float s_turnMinSpeed = 10.0f;

/* A player who falls at the speed s_landingSpeed is landing from this distance on. */
const float s_landingDistance = MetersToUnits(1.5f);
const float s_landingSpeed = MetersToUnits(10.0f);

} // namespace

extern "C" void fn_80094070(void) {}

Vector3 GetCameraForward(const boost::shared_ptr<Player::PlayerBase> &player) {
    if (player->GetUserID() != -1) {
        UnkManager_80009548 *mgr = UnkManager_80009548::Instance();
        Vector3 dir = mgr->GetDirection(player->GetUserID());
        dir.Normalize();
        Vector3 right = Cross(player->m_normal, dir);
        return Cross(right, player->m_normal).Normalized();
    }
    return player->GetForward();
}

Vector3 RotateByCamera(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &vector) {
    UnkManager_80009548 *mgr = UnkManager_80009548::Instance();
    s32 camIdx = player->GetUserID();
    if (camIdx == -1) {
        camIdx = 0;
    }
    if (player->GetCategory() == CharInfo::CATEGORY_NPC) {
        camIdx = 0;
    }
    Vector3 dir = mgr->GetDirection(camIdx);
    dir.Normalize();
    if (fn_8000A950(dir.LengthSquared())) {
        dir = Vector3(0.0f, 0.0f, -1.0f);
    }
    float angle;
    if (player->m_abilities.Test(Player::PlayerAbility::StickToGround)) {
        Matrix34 inv = player->m_normalMatrix.Inverse();
        dir = inv * dir;
        float offset = 180.0f * (lbl_805FAD38 / 180.0f);
        angle = std::atan2(dir.x, dir.z) - offset;
    } else {
        Matrix34 inv = player->m_upMatrix.Inverse();
        dir = inv * dir;
        float offset = 180.0f * (lbl_805FAD38 / 180.0f);
        angle = std::atan2(dir.x, dir.z) - offset;
    }
    return RotateY(vector, angle);
}

UnkRotation3 GetFacingRotation(const boost::shared_ptr<Player::PlayerBase> &player,
                               const Vector3 &forward, const Vector3 &up) {
    Matrix34 inverse = player->m_upMatrix.Inverse();
    Vector3 localForward = inverse * forward;
    Vector3 localUp = inverse * up;
    return ForwardUpToRotationZXY(localForward, localUp);
}

RelativeDirection GetRelativeDirection(const boost::shared_ptr<Player::PlayerBase> &player,
                                       const Vector3 &direction) {
    Vector3 forward = player->GetForward();
    if (Dot(forward, direction) > 0.707f) {
        return DIRECTION_FRONT;
    }
    if (Dot(forward, direction) < -0.707f) {
        return DIRECTION_BACK;
    }
    Vector3 right = Cross(forward, player->m_normal).Normalized();
    if (Dot(direction, right) > 0.0f) {
        return DIRECTION_RIGHT;
    }
    return DIRECTION_LEFT;
}

void TurnToDirection(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &direction,
                     float rate) {
    Vector3 localDir = player->m_normalMatrix.Inverse() * direction;
    float pitch;
    float yaw;
    GetAngleXY(localDir, &pitch, &yaw);
    float offset = 180.0f * (lbl_805FAD38 / 180.0f);
    yaw += offset;
    if (rate > 1.0f) {
        rate = 1.0f;
    }
    player->m_rotation.y = LerpAngle(player->m_rotation.y, yaw, rate);
}

void TurnToMoveDirection(const boost::shared_ptr<Player::PlayerBase> &player, float rate) {
    Vector3 dir;
    if (player->m_status.Test(Player::PlayerStatus::HasInput)) {
        dir = player->m_inputVector;
    } else {
        fn_8040F990(NULL, &dir, player->m_velocity, player->m_normal);
        if (dir.LengthSquared() < s_turnMinSpeed * s_turnMinSpeed) {
            return;
        }
    }
    TurnToDirection(player, dir, rate);
}

void IntegrateDampedMotion(Vector3 *position, Vector3 *velocity, const Vector3 &acceleration,
                           float damping, float dt) {
    if (damping <= 0.0f) {
        *position = (*position + *velocity * dt) + ((acceleration * dt) * dt) * 0.5f;
        *velocity = *velocity + acceleration * dt;
    } else {
        float decay = 1.0f / powf(2.7182817f, damping * dt);
        float invDamping = 1.0f / damping;
        *position =
            (*position + (acceleration * invDamping) * dt) +
            (((*velocity * damping - acceleration) * invDamping) * invDamping) * (1.0f - decay);
        *velocity = acceleration * invDamping + (*velocity - acceleration * invDamping) * decay;
    }
}

UnkObject_800938C8::UnkObject_800938C8() {}

UnkObject_800938C8::~UnkObject_800938C8() {}

void IntegratePlayerMotion(Vector3 *position, Vector3 *velocity, const Vector3 &acceleration,
                           const Vector3 &up, const Player::PlayerStatusFlags &status, float dt) {
    if (status.Test(Player::PlayerStatus::Sliding) || status.Test(Player::PlayerStatus::SpinDash)) {
        IntegrateDampedMotion(position, velocity, acceleration, s_slidingDamping, dt);
    } else if (status.Test(Player::PlayerStatus::OnGround)) {
        IntegrateDampedMotion(position, velocity, acceleration, s_groundDamping, dt);
    } else if (status.Test(Player::PlayerStatus::AirAttack)) {
        IntegrateDampedMotion(position, velocity, acceleration, s_airAttackDamping, dt);
    } else {
        Vector3 velocityAcross;
        Vector3 velocityAlong;
        Vector3 accelerationAcross;
        Vector3 accelerationAlong;
        fn_8040F990(&velocityAlong, &velocityAcross, *velocity, up);
        fn_8040F990(&accelerationAlong, &accelerationAcross, acceleration, up);
        IntegrateDampedMotion(position, &velocityAcross, accelerationAcross, s_airDamping, dt);
        IntegrateDampedMotion(position, &velocityAlong, accelerationAlong, s_fallDamping, dt);
        *velocity = velocityAcross + velocityAlong;
    }
}

void MovePlayer(const boost::shared_ptr<Player::PlayerBase> &player, float dt) {
    IntegratePlayerMotion(&player->m_position, &player->m_velocity, player->m_acceleration,
                          player->m_up, player->m_status, dt);
}

GroundRecord::GroundRecord() {
    position.Clear();
    normal = Vector3(0.0f, 1.0f, 0.0f);
    attribute = 0;
    kind = 0;
    distance = 10000000.0f;
    isFound = false;
}

void FindGround(GroundRecord *record, const Vector3 &position, const Vector3 &direction,
                const CharaColliList *ignored) {
    Line segment(position, position + direction);
    float distance = FindLineHit(boost::shared_ptr<Player::PlayerBase>(), &record->position,
                                 &record->normal, NULL, &record->attribute, &record->kind, segment,
                                 ignored, 0x1A93, 0x40000, 0xC);
    if (distance < 0.0f) {
        record->isFound = false;
        record->distance = 10000000.0f;
    } else {
        record->isFound = true;
        record->distance = distance;
    }
}

Quat UpToQuaternion(const Vector3 &up) {
    Vector3 axis;
    Vector3 yAxis(0.0f, 1.0f, 0.0f);
    Vector3 direction = up.Normalized();
    axis = Cross(yAxis, direction);
    if (fn_8004962C(&axis)) {
        axis.Set(1.0f, 0.0f, 0.0f);
    } else {
        axis.Normalize();
    }
    return Quat::FromAxisAngle(axis, SafeAcos(Dot(yAxis, direction)));
}

void AlignToNormal(const boost::shared_ptr<Player::PlayerBase> &player, const Vector3 &normal) {
    player->m_normal = normal;
    player->m_normalQuat = UpToQuaternion(player->m_normal);
    player->m_normalMatrix = Matrix34::Rotation(player->m_normalQuat);
    float angle = SafeAcos(Dot(player->m_smoothNormal, player->m_normal));
    float t = (15.0f * (lbl_805FAD38 / 180.0f)) / angle;
    t = Min(t, 0.2f);
    player->m_smoothNormalQuat = Quat::Slerp(player->m_smoothNormalQuat, player->m_normalQuat, t);
    player->m_smoothNormalMatrix = Matrix34::Rotation(player->m_smoothNormalQuat);
    player->m_smoothNormal = player->m_smoothNormalMatrix * Vector3(0.0f, 1.0f, 0.0f);
    player->m_smoothNormalQuat.Normalize();
    player->m_normalQuat.Normalize();
}

bool CanStandStill(const boost::shared_ptr<Player::PlayerBase> &player) {
    bool result = false;
    if (!player->m_status.Test(Player::PlayerStatus::HasInput)) {
        float dot = Dot(player->m_worldUp, player->m_normal);
        if (dot > std::cos(s_standStillMaxSlope * (lbl_805FAD38 / 180.0f))) {
            result = true;
        }
    }
    return result;
}

void UpdateUpVector(const boost::shared_ptr<Player::PlayerBase> &player) {
    if (CanStandStill(player)) {
        player->m_up = player->m_normal;
    } else {
        player->m_up = player->m_worldUp;
    }
}

float GetLandingDistance(const boost::shared_ptr<Player::PlayerBase> &player) {
    GroundRecord *record = player->m_ground;
    float factor;
    if (record->isFound) {
        factor = fn_8000A980(Dot(player->m_velocity, record->normal)) / s_landingSpeed;
    } else {
        factor = 0.0f;
    }
    return s_landingDistance * factor;
}

Vector3 GetParabolaPosition(const Vector3 &start, const Vector3 &end, const Vector3 &gravity,
                            float t) {
    Vector3 along;
    Vector3 across;
    Vector3 up = -gravity.Normalized();
    float gravityLength = gravity.Length();
    fn_8040F990(&along, &across, end - start, up);
    Vector3 startVelocity = up * (0.5f * gravityLength + Dot(along, up));
    return (start + across * t) + (startVelocity * t + 0.5f * gravity * t * t);
}
