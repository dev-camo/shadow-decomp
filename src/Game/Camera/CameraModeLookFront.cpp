/* PJSCamera::CameraModeLookFront (described in CameraModeLookFront.h), USA (GUPE8P)
 * 0x801C4D60-0x801C55D4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Camera/CameraModeLookFront.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/Common/MissionClearCollision.h"
#include "Game/Math/NearZero.h"
#include "Game/Camera/PJSCameraMode.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"

using PJSCamera::CameraModeLookFront;
using PJSCamera::LookFrontImpl;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

static const float s_defaultAheadDistance = MetersToUnits(20.0f);
static const float s_defaultBackDistance = MetersToUnits(2.5f);
static const float s_defaultHeight = MetersToUnits(0.5f);
/* The speed of the player above which the camera turns (name inferred). */
static const float s_minTurnSpeed = MetersToUnits(7.0f);

LookFrontImpl::LookFrontImpl()
    : m_aheadDistance(s_defaultAheadDistance), m_backDistance(s_defaultBackDistance),
      m_height(s_defaultHeight), m_yawSpeed(120.0f), m_pitchSpeed(60.0f),
      m_maxYawDifference(155.0f) {}

/* First turns about the y axis, by the angle between the two vectors without their y, then about
 * the x axis, by the angle between them without their x. An angle above m_maxYawDifference or, for
 * the second turn, above 89 degrees counts as 0. A velocity of 0 changes nothing. */
void LookFrontImpl::TurnTowards(const Vector3 &velocity, float maxYaw, float maxPitch) {
    if (!IsZero(velocity.Length())) {
        Vector3 flatVelocity(velocity);

        flatVelocity.y = 0.0f;
        flatVelocity.Normalize();

        Vector3 flatDirection(m_direction);

        flatDirection.y = 0.0f;
        flatDirection.Normalize();

        float angle = AngleBetween(&flatDirection, &flatVelocity);

        if (angle > DegreesToRadians(m_maxYawDifference)) {
            angle = 0.0f;
        }
        if (angle > maxYaw) {
            angle = maxYaw;
        }
        if (!IsZero(angle)) {
            Vector3 axis = Cross(flatDirection, flatVelocity);

            axis.y = axis.y > 0.0f ? 1.0f : -1.0f;
            angle *= axis.y;
            m_direction = RotateY(m_direction, angle);
        }

        Vector3 sideVelocity(velocity);

        sideVelocity.x = 0.0f;
        sideVelocity.Normalize();

        Vector3 sideDirection(m_direction);

        sideDirection.x = 0.0f;
        sideDirection.Normalize();

        angle = AngleBetween(&sideDirection, &sideVelocity);
        if (angle > DegreesToRadians(89.0f)) {
            angle = 0.0f;
        } else if (angle > maxPitch) {
            angle = maxPitch;
        }
        if (!IsZero(angle)) {
            Vector3 axis = Cross(sideDirection, sideVelocity);

            axis.x = axis.x > 0.0f ? 1.0f : -1.0f;
            angle *= axis.x;
            m_direction = RotateX(m_direction, angle);
        }

        m_direction.Normalize();
    }
}

void LookFrontImpl::Update(float dt, CameraModeLookFront *mode,
                           boost::shared_ptr<Player::Player> player) {
    if (player->m_velocity.Length() > s_minTurnSpeed) {
        TurnTowards(player->m_velocity, dt * DegreesToRadians(m_yawSpeed),
                    dt * DegreesToRadians(m_pitchSpeed));
    }

    Vector3 ahead(m_direction);

    ahead *= m_aheadDistance;

    Vector3 look = ahead + player->m_position;
    Vector3 headPoint = player->GetUp();

    headPoint.Normalize();
    headPoint *= m_height;
    headPoint += player->m_position;

    Vector3 back = headPoint - look;

    back.Normalize();
    back *= m_backDistance;

    mode->m_view.SetPoints(back + headPoint, look);
}

CameraModeLookFront::CameraModeLookFront(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex), m_impl(new LookFrontImpl) {
    if (params) {
        m_view.SetViewAngles(params->GetViewAngles());
        m_impl->m_aheadDistance = params->m_float[0];
        m_impl->m_backDistance = params->m_float[1];
        m_impl->m_height = params->m_float[2];
        m_impl->m_yawSpeed = params->m_float[3];
        m_impl->m_pitchSpeed = params->m_float[4];
        m_impl->m_maxYawDifference = params->m_float[5];
    }
}

CameraModeLookFront::~CameraModeLookFront() {}

void CameraModeLookFront::OnUpdate(float dt, CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock();
    boost::shared_ptr<Player::Player> player =
        boost::static_pointer_cast<Player::Player>(character);

    if (!player) {
        return;
    }

    m_impl->Update(dt, this, player);
}

void CameraModeLookFront::OnSwitchOn(CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock();
    boost::shared_ptr<Player::Player> player =
        boost::static_pointer_cast<Player::Player>(character);

    if (player) {
        if (player->m_velocity.Length() > 1.0f) {
            m_impl->m_direction = player->m_velocity;
        } else {
            m_impl->m_direction = player->GetForward();
        }
        m_impl->m_direction.Normalize();
    } else {
        m_impl->m_direction = Vector3(0.0f, 0.0f, -1.0f);
    }
}

void CameraModeLookFront::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeLookFront::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeLookFront(params, unitIndex);
}

int CameraModeLookFront::GetId() {
    return Mode::LookFront;
}
