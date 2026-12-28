/* PJSCamera::CameraModeTestPlayer (described in Game/CameraModeTestPlayer.h), USA (GUPE8P)
 * 0x801C6068-0x801C64AC. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeTestPlayer.h"
#include "Game/AngleConversion.h"
#include "Game/CameraRequest.h"
#include "Game/CharInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/PJSCameraMode.h"
#include "Game/CameraManager.h"
#include "Game/UnkObject_80051734.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::CameraModeTestPlayer;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;

CameraModeTestPlayer::~CameraModeTestPlayer() {}

/* Does nothing unless the character info that PlayerManager::GetPlayerByUser returns for the word
 * at 0xA0 locks to a non-null pointer. Then, with "target" for its position and "element" for
 * m_states[0] of fn_80051734's object:
 * - turns the start point about the target at the same distance: to the pitch and yaw of the start
 *   point minus the target (GetAngleXY) plus twice element.substick.y and element.substick.x, as
 *   degrees, with the pitch at least -89.9 degrees;
 * - clamps the start point's height over the target to 0 to 2 metres, and its horizontal distance
 *   from the target to at most 12 metres; a nonzero distance below 1.5 metres is scaled up to that
 *   (the scale divides by the distance with no check for 0); while that distance is below 2.5
 *   metres, the height is also at most 1 metre plus what the distance has over 1.5;
 * - stores in the mode the start point and, as the end point, the start point minus its horizontal
 *   offset and height, which for a nonzero horizontal distance is the target's position up to
 *   rounding. */
void CameraModeTestPlayer::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    boost::shared_ptr<CharInfo> character;

    character = PlayerManager::Instance()->GetPlayerByUser(field_0xA0).lock();
    if (character) {
        Vector3 start(m_points.m_start);
        Vector3 target(character->m_position);
        float turnY = UnkObjectSingleton_80051734::Instance()->m_states[0].substick.x;
        float turnX = UnkObjectSingleton_80051734::Instance()->m_states[0].substick.y;
        Vector3 offset(start - target);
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
        start = rotated + target;

        Vector3 flat(start - target);

        flat.y = 0.0f;

        float distance = flat.Length();
        float height = start.y - target.y;

        if (height > MetersToUnits(2.0f)) {
            height = MetersToUnits(2.0f);
        } else if (height < 0.0f) {
            height = 0.0f;
        }

        if (distance > MetersToUnits(12.0f)) {
            flat = flat * MetersToUnits(12.0f) * (1.0f / distance);
            start.x = flat.x + target.x;
            start.z = flat.z + target.z;
        } else if (distance < MetersToUnits(2.5f)) {
            if (distance < MetersToUnits(1.5f)) {
                flat = flat * MetersToUnits(1.5f) * (1.0f / distance);
                start.x = flat.x + target.x;
                start.z = flat.z + target.z;
                distance = MetersToUnits(1.5f);
            }

            float maxHeight = MetersToUnits(1.0f) + MetersToUnits(1.0f) *
                                                        (distance - MetersToUnits(1.5f)) /
                                                        MetersToUnits(1.0f);

            if (height > maxHeight) {
                height = maxHeight;
            }
        }

        flat.y = height;
        start.y = target.y + flat.y;

        const Vector3 &end = start - flat;

        m_points.SetPoints(start, end);
    }
}

/* When the adjust id of entry is not 0, copies the points and the roll of camera unit 0's view into
 * the mode's. */
void CameraModeTestPlayer::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry) {
    if (entry->m_adjustId != 0) {
        m_points.SetPoints(CameraManager::Instance()->GetView(0));
    }
}

void CameraModeTestPlayer::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeTestPlayer::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeTestPlayer(params, arg1);
}

int CameraModeTestPlayer::UnkSlot0() {
    return 2;
}
