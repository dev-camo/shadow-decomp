/* Boss::Camera::Lamborghini (described in Game/LamborghiniCamera.h) and its implementation class
 * Boss::Camera::LamborghiniImpl (class name from RTTI). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The callbacks it hands to the camera mode are boost::function objects built with
 * boost::bind(&LamborghiniImpl::method, this, _1); their manager, invoker and copy functions come
 * from the boost headers. */
/* The CharaColliBase RTTI data and the base list that name it start the unit's .rodata, .sdata and
 * .data, so CharaColliBaseCharInfo.h is included first.
 * Matching workaround: the header's stand-in inline cast (see CharaColliBaseCharInfo.h) emits that
 * data; revisit when the original inline function or its real caller is recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/LamborghiniCamera.h"
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/PJSCameraIds.h"
#include "Game/MetersToUnits.h"
#include "Game/NearZero.h"
#include "Game/Geometry.h"
#include "Game/MinMax.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <cmath>

using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraModeUser;
using SonicteamUSA::System::Camera::CreateCameraModeUser;

namespace Boss {
namespace Camera {

/* Boss::Camera::LamborghiniImpl (class name from RTTI): the state of the camera. Two points follow
 * the two characters: the follow point stays near the first character and the look point near the
 * second. OnCameraUpdate puts the camera mode's eye beyond the follow point, on the side away from
 * the look point, and lets it look at the look point. Method and member names are inferred, as are
 * the pointer and reference spellings of the parameters, the by-value results and the type of
 * m_turning. */
class LamborghiniImpl {
  public:
    /* Creates the camera mode, binds its three callbacks, sets the defaults and puts the follow
     * point and the look point at the two characters' positions (the locks are not checked). */
    LamborghiniImpl(const boost::weak_ptr<CharInfo> &first,
                    const boost::weak_ptr<CharInfo> &second);
    ~LamborghiniImpl();

    /* Makes a camera request for the mode when there is none: with PJSCamera::Adjust::CosRot when
     * params is not null, otherwise without a transition. */
    void Start(const CameraAdjustParam *params);
    /* The offset setters copy the offset into the offset that GetPoint uses and into field_0x44
     * or field_0x5C, which this file does not read otherwise. */
    void SetFirstOffset(const Vector3 &offset);
    void SetFirstLimits(const Vector2 &limits);
    void SetSecondOffset(const Vector3 &offset);
    void SetSecondLimits(const Vector2 &limits);
    /* Returns point with its y clamped to target's y +- limits.y, then, when it is
     * more than limits.x from target, moved to target plus limits.x times the unit direction from
     * target to it. */
    Vector3 ClampPoint(const Vector3 &point, const Vector3 &target, const Vector2 &limits);
    /* Returns point unchanged when the character has expired, otherwise ClampPoint of point
     * towards the character's position plus offset (the lock is not checked). */
    Vector3 GetPoint(const Vector3 &point, const boost::weak_ptr<CharInfo> &character,
                     const Vector3 &offset, const Vector2 &limits);
    /* When either character has expired, calls Stop and returns. Otherwise moves the follow point
     * after the first character (GetPoint), moves the look point by the same amount and then
     * after the second character, and limits the pitch of that new look point from the new follow
     * point (see the body). When the horizontal direction from the follow point to the look point
     * then turns by more than dt * 300 degrees, the old look point's offset from the old follow
     * point is turned by that much and added to the new follow point instead: about the y axis
     * (in the sense of m_turnSign) when the turn is above 45 degrees, otherwise about the
     * normalised cross product of the old and new directions. Otherwise the look point takes its
     * new value and m_turning is cleared. The follow point takes its new value in both cases. */
    void UpdatePoints(float dt);
    /* The camera mode's switch-on callback: puts the follow point at the first character's
     * position and the look point at the second's, each only when that character has not expired,
     * clears m_turning and updates with dt 0. */
    void OnSwitchOn(CameraModeUser::SwitchEventArgs &args);
    /* The camera mode's switch-off callback; it does nothing. */
    void OnSwitchOff(CameraModeUser::SwitchEventArgs &args);
    /* The camera mode's update callback: sets its eye to the follow point plus m_distance times the
     * unit direction away from the look point (no distance when the points are too close to
     * normalise), plus m_cameraOffset, and its look point to m_lookPoint. */
    void OnCameraUpdate(CameraUpdateEventArgs &args);

    void SetPitchLimits(float low, float high) {
        m_pitchLow = low;
        m_pitchHigh = high;
    }

    /* Releases the camera request. */
    void Stop() {
        ReleaseExternalCameraRequest(m_request);
    }

    /* Matching workaround: Lamborghini::Update calls the scoped pointer's operator-> out of line
     * (USA (GUPE8P) 0x8031A144), as happens where the implementation's member is an inline
     * function; calling UpdatePoints directly there expands the operator in place (0x24 bytes
     * instead of 0x34). The inline member the original called is unknown. Revisit when it is
     * identified. */
    void Update(float dt) {
        UpdatePoints(dt);
    }

    /* 0x00 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x08 */ boost::shared_ptr<CameraModeUser> m_cameraMode;
    /* 0x10 */ boost::weak_ptr<CharInfo> m_first;
    /* 0x18 */ boost::weak_ptr<CharInfo> m_second;
    /* 0x20 */ Vector3 m_lookPoint;
    /* 0x2C */ Vector3 m_followPoint;
    /* Added to the characters' positions to give the points' targets. */
    /* 0x38 */ Vector3 m_firstOffset;
    /* 0x44 */ Vector3 field_0x44;
    /* 0x50 */ Vector3 m_secondOffset;
    /* 0x5C */ Vector3 field_0x5C;
    /* Set by the first update that turns the look point; cleared by the constructor, by an update
     * that gives both points their new values and by OnSwitchOn. */
    /* 0x68 */ bool m_turning;
    /* 1 or -1, chosen by the update that sets m_turning: from the y of the cross product of the new
     * horizontal direction and the first character's forward direction ((0, 0, -1) turned by its
     * rotation with RotateVector; the lock is not checked) when the turn is above 90 degrees,
     * otherwise from the y of the cross product of the old and the new horizontal directions; 1
     * when that y is >= 0. */
    /* 0x6C */ float m_turnSign;
    /* ClampPoint's limits: x is the distance, y the height. */
    /* 0x70 */ Vector2 m_firstLimits;
    /* 0x78 */ Vector2 m_secondLimits;
    /* The pitch limits in radians. */
    /* 0x80 */ float m_pitchLow;
    /* 0x84 */ float m_pitchHigh;
    /* 0x88 */ float m_distance;
    /* 0x8C */ Vector3 m_cameraOffset;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered. The camera mode's callbacks are bound to this object, so a memberwise copy
     * would share the mode and the request while the callbacks still update the original. */
    LamborghiniImpl(const LamborghiniImpl &);
    LamborghiniImpl &operator=(const LamborghiniImpl &);
};
CHECK_SIZEOF(LamborghiniImpl, 0x98);

LamborghiniImpl::LamborghiniImpl(const boost::weak_ptr<CharInfo> &first,
                                 const boost::weak_ptr<CharInfo> &second)
    : m_first(first), m_second(second) {
    m_cameraMode = CreateCameraModeUser(0, 0);
    m_cameraMode->m_switchOnCallback =
        CameraSwitchCallback(boost::bind(&LamborghiniImpl::OnSwitchOn, this, _1));
    m_cameraMode->m_updateCallback =
        CameraUpdateCallback(boost::bind(&LamborghiniImpl::OnCameraUpdate, this, _1));
    m_cameraMode->m_switchOffCallback =
        CameraSwitchCallback(boost::bind(&LamborghiniImpl::OnSwitchOff, this, _1));

    m_firstOffset.Clear();
    field_0x44.Clear();
    m_secondOffset.Clear();
    field_0x5C.Clear();
    m_firstLimits.x = MetersToUnits(1.0f);
    m_firstLimits.y = MetersToUnits(2.0f);
    m_secondLimits.x = MetersToUnits(8.0f);
    m_secondLimits.y = MetersToUnits(2.0f);
    m_pitchLow = DegreesToRadians(-45.0f);
    m_pitchHigh = DegreesToRadians(15.0f);
    m_distance = MetersToUnits(7.0f);
    m_cameraOffset = Vector3(0.0f, MetersToUnits(1.5f), 0.0f);

    m_followPoint = first.lock()->m_position;
    m_lookPoint = second.lock()->m_position;
    m_turning = false;
}

LamborghiniImpl::~LamborghiniImpl() {}

void LamborghiniImpl::Start(const CameraAdjustParam *params) {
    if (m_request.expired()) {
        if (params != 0) {
            m_request = CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::CosRot,
                                                    params, PJSCamera::Adjust::None, 0, 0);
        } else {
            m_request = CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                                    PJSCamera::Adjust::None, 0, 0);
        }
    }
}

void LamborghiniImpl::SetFirstOffset(const Vector3 &offset) {
    field_0x44 = offset;
    m_firstOffset = offset;
}

void LamborghiniImpl::SetFirstLimits(const Vector2 &limits) {
    m_firstLimits = limits;
}

void LamborghiniImpl::SetSecondOffset(const Vector3 &offset) {
    field_0x5C = offset;
    m_secondOffset = offset;
}

void LamborghiniImpl::SetSecondLimits(const Vector2 &limits) {
    m_secondLimits = limits;
}

Vector3 LamborghiniImpl::ClampPoint(const Vector3 &point, const Vector3 &target,
                                    const Vector2 &limits) {
    Vector3 result(point);

    result.y = Clamp(result.y, target.y - limits.y, target.y + limits.y);

    Vector3 offset = result - target;
    if (offset.Length() > limits.x) {
        result = target + offset.Normalized() * limits.x;
    }
    return result;
}

Vector3 LamborghiniImpl::GetPoint(const Vector3 &point, const boost::weak_ptr<CharInfo> &character,
                                  const Vector3 &offset, const Vector2 &limits) {
    if (character.expired()) {
        return point;
    }

    boost::shared_ptr<CharInfo> charInfo(character.lock());
    Vector3 target = charInfo->m_position + offset;
    return ClampPoint(point, target, limits);
}

void LamborghiniImpl::UpdatePoints(float dt) {
    if (m_second.expired() || m_first.expired()) {
        Stop();
        return;
    }

    Vector3 followPoint = GetPoint(m_followPoint, m_first, m_firstOffset, m_firstLimits);
    Vector3 move = followPoint - m_followPoint;
    Vector3 lookPoint = m_lookPoint + move;
    lookPoint = GetPoint(lookPoint, m_second, m_secondOffset, m_secondLimits);
    Vector3 oldDirection = m_lookPoint - m_followPoint;
    Vector3 newDirection = lookPoint - followPoint;
    Vector3 oldFlat(oldDirection.x, 0.0f, oldDirection.z);
    Vector3 newFlat(newDirection.x, 0.0f, newDirection.z);

    /* Unless the horizontal distance is 0 as IsNearZero judges it: when the height is >= 0 and the
     * slope is above tan(m_pitchHigh), or the height is below 0 (or not a number) and the slope is
     * below tan(m_pitchLow), the height becomes the horizontal distance times that tangent. */
    float length = newFlat.Length();
    float height = newDirection.y;
    if (!IsNearZero(length)) {
        float slope = height / length;
        if (height >= 0.0f) {
            float limit = std::tan(m_pitchHigh);
            if (slope > limit) {
                newDirection.y = length * limit;
                lookPoint.y = newDirection.y + followPoint.y;
            }
        } else {
            float limit = std::tan(m_pitchLow);
            if (slope < limit) {
                newDirection.y = length * limit;
                lookPoint.y = newDirection.y + followPoint.y;
            }
        }
    }

    oldFlat.Normalize();
    newFlat.Normalize();
    float angle = AngleBetween(&oldFlat, &newFlat);
    float maxTurn = dt * DegreesToRadians(300.0f);

    if (angle > maxTurn) {
        if (!m_turning) {
            m_turning = true;
            if (angle > DegreesToRadians(90.0f)) {
                boost::shared_ptr<CharInfo> charInfo(m_first.lock());
                /* The original builds (0, 0, -1) twice, in forward and in the argument of
                 * RotateVector (USA (GUPE8P) 0x8031A678-0x8031A694). */
                Vector3 forward(0.0f, 0.0f, -1.0f);
                forward = RotateVector(Vector3(0.0f, 0.0f, -1.0f), &charInfo->m_rotation,
                                       fn_801DBD00(charInfo->m_rotateOrder));
                if (Cross(newFlat, forward).y >= 0.0f) {
                    m_turnSign = 1.0f;
                } else {
                    m_turnSign = -1.0f;
                }
            } else {
                if (Cross(oldFlat, newFlat).y >= 0.0f) {
                    m_turnSign = 1.0f;
                } else {
                    m_turnSign = -1.0f;
                }
            }
        }

        if (angle > DegreesToRadians(45.0f)) {
            Vector3 offset = m_lookPoint - m_followPoint;
            offset = RotateY(offset, maxTurn * m_turnSign);
            m_lookPoint = offset + followPoint;
        } else {
            Vector3 axis = Cross(oldDirection, newDirection).Normalized();
            Matrix34 turn = AxisAngleToMatrix(axis, maxTurn);
            Vector3 offset = m_lookPoint - m_followPoint;
            offset = turn * offset;
            m_lookPoint = offset + followPoint;
        }
        m_followPoint = followPoint;
    } else {
        m_turning = false;
        m_lookPoint = lookPoint;
        m_followPoint = followPoint;
    }
}

void LamborghiniImpl::OnSwitchOn(CameraModeUser::SwitchEventArgs &args) {
    if (!m_first.expired()) {
        m_followPoint = m_first.lock()->m_position;
    }
    if (!m_second.expired()) {
        m_lookPoint = m_second.lock()->m_position;
    }
    m_turning = false;
    UpdatePoints(0.0f);
}

void LamborghiniImpl::OnSwitchOff(CameraModeUser::SwitchEventArgs &args) {}

void LamborghiniImpl::OnCameraUpdate(CameraUpdateEventArgs &args) {
    /* The original copies the look point first (USA 0x8031A2DC) and assigns eye after the sums
     * (0x8031A33C). */
    Vector3 lookPoint(m_lookPoint);
    Vector3 eye;
    Vector3 direction = m_followPoint - m_lookPoint;
    direction.Normalize();
    eye = m_followPoint + direction * m_distance + m_cameraOffset;
    m_cameraMode->SetPoints(eye, lookPoint);
}

Lamborghini::Lamborghini(const boost::weak_ptr<CharInfo> &first,
                         const boost::weak_ptr<CharInfo> &second)
    : m_impl(new LamborghiniImpl(first, second)) {}

Lamborghini::~Lamborghini() {}

void Lamborghini::Start(const CameraAdjustParam *params) {
    m_impl->Start(params);
}

void Lamborghini::Stop() {
    m_impl->Stop();
}

void Lamborghini::Update(float dt) {
    m_impl->Update(dt);
}

void Lamborghini::SetFirstOffset(const Vector3 &offset) {
    m_impl->SetFirstOffset(offset);
}

void Lamborghini::SetFirstLimits(const Vector2 &limits) {
    m_impl->SetFirstLimits(limits);
}

void Lamborghini::SetSecondOffset(const Vector3 &offset) {
    m_impl->SetSecondOffset(offset);
}

void Lamborghini::SetSecondLimits(const Vector2 &limits) {
    m_impl->SetSecondLimits(limits);
}

void Lamborghini::SetPitchLimits(float low, float high) {
    m_impl->SetPitchLimits(low, high);
}

} // namespace Camera
} // namespace Boss
