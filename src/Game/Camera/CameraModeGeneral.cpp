/* PJSCamera::CameraModeGeneral (described in CameraModeGeneral.h), USA (GUPE8P)
 * 0x801C1D98-0x801C4D60. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeGeneral.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Camera/CameraUtility.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Math/NearZero.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/System/BitSet.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Camera/CameraScreen.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Camera/PJSCameraObstacle.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include <cmath>

using PJSCamera::CameraModeGeneral;
using PJSCamera::GeneralImpl;
using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::CameraView;
using SonicteamUSA::System::Camera::GetViewAngleScale;
using SonicteamUSA::System::Camera::ProjectPosition;
using SonicteamUSA::System::Camera::ViewAngles;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionResult;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

/* No function reads the first one. */
static const float s_unk805EF880 = MetersToUnits(0.2f);

/* The defaults of the five parameters, for CameraModeParam::FLAG_USE_DEFAULT_PARAM. (The names of
 * all constants are inferred.) */
static const float s_defaultCenterHeight = MetersToUnits(0.7f);
static const float s_defaultMinDistance = MetersToUnits(3.5f);
static const float s_defaultMaxDistance = MetersToUnits(6.0f);
static const float s_defaultMaxHeight = MetersToUnits(2.0f);
static const float s_defaultMinHeight = MetersToUnits(0.0f);

/* The greatest m_screenRange, and by how much it can change in a second. It is this large up to the
 * first of the two speeds, and 0 from the second one on. */
static const Vector2 s_maxScreenRange(0.3f, 0.4f);
static const Vector2 s_screenRangeSpeed(0.5f, 0.5f);
static const float s_fullScreenRangeSpeed = MetersToUnits(0.0f);
static const float s_noScreenRangeSpeed = MetersToUnits(25.0f);

/* Limits for the eye when it follows the target and when the sub stick moves it. */
static const float s_minFollowDistance = MetersToUnits(0.25f);
static const float s_maxFollowDistance = MetersToUnits(14.0f);
static const float s_minStickDistance = MetersToUnits(0.25f);
static const float s_maxStickDistance = MetersToUnits(12.0f);
static const float s_maxStickHeight = MetersToUnits(5.0f);
static const float s_maxFollowHeight = MetersToUnits(10.0f);

/* While the target runs faster than the first speed, the eye returns to the greatest distance and
 * height of the parameters. From the second speed on it does so with the last two speeds. */
static const float s_minReturnRunSpeed = MetersToUnits(7.5f);
static const float s_maxReturnRunSpeed = MetersToUnits(25.0f);
static const float s_distanceReturnSpeed = MetersToUnits(11.5f);
static const float s_heightReturnSpeed = MetersToUnits(5.0f);

/* How fast the sub stick changes the distance, how fast the height may change with it, and how fast
 * the height changes when the change of the distance is too small to count. */
static const float s_stickDistanceSpeed = MetersToUnits(10.0f);
static const float s_maxStickHeightSpeed = MetersToUnits(10.0f);
static const float s_stickHeightSpeed = MetersToUnits(5.0f);

/* The mode takes over the present view without an adjuster only from a target slower than this. */
static const float s_maxTakeOverSpeed = MetersToUnits(50.0f);

/* The eye keeps this distance from obstacles. */
static const float s_eyeRadius = MetersToUnits(0.25f);

/* Only this file calls the functions up to IsOnScreen. Their names are inferred, and so is that
 * they are static: the North American Xbox release passes the arguments of five of them in
 * registers of the compiler's choice (0x15B800, 0x15B850, 0x15B900, 0x15B9F0 and 0x15C4F0), which
 * it only does for functions that no other file calls. */

/* Measures the place of point as seen from center, along the ground and along up, which must be a
 * unit vector. Below center *height is negative. */
static void GetDistanceAndHeight(float *distance, float *height, const Vector3 &point,
                                 const Vector3 &center, const Vector3 &up) {
    Vector3 horizontal;
    Vector3 vertical;

    SplitVector(&vertical, &horizontal, point - center, up);
    *distance = horizontal.Length();
    *height = Dot(vertical, up);
}

/* The same, and *horizontal gets the part of the way along the ground. */
static void GetDistanceAndHeight(float *distance, float *height, Vector3 *horizontal,
                                 const Vector3 &point, const Vector3 &center, const Vector3 &up) {
    Vector3 vertical;

    SplitVector(&vertical, horizontal, point - center, up);
    *distance = horizontal->Length();
    *height = Dot(vertical, up);
}

/* Moves *point by distance away from center along the ground, and by height along up. */
static void MoveByDistanceAndHeight(Vector3 *point, const Vector3 &center, const Vector3 &up,
                                    float distance, float height) {
    Vector3 offset = center - *point;
    Vector3 horizontal;

    SplitVector(NULL, &horizontal, offset, up);
    horizontal.Normalize();
    horizontal *= -distance;
    offset = horizontal + up * height;
    *point += offset;
}

/* Moves *point nearer when it is further than s_maxFollowDistance from center along the ground, and
 * down when it is more than s_maxFollowHeight above center. Nothing limits a point below center. */
static void LimitDistanceAndHeight(Vector3 *point, const Vector3 &center, const Vector3 &up) {
    float distance;
    float height;
    Vector3 horizontal;

    GetDistanceAndHeight(&distance, &height, &horizontal, *point, center, up);
    distance = Min(distance, s_maxFollowDistance);
    height = Min(height, s_maxFollowHeight);
    horizontal.Normalize();
    horizontal *= distance;
    horizontal += up * height;
    *point = center + horizontal;
}

/* The axis around which the eye turns away from an occluder with the given normal. eyeOffset is the
 * way from the target to the eye. */
static void GetAvoidAxis(Vector3 *axis, const Vector3 &eyeOffset, const Vector3 &normal) {
    *axis = Cross(normal, eyeOffset);
    axis->Normalize();
}

/* Returns change as a share of the way from value to the end of its range: to low when direction is
 * negative, otherwise to high. When there is no change or no way left, it returns 0. */
static float GetShareOfRemainingWay(float change, float value, float low, float high,
                                    float direction) {
    float share;

    if (!IsZero(change)) {
        if (direction < 0.0f) {
            float remaining = value - low;

            if (!IsZero(remaining)) {
                share = change / remaining;
            } else {
                share = 0.0f;
            }
        } else {
            float remaining = high - value;

            if (!IsZero(remaining)) {
                share = change / remaining;
            } else {
                share = 0.0f;
            }
        }
    } else {
        share = 0.0f;
    }
    return share;
}

/* Whether view shows position, and within range of the middle of the screen. */
static bool IsOnScreen(const CameraView &view, const Vector3 &position, const Vector2 &range,
                       int screenType) {
    Vector3 projected(ProjectPosition(view, position, screenType));

    RwCamera *camera = CameraScreenManager::Instance()->m_camera;

    if (-projected.z > camera->nearPlane && std::fabs(projected.x) < range.x &&
        std::fabs(projected.y) < range.y) {
        return true;
    }
    return false;
}

GeneralImpl::GeneralImpl(const CameraModeParam *params, CameraModeGeneral *mode, int unitIndex)
    : m_centerHeight((params->m_modeFlag & CameraModeParam::FLAG_USE_DEFAULT_PARAM)
                         ? &s_defaultCenterHeight
                         : &params->m_float[0]),
      m_minDistance((params->m_modeFlag & CameraModeParam::FLAG_USE_DEFAULT_PARAM)
                        ? &s_defaultMinDistance
                        : &params->m_float[1]),
      m_maxDistance((params->m_modeFlag & CameraModeParam::FLAG_USE_DEFAULT_PARAM)
                        ? &s_defaultMaxDistance
                        : &params->m_float[2]),
      m_maxHeight((params->m_modeFlag & CameraModeParam::FLAG_USE_DEFAULT_PARAM)
                      ? &s_defaultMaxHeight
                      : &params->m_float[3]),
      m_minHeight((params->m_modeFlag & CameraModeParam::FLAG_USE_DEFAULT_PARAM)
                      ? &s_defaultMinHeight
                      : &params->m_float[4]),
      m_unitIndex(unitIndex), m_target(NULL), m_mode(mode), m_flags(0), m_updateFlags(0),
      m_lastUpdateFlags(0), m_center(g_zeroVector), m_distance(0.0f), m_height(0.0f),
      m_currentMinHeight(*m_minHeight), m_avoidAxis(0.0f, 1.0f, 0.0f), m_avoidSpeed(0.0f),
      m_blockedTime(0.0f), m_hiddenTime(0.0f), m_wantedScreenRange(s_maxScreenRange),
      m_screenRange(s_maxScreenRange), m_screenPosition(g_zeroVector2), m_subStickY(0.0f),
      m_subStickX(0.0f), m_stickShare(g_zeroVector2), m_parallelDirection(g_zeroVector),
      m_parallelDistance(0.0f) {
    m_target =
        static_cast<PJSCameraTargetInfo *>(CameraManager::Instance()->GetTargetInfo(m_unitIndex));
}

/* The camera unit's view stays as it is if the sub stick could have brought the eye there, seen
 * from above. If it also fits in every other respect, the mode starts without an adjuster. */
void GeneralImpl::OnSwitchOn(CameraRequest *request) {
    m_lastTarget = *m_target;
    UpdateUp();
    m_hiddenTime = 0.0f;
    m_blockedTime = 0.0f;
    ClearParallelMove();
    m_screenRange = m_wantedScreenRange = s_maxScreenRange;
    m_flags.Clear();
    m_updateFlags.Clear();
    UpdateCenter();
    m_updateFlags.Set(UPDATE_FLAG_RESET);
    if (!(request->m_flags & CameraRequest::FLAG_RESET_START) || !PlaceEyeBehind()) {
        const CameraView &view = CameraManager::Instance()->GetView(m_unitIndex);

        m_view.SetPoints(view.m_eye, view.m_look);
        GetDistanceAndHeight(&m_distance, &m_height, m_view.m_eye, m_center, m_target->m_worldUp);
        if (m_distance < *m_minDistance) {
            float ratio =
                (m_distance - s_minFollowDistance) / (*m_minDistance - s_minFollowDistance);

            m_currentMinHeight = ratio * *m_minHeight;
        } else {
            m_currentMinHeight = *m_minHeight;
        }
        if (m_distance > s_maxStickDistance || m_distance < s_minStickDistance) {
            Vector3 direction(m_view.m_eye - m_center);

            PlaceEye(direction, m_center, s_minFollowDistance);
        } else if (m_height > m_currentMinHeight && m_height < s_maxFollowHeight &&
                   m_target->m_velocity.Length() < s_maxTakeOverSpeed &&
                   IsNearEqual(m_view.m_roll, view.m_roll) && IsNearEqual(m_view.m_up, view.m_up) &&
                   IsOnScreen(m_view, m_center, m_screenRange,
                              CameraScreenManager::Instance()->GetUserScreenType(m_unitIndex))) {
            request->ChangeAdjust(PJSCamera::Adjust::None, 0);
        }
    }
}

void GeneralImpl::ClearParallelMove() {
    m_parallelDirection = g_zeroVector;
    m_parallelDistance = 0.0f;
}

void GeneralImpl::UpdateInput() {
    m_subStickY = m_target->m_subStick.y;
    m_subStickX = m_target->m_subStick.x;
    if (m_updateFlags.Test(UPDATE_FLAG_PARALLEL_MOVE_BEGAN)) {
        m_flags.Set(FLAG_PARALLEL_MOVE);
        ClearParallelMove();
    } else if (m_flags.Test(FLAG_PARALLEL_MOVE) && !m_updateFlags.Test(UPDATE_FLAG_PARALLEL_MOVE)) {
        m_updateFlags.Set(UPDATE_FLAG_PARALLEL_MOVE_ENDED);
        m_flags.Reset(FLAG_PARALLEL_MOVE);
        m_hiddenTime = 0.0f;
        m_blockedTime = 0.0f;
    }
}

void GeneralImpl::EndUpdate() {
    m_lastTarget = *m_target;
    m_lastUpdateFlags = m_updateFlags;
    m_updateFlags.Clear();
}

void GeneralImpl::UpdateCenter() {
    Vector3 offset(m_target->m_worldUp);

    offset *= *m_centerHeight;
    m_center = m_target->m_cameraTargetPos + offset;
}

void GeneralImpl::CheckWorldUp() {
    if (!IsNearEqual(m_target->m_worldUp, m_lastTarget.m_worldUp)) {
        UpdateUp();
        PlaceEyeBehind();
    }
}

void GeneralImpl::UpdateUp() {
    m_view.SetUp(m_target->m_worldUp);
}

void GeneralImpl::FollowTarget(float dt) {
    CheckWorldUp();

    const CameraView &view = m_mode->m_view;
    Vector3 eye;

    GetFollowEye(&eye, view, view.GetDirection(), dt);
    if (!m_updateFlags.Test(UPDATE_FLAG_RESET)) {
        Vector3 wantedEye(eye);

        if (Collision::SlideAlongObstacles(m_mode->m_view.m_eye, wantedEye, s_eyeRadius, &eye)) {
            m_updateFlags.Set(UPDATE_FLAG_BLOCKED);
        }
    }

    Vector3 offset(eye - m_mode->m_view.m_eye);
    Vector3 toCenter(m_center - eye);

    m_view.Move(offset);
    m_view.SetDistance(toCenter.Length());
    GetDistanceAndHeight(&m_distance, &m_height, m_view.m_eye, m_center, m_target->m_worldUp);
    m_viewBeforeStick = m_view;
}

/* A target that runs towards the camera pushes the eye along: not at all while its direction is
 * less than 125 degrees off the direction of view, fully from 165 degrees on. Then the eye is kept
 * within the limits of the parameters. If it has been beyond one of them, its present place is the
 * limit, but not beyond s_minFollowDistance, s_maxFollowDistance and s_maxFollowHeight. While the
 * target runs fast on the ground, the eye goes to *m_maxDistance and *m_maxHeight. */
void GeneralImpl::GetFollowEye(Vector3 *result, const CameraView &view, const Vector3 &direction,
                               float dt) {
    *result = view.m_eye;

    Vector3 motion(m_target->m_velocity * dt);

    if (!IsNearZero(motion)) {
        Vector3 flatMotion;
        Vector3 flatDirection;

        SplitVector(NULL, &flatMotion, motion, m_target->m_worldUp);
        SplitVector(NULL, &flatDirection, direction, m_target->m_worldUp);

        float angle = AngleBetween(&flatMotion, &flatDirection);

        if (angle > DegreesToRadians(125.0f)) {
            float weight = (angle - DegreesToRadians(125.0f)) / DegreesToRadians(40.0f);

            weight = Clamp(weight, 0.0f, 1.0f);
            *result += flatMotion * weight;
        }
    }

    float distance;
    float height;
    Vector3 horizontal;

    GetDistanceAndHeight(&distance, &height, &horizontal, *result, m_center, m_target->m_worldUp);

    float maxDistance;

    if (m_distance > s_maxFollowDistance) {
        maxDistance = s_maxFollowDistance;
    } else if (m_distance > *m_maxDistance) {
        maxDistance = m_distance;
    } else {
        maxDistance = *m_maxDistance;
    }

    float minDistance;

    if (m_distance < s_minFollowDistance) {
        minDistance = s_minFollowDistance;
    } else if (m_distance < *m_minDistance) {
        minDistance = m_distance;
    } else {
        minDistance = *m_minDistance;
    }

    if (distance > maxDistance) {
        distance = maxDistance;
    } else if (distance < minDistance) {
        distance = minDistance;
    }

    float maxHeight;

    if (m_height > s_maxFollowHeight) {
        maxHeight = s_maxFollowHeight;
    } else if (m_height > *m_maxHeight) {
        maxHeight = m_height;
    } else {
        maxHeight = *m_maxHeight;
    }

    if (distance < *m_minDistance) {
        float ratio = (distance - s_minFollowDistance) / (*m_minDistance - s_minFollowDistance);

        m_currentMinHeight = ratio * *m_minHeight;
    } else {
        m_currentMinHeight = *m_minHeight;
    }

    if (height > maxHeight) {
        height = maxHeight;
    } else if (height < m_currentMinHeight) {
        height = m_currentMinHeight;
    }

    float speed = m_target->m_velocity.Length();

    if (speed > s_minReturnRunSpeed &&
        m_target->m_playerStatus.Test(Player::PlayerStatus::OnGround)) {
        float weight = (speed - s_minReturnRunSpeed) / (s_maxReturnRunSpeed - s_minReturnRunSpeed);

        weight = Min(weight, 1.0f);
        if (distance > *m_maxDistance) {
            float excess = distance - *m_maxDistance;
            float step = dt * (s_distanceReturnSpeed * weight);

            excess -= step;
            excess = Max(excess, 0.0f);
            distance = excess + *m_maxDistance;
        } else if (distance < *m_maxDistance) {
            float shortfall = *m_maxDistance - distance;
            float step = dt * (s_distanceReturnSpeed * weight);

            shortfall -= step;
            shortfall = Max(shortfall, 0.0f);
            distance = *m_maxDistance - shortfall;
        }

        float step = dt * (s_heightReturnSpeed * weight);
        float offset = height - *m_maxHeight;

        if (offset > 0.0f) {
            offset -= step;
            offset = Max(offset, 0.0f);
        } else {
            offset += step;
            offset = Min(offset, 0.0f);
        }
        height = offset + *m_maxHeight;
    }

    horizontal.Normalize();
    horizontal *= distance;
    horizontal += m_target->m_worldUp * height;
    *result = m_center + horizontal;
}

/* An eye that would stand exactly on one of the limits counts as beyond it. */
void GeneralImpl::MoveByStick(float dt) {
    if (m_updateFlags.Test(UPDATE_FLAG_SUB_STICK)) {
        Vector3 eye(m_view.m_eye);

        MoveEyeByStick(dt, &eye);

        Vector3 wantedEye(eye);

        Collision::SlideAlongObstacles(m_view.m_eye, wantedEye, s_eyeRadius, &eye);

        float distance;
        float height;

        GetDistanceAndHeight(&distance, &height, eye, m_center, m_target->m_worldUp);
        if (s_minStickDistance < distance && distance < s_maxStickDistance &&
            m_currentMinHeight < height && height < s_maxStickHeight) {
            float heightChange = height - m_height;

            m_stickShare.x =
                GetShareOfRemainingWay(distance - m_distance, m_distance, s_minStickDistance,
                                       s_maxStickDistance, m_subStickY);
            m_stickShare.y = GetShareOfRemainingWay(heightChange, m_height, m_currentMinHeight,
                                                    s_maxStickHeight, m_subStickY);
            m_view.SetEye(eye);
            GetDistanceAndHeight(&m_distance, &m_height, m_view.m_eye, m_center,
                                 m_target->m_worldUp);
            return;
        }
        m_updateFlags.Set(UPDATE_FLAG_STICK_REFUSED);
    }
    m_stickShare = g_zeroVector2;
}

/* Up and down change the distance, and the height by the same share of the way to its limit, but
 * not faster than s_maxStickHeightSpeed. Neither changes unless both results are strictly inside
 * their limits. Left and right turn the eye by up to 150 degrees per second. */
void GeneralImpl::MoveEyeByStick(float dt, Vector3 *eye) {
    if (!IsZero(m_subStickY)) {
        /* Nothing reads this copy; the original makes it all the same. */
        Vector3 original(*eye);
        float heightChange;
        float distance = dt * (m_subStickY * s_stickDistanceSpeed) + m_distance;

        distance = Clamp(distance, s_minStickDistance, s_maxStickDistance);

        float distanceChange = distance - m_distance;

        m_stickShare.x = GetShareOfRemainingWay(distanceChange, m_distance, s_minStickDistance,
                                                s_maxStickDistance, m_subStickY);

        if (!IsZero(m_stickShare.x)) {
            if (m_stickShare.x < 0.0f) {
                heightChange = m_stickShare.x * (m_height - m_currentMinHeight);
            } else {
                heightChange = m_stickShare.x * (s_maxStickHeight - m_height);
            }
            heightChange =
                Clamp(heightChange, -s_maxStickHeightSpeed * dt, s_maxStickHeightSpeed * dt);
        } else {
            heightChange = dt * (m_subStickY * s_stickHeightSpeed);
        }

        float height = heightChange + m_height;

        height = Clamp(height, m_currentMinHeight, s_maxStickHeight);
        heightChange = height - m_height;
        m_stickShare.y = GetShareOfRemainingWay(heightChange, m_height, m_currentMinHeight,
                                                s_maxStickHeight, m_subStickY);
        if (s_minStickDistance < distance && distance < s_maxStickDistance &&
            m_currentMinHeight < height && height < s_maxStickHeight) {
            MoveByDistanceAndHeight(eye, m_center, m_target->m_worldUp, distanceChange,
                                    heightChange);
        } else {
            m_stickShare.Clear();
        }
    }
    if (!IsZero(m_subStickX)) {
        Vector3 offset(*eye - m_center);

        float angle = DegreesToRadians(dt * (150.0f * m_subStickX));
        Matrix34 rotation(AxisAngleToMatrix(m_target->m_worldUp, angle));

        offset = rotation * offset;
        *eye = offset + m_center;
    }
}

bool GeneralImpl::PlaceEye(const Vector3 &direction, const Vector3 &center, float minDistance) {
    Vector3 offset(direction);

    SplitVector(NULL, &offset, offset, m_target->m_worldUp);
    offset.Normalize();
    offset *= *m_maxDistance;
    offset += m_target->m_worldUp * *m_maxHeight;

    Vector3 eye(center + offset);
    Sphere sphere(&center, s_eyeRadius);
    /* The query shortens motion to the part of the way that is free. */
    Vector3 motion(offset);
    boost::shared_ptr<CollisionResultList> list(
        CollisionManagerSingleton::Instance()->FindHitsAlongMotion(
            &sphere, &motion, COLLISION_QUERY_ALL, CULLING_GROUP_CAMERA, 0, Collision::IsObstacle,
            0, false));

    if (list) {
        /* The original makes this iterator, too, and does not use it. */
        CollisionResultIterator iterator(list->Begin());

        eye = center + motion;

        float distance;
        float height;

        GetDistanceAndHeight(&distance, &height, eye, center, m_target->m_worldUp);
        if (distance < minDistance) {
            return false;
        }
    }
    m_view.SetEye(eye);
    m_view.SetLook(center);
    m_updateFlags.Set(UPDATE_FLAG_RESET);
    m_updateFlags.Set(UPDATE_FLAG_PLACED);
    return true;
}

bool GeneralImpl::PlaceEyeBehind() {
    Vector3 forward(m_target->m_forward);
    Vector3 backward(forward * -1.0f);

    if (PlaceEye(backward, m_center, s_minFollowDistance)) {
        return true;
    }

    const float step = DegreesToRadians(30.0f);

    for (float angle = step; angle < g_pi; angle += step) {
        for (int i = 0; i < 2; i++) {
            float sign = i == 0 ? 1.0f : -1.0f;
            Matrix34 rotation(AxisAngleToMatrix(m_target->m_worldUp, angle * sign));
            Vector3 direction(rotation * backward);

            if (PlaceEye(direction, m_center, s_minFollowDistance)) {
                return true;
            }
        }
    }
    return PlaceEye(forward, m_center, s_minFollowDistance);
}

void GeneralImpl::StopAvoiding() {
    m_avoidSpeed = 0.0f;
    m_avoidAxis.Clear();
    m_flags.Reset(FLAG_AVOIDING);
}

/* When the turn would take the eye through an obstacle, the eye goes to a free place in the same
 * direction from m_center instead, however near that is. */
void GeneralImpl::AvoidObstacles(float dt) {
    Vector3 eye(m_view.m_eye);

    TurnAwayFromOccluder(dt);
    if (Collision::IsPathBlocked(eye, m_view.m_eye, s_eyeRadius)) {
        Vector3 direction(m_view.m_eye - m_center);

        PlaceEye(direction, m_center, 0.0f);
        StopAvoiding();
    }
}

/* The eye turns away from the face of the occluder that hides the target. While something hides the
 * target, each second makes the turn faster by 900 degrees per second, up to 240 degrees per
 * second; when nothing does any more, it slows down by 540 degrees per second in each second.
 *
 * While the player uses the sub stick, the eye goes nearer to the target instead, in front of what
 * is in the way. It also does so when the target is hidden again and the new axis is more than 105
 * degrees off the present one; without a free place there, it goes behind the target.
 *
 * The turn does not take the eye higher as long as it is below *m_maxHeight. */
void GeneralImpl::TurnAwayFromOccluder(float dt) {
    CameraView *view = &m_view;
    PJSCamera::PJSCameraTargetInfo *target = m_target;
    Vector3 eyeOffset(view->m_eye - target->m_cameraTargetPos);
    Line line(view->m_eye, target->m_cameraTargetPos);
    boost::shared_ptr<CollisionResultList> list(CollisionManagerSingleton::Instance()->FindHits(
        &line, COLLISION_QUERY_LAND, CULLING_GROUP_CAMERA, Collision::IsOccluder, 0));

    /* Only the list is tested: a non-null list must have a first result with a detail. */
    if (list) {
        /* The original also makes an iterator and a copy of the hit's point, and uses neither. It
         * calls the iterator's converting constructor out of line (USA (GUPE8P) 0x801C2E68), which
         * the assignment of Begin()'s result produces, and then reads the first result through the
         * list. */
        CollisionResultIterator iterator;

        iterator = list->Begin();
        CollisionDetail *detail = list.get()->m_first->GetDetail();
        Vector3 hitPosition(detail->GetPoint());
        const Vector3 &normal = detail->GetNormal();

        if (m_updateFlags.Test(UPDATE_FLAG_SUB_STICK)) {
            Vector3 direction(m_view.m_eye - m_center);

            /* Both branches end in the same way; the original has this twice (USA (GUPE8P)
             * 0x801C2EF4 and 0x801C2F14). */
            if (!PlaceEye(direction, m_center, s_minStickDistance)) {
                *view = m_viewBeforeStick;
                StopAvoiding();
            } else {
                StopAvoiding();
            }
        } else {
            if (m_flags.Test(FLAG_AVOIDING) && !m_flags.Test(FLAG_HIDDEN)) {
                Vector3 axis;

                GetAvoidAxis(&axis, eyeOffset, normal);
                float angle = AngleBetween(&axis, &m_avoidAxis);

                if (angle > DegreesToRadians(105.0f)) {
                    StopAvoiding();

                    Vector3 direction(m_view.m_eye - m_center);

                    if (!PlaceEye(direction, m_center, s_minFollowDistance)) {
                        direction = m_target->m_forward;
                        direction *= -1.0f;
                        PlaceEye(direction, m_center, 0.0f);
                    }
                }
            } else if (!m_flags.Test(FLAG_AVOIDING)) {
                GetAvoidAxis(&m_avoidAxis, eyeOffset, normal);
                m_flags.Set(FLAG_AVOIDING);
            }
            if (m_flags.Test(FLAG_AVOIDING)) {
                m_avoidSpeed = 900.0f * dt + m_avoidSpeed;
                m_avoidSpeed = m_avoidSpeed < 240.0f ? m_avoidSpeed : 240.0f;
            }
        }
        m_flags.Set(FLAG_HIDDEN);
    } else {
        m_flags.Reset(FLAG_HIDDEN);
        m_avoidSpeed = m_avoidSpeed - 540.0f * dt;
        if (m_avoidSpeed < 0.0f || IsZero(m_avoidSpeed)) {
            StopAvoiding();
        }
    }
    if (m_flags.Test(FLAG_AVOIDING)) {
        Matrix34 rotation = GetAxisAngleMatrix(m_avoidAxis, -ToRadians(m_avoidSpeed * dt));
        Vector3 eye(rotation * eyeOffset + target->m_cameraTargetPos);

        LimitDistanceAndHeight(&eye, m_center, m_target->m_worldUp);

        float height;
        float distance;

        GetDistanceAndHeight(&distance, &height, view->m_eye, m_center, m_target->m_worldUp);
        if (height < *m_maxHeight) {
            float newHeight;
            float newDistance;

            GetDistanceAndHeight(&newDistance, &newHeight, eye, m_center, m_target->m_worldUp);
            eye += m_target->m_worldUp * -(newHeight - height);
        }
        m_view.SetEye(eye);
    }
}

void GeneralImpl::CheckStuck(float dt) {
    if (m_updateFlags.Test(UPDATE_FLAG_BLOCKED)) {
        m_blockedTime = m_blockedTime + dt;

        float distance;
        float height;

        GetDistanceAndHeight(&distance, &height, m_view.m_eye, m_center, m_target->m_worldUp);
        if (distance > s_maxFollowDistance || height > s_maxFollowHeight) {
            Vector3 direction(m_view.m_eye - m_center);

            if (PlaceEye(direction, m_center, s_minFollowDistance)) {
                m_blockedTime = 0.0f;
            }
        }
    } else {
        m_blockedTime = 0.0f;
    }
    if (m_flags.Test(FLAG_HIDDEN)) {
        m_hiddenTime = m_hiddenTime + dt;
        if (m_hiddenTime > 1.0f) {
            Vector3 direction(m_view.m_eye - m_center);

            if (PlaceEye(direction, m_center, s_minFollowDistance)) {
                m_hiddenTime = 0.0f;
            } else {
                direction = m_target->m_forward;
                direction *= -1.0f;
                if (PlaceEye(direction, m_center, s_minFollowDistance)) {
                    m_hiddenTime = 0.0f;
                }
            }
        }
    } else {
        m_hiddenTime = 0.0f;
    }
}

void GeneralImpl::UpdateDistanceAndHeight() {
    GetDistanceAndHeight(&m_distance, &m_height, m_view.m_eye, m_center, m_target->m_worldUp);
}

void GeneralImpl::MoveParallel(float dt) {
    m_view = m_mode->m_view;
    if (m_updateFlags.Test(UPDATE_FLAG_PARALLEL_MOVE_BEGAN)) {
        Vector3 eye(m_view.m_eye);

        eye += m_target->m_velocity * dt;
        m_parallelDirection = eye - m_center;
        m_parallelDistance = m_parallelDirection.Length();
        m_parallelDirection.Normalize();
    }

    Vector3 eye(m_center + m_parallelDirection * m_parallelDistance);
    Vector3 offset(eye - m_view.m_eye);

    m_view.Move(offset);

    Vector3 direction(m_view.m_eye - m_center);

    direction.Normalize();

    {
        boost::shared_ptr<CollisionResult> hit(
            Collision::FindObstacle(m_center, m_view.m_eye + direction * s_eyeRadius));

        /* Only the result is tested: a non-null result must have a detail. */
        if (hit) {
            Vector3 hitPosition(hit.get()->GetDetail()->GetPoint());

            hitPosition += direction * -s_eyeRadius;

            Vector3 hitOffset(hitPosition - m_view.m_eye);

            m_view.Move(hitOffset);
            m_updateFlags.Set(UPDATE_FLAG_BLOCKED);
        }
    }
    m_parallelDirection = m_view.m_eye - m_center;
    m_parallelDirection.Normalize();
    m_viewBeforeStick = m_view;
}

/* While the sub stick moves the eye nearer, m_screenRange is also at most the present distance of
 * m_center from the middle of the screen, less the smaller of the two shares in m_stickShare (the
 * other one when one is 0). */
void GeneralImpl::UpdateScreenRange(float dt) {
    float speed = m_target->m_velocity.Length();

    if (m_distance < s_minFollowDistance) {
        m_wantedScreenRange.Clear();
        m_screenRange.Clear();
    } else {
        if (m_distance < s_minStickDistance) {
            m_wantedScreenRange = s_maxScreenRange * ((m_distance - s_minFollowDistance) /
                                                      (s_minStickDistance - s_minFollowDistance));
        } else if (speed < s_fullScreenRangeSpeed ||
                   !m_target->m_playerStatus.Test(Player::PlayerStatus::OnGround)) {
            m_wantedScreenRange = s_maxScreenRange;
        } else if (speed < s_noScreenRangeSpeed) {
            m_wantedScreenRange =
                s_maxScreenRange * (1.0f - (speed - s_fullScreenRangeSpeed) /
                                               (s_noScreenRangeSpeed - s_fullScreenRangeSpeed));
        } else {
            m_wantedScreenRange.Clear();
        }

        Vector2 step(m_wantedScreenRange - m_screenRange);
        Vector2 maxStep(s_screenRangeSpeed * dt);

        step.x = Clamp(step.x, -maxStep.x, maxStep.x);
        step.y = Clamp(step.y, -maxStep.y, maxStep.y);
        m_screenRange.Add(step);
    }
    if (m_updateFlags.Test(UPDATE_FLAG_SUB_STICK) && m_subStickY < 0.0f) {
        Vector3 projected(ProjectPosition(
            m_view, m_center, CameraScreenManager::Instance()->GetUserScreenType(m_unitIndex)));
        float scale = 0.0f;

        if (m_stickShare.x < scale && m_stickShare.y < scale) {
            scale = Max(m_stickShare.x, m_stickShare.y);
        } else if (IsZero(m_stickShare.x) || m_stickShare.x > 0.0f) {
            scale = m_stickShare.y;
        } else if (IsZero(m_stickShare.y) || m_stickShare.y > 0.0f) {
            scale = m_stickShare.x;
        }
        scale = 1.0f + scale;
        m_screenRange.x = Min(scale * std::fabs(projected.x), m_screenRange.x);
        m_screenRange.y = Min(scale * std::fabs(projected.y), m_screenRange.y);
    }
}

/* The camera looks straight at m_center when m_screenRange is 0, and also when m_center is closer
 * than the near plane. Otherwise it turns for the part by which m_center is out of the range. The
 * angle is that of the same part at the middle of the screen, so m_center can end further inside
 * the range. m_screenPosition is taken before the turn: the place of m_center, limited to the
 * range. */
void GeneralImpl::UpdateLook(float) {
    /* ScreenType::None for unit 1 while the screen is not divided. */
    int screenType = CameraScreenManager::Instance()->GetUserScreenType(m_unitIndex);
    Vector3 projected(ProjectPosition(m_view, m_center, screenType));
    Vector2 limited(projected.x, projected.y);

    if (IsZero(m_screenRange.x) && IsZero(m_screenRange.y)) {
        m_view.SetLook(m_center);
        limited.Clear();
    } else {
        RwCamera *camera = CameraScreenManager::Instance()->m_camera;

        if (-projected.z < camera->nearPlane) {
            m_view.SetLook(m_center);
            limited.Clear();
        } else {
            /* A copy, because the original calls the getter (USA (GUPE8P) 0x801C22D0); the compiler
             * expands it if a reference takes its result. */
            ViewAngles fov = m_view.GetViewAngles();
            float fovX = fov.x;
            float fovY = fov.y;
            Vector2 viewAngleScale;

            GetViewAngleScale(&viewAngleScale, screenType);
            fovX *= viewAngleScale.x;
            fovY *= viewAngleScale.y;

            Vector3 direction(m_view.GetDirection());
            float distance = direction.Length();
            float yawExcess = 0.0f;
            float pitchExcess = 0.0f;

            /* The upper limits use MinFloat, whose arguments are values: with a conditional
             * expression in its place, the one for y changes seven instructions. */
            if (std::fabs(projected.x) > m_screenRange.x) {
                limited.x = MinFloat(limited.x, m_screenRange.x);
                limited.x = limited.x > -m_screenRange.x ? limited.x : -m_screenRange.x;
                yawExcess = projected.x - limited.x;
            }
            if (std::fabs(projected.y) > m_screenRange.y) {
                limited.y = MinFloat(limited.y, m_screenRange.y);
                limited.y = limited.y > -m_screenRange.y ? limited.y : -m_screenRange.y;
                pitchExcess = projected.y - limited.y;
            }
            if (!IsZero(yawExcess)) {
                float halfWidth = distance * std::tan(0.5f * fovX);
                yawExcess *= halfWidth;
                float angle = -std::atan(yawExcess / distance);
                Matrix34 rotation;

                SetAxisAngleMatrix(&rotation, m_view.GetUpAxis(), angle);
                direction = rotation * direction;
                m_view.SetDirection(direction);
            }
            if (!IsZero(pitchExcess)) {
                float halfHeight = distance * std::tan(0.5f * fovY);
                pitchExcess *= halfHeight;
                float angle = std::atan(pitchExcess / distance);
                Matrix34 rotation;

                SetAxisAngleMatrix(&rotation, m_view.GetSideAxis(), angle);
                direction = rotation * direction;
                m_view.SetDirection(direction);
            }
        }
    }
    m_screenPosition = limited;
}

/* Matching workaround: automatic inlining is off for this function. The original calls it at USA
 * (GUPE8P) 0x801C1FC0, although the compiler expands an empty function of the same file, so its
 * source probably held something that leaves no code (a call of an empty inline function is
 * enough). The PS2 release (SLUS-21261) has it empty, too (0x3186A0). Revisit if its contents are
 * found. */
#pragma auto_inline off
void GeneralImpl::fn_801C21D4() {}
#pragma auto_inline reset

CameraModeGeneral::CameraModeGeneral(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_impl(new GeneralImpl(params, this, unitIndex)) {}

CameraModeGeneral::~CameraModeGeneral() {}

CameraMode *CameraModeGeneral::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeGeneral(params, unitIndex);
}

void CameraModeGeneral::OnUpdate(float dt, CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock();
    boost::shared_ptr<Player::Player> player =
        boost::static_pointer_cast<Player::Player>(character);

    if (!player) {
        return;
    }

    m_impl->UpdateInput();
    m_impl->UpdateCenter();
    if (m_impl->m_flags.Test(GeneralImpl::FLAG_PARALLEL_MOVE)) {
        m_impl->MoveParallel(dt);
    } else {
        m_impl->FollowTarget(dt);
        m_impl->MoveByStick(dt);
        m_impl->AvoidObstacles(dt);
        m_impl->CheckStuck(dt);
    }
    m_impl->UpdateDistanceAndHeight();
    m_impl->UpdateScreenRange(dt);
    m_impl->UpdateLook(dt);
    m_impl->fn_801C21D4();
    m_impl->EndUpdate();
    m_view = m_impl->m_view;
}

void CameraModeGeneral::OnSwitchOn(CameraRequest *request) {
    m_impl->OnSwitchOn(request);
    m_view = m_impl->m_view;
}

void CameraModeGeneral::OnSwitchOff(CameraRequest *request) {
    m_impl->OnSwitchOff(request);
}

void CameraModeGeneral::OnInput(int flags) {
    m_impl->OnInput(flags);
}

int CameraModeGeneral::GetId() {
    return Mode::General;
}
