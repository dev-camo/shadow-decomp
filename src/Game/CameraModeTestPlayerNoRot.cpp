/* PJSCamera::CameraModeTestPlayerNoRot (described in Game/CameraModeTestPlayerNoRot.h), USA
 * (GUPE8P) 0x801C64AC-0x801C68E8. File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeTestPlayerNoRot.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraMode.h"
#include "Game/PlayerManage.h"
#include "Game/CameraManager.h"
#include "Game/UnkObject_80051734.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::CameraModeTestPlayerNoRot;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeTestPlayerNoRot::CameraModeTestPlayerNoRot(const CameraModeParam *params, int unitIndex)
    : PJSCameraMode(params, unitIndex) {}

CameraModeTestPlayerNoRot::~CameraModeTestPlayerNoRot() {}

/* Does nothing unless the character info that PlayerManager::GetPlayerByUser returns for the mode's
 * m_unitIndex locks to a non-null pointer. Then, with "target" for its position and "element" for
 * m_states[0] of fn_80051734's object, it places the eye at the target plus field_0xAC and:
 * - turns it about the target at the same distance: to the pitch and yaw of the eye minus the
 *   target (GetAngleXY) plus twice element.substick.y and element.substick.x, as degrees, with the
 *   pitch at least -89.9 degrees;
 * - clamps its height over the target to 0 to 60;
 * - stores in the mode the eye and, as the look point, the eye minus its horizontal offset and
 *   height, which is the target's position up to rounding, and keeps the eye minus the target in
 *   field_0xAC.
 * The update assumes that field_0xAC was initialised. The constructor (USA 0x801C68AC) leaves it
 * untouched, and OnSwitchOn stores it (0x801C6594-0x801C659C) only when its lookup by g_player1Id
 * locks; a failed lookup there leaves it unchanged. This function uses a different lookup and, when
 * that lock succeeds, passes field_0xAC to Vector3::Sum (0x801C665C-0x801C6660) without checking
 * that OnSwitchOn stored it. The original also copies the identity matrix into a local (0x801C668C)
 * and computes the horizontal distance (0x801C67A4) without using either. */
void CameraModeTestPlayerNoRot::OnUpdate(CameraRequest *, float) {
    boost::shared_ptr<CharInfo> character;

    character = PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock();
    if (character) {
        Vector3 eye(m_view.m_eye);
        Vector3 target(character->m_position);

        eye = target + field_0xAC;

        float turnY = UnkObjectSingleton_80051734::Instance()->m_states[0].substick.x;
        float turnX = UnkObjectSingleton_80051734::Instance()->m_states[0].substick.y;
        Matrix34 matrix(g_identityMatrix);
        Vector3 offset(eye - target);
        Angle3 angles;

        GetAngleXY(offset, &angles.x, &angles.y);

        float pitch = angles.x + DegreesToRadians(2.0f * turnX);
        float yaw = angles.y + DegreesToRadians(2.0f * turnY);

        if (pitch < DegreesToRadians(-89.9f)) {
            pitch = DegreesToRadians(-89.9f);
        }

        Vector3 rotated(0.0f, 0.0f, offset.Length());

        rotated = RotateX(rotated, pitch);
        rotated = RotateY(rotated, yaw);
        eye = rotated + target;

        Vector3 flat(eye - target);

        flat.y = 0.0f;
        flat.Length();

        float height = eye.y - target.y;

        if (height > 60.0f) {
            height = 60.0f;
        } else if (height < 0.0f) {
            height = 0.0f;
        }

        flat.y = height;
        eye.y = target.y + flat.y;

        const Vector3 &look = eye - flat;

        m_view.SetPoints(eye, look);
        field_0xAC = eye - target;
    }
}

/* When the character info that PlayerManager::GetPlayer returns for g_player1Id locks to a non-null
 * pointer, copies the points and the roll of camera unit 0's view into the mode's and keeps the new
 * eye minus the character info's position in field_0xAC. */
void CameraModeTestPlayerNoRot::OnSwitchOn(CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

    if (character) {
        m_view.SetPoints(CameraManager::Instance()->GetView(0));
        field_0xAC = m_view.m_eye - character->m_position;
    }
}

void CameraModeTestPlayerNoRot::OnSwitchOff(CameraRequest *) {}

CameraMode *CameraModeTestPlayerNoRot::Create(const CameraModeParam *params, int unitIndex) {
    return new CameraModeTestPlayerNoRot(params, unitIndex);
}

int CameraModeTestPlayerNoRot::GetId() {
    return Mode::TestPlayerNoRot;
}
