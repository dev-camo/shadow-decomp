/* PJSCamera::CameraModeTestPlayer (described in Game/CameraModeTestPlayer.h), USA (GUPE8P)
 * 0x801C6068-0x801C64AC. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeTestPlayer.h"
#include "Game/AngleConversion.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraMode.h"
#include "Game/PlayerManage.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkObject_80051734.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::CameraModeTestPlayer;
using SonicteamUSA::System::Camera::CameraMode;

CameraModeTestPlayer::~CameraModeTestPlayer() {}

/* Does nothing unless the character info that fn_800A8C54 returns for the word at 0xA0 locks to
 * a non-null pointer. Then, with "target" for its position and "element" for the first element of
 * fn_80051734's object:
 * - turns the start point about the target at the same distance: to the pitch and yaw of the
 *   start point minus the target (fn_8003B9E8) plus twice element.field_0x20 and
 *   element.field_0x1C, as degrees, with the pitch at least -89.9 degrees;
 * - clamps the start point's height over the target to 0 to 20, and its horizontal distance
 *   from the target to at most 120; a nonzero distance below 15 is scaled up to 15 (the scale
 *   divides by the distance with no check for 0); while that distance is below 25 the height is
 *   also at most 10 + 10 * (distance - 15) / 10;
 * - passes to fn_8000A5D4 the start point and the start point minus its horizontal offset and
 *   height, which for a nonzero horizontal distance is the target's position up to rounding. */
void CameraModeTestPlayer::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    boost::shared_ptr<CharInfo> character;

    character = fn_800A8C54(UnkManager_80074194::Instance(), field_0xA0).lock();
    if (character) {
        Fn8040Vector3 start(m_points.m_start);
        Fn8040Vector3 target(character->m_position);
        float turnY = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.x;
        float turnX = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.y;
        Fn8040Vector3 offset(start - target);
        UnkRotation3 angles(0.0f, 0.0f, 0.0f);

        fn_8003B9E8(offset, &angles.x, &angles.y);

        float pitch = angles.x + DegreesToRadians(2.0f * turnX);
        float yaw = angles.y + DegreesToRadians(2.0f * turnY);

        if (pitch < DegreesToRadians(-89.9f)) {
            pitch = DegreesToRadians(-89.9f);
        }

        Fn8040Vector3 rotated(0.0f, 0.0f, fn_8040CF50(offset));

        rotated = fn_8040D118(rotated, pitch);
        rotated = fn_8040D0AC(rotated, yaw);
        start = rotated + target;

        Fn8040Vector3 flat(start - target);

        flat.y = 0.0f;

        float distance = fn_8040CF50(flat);
        float height = start.y - target.y;

        if (height > 20.0f) {
            height = 20.0f;
        } else if (height < 0.0f) {
            height = 0.0f;
        }

        if (distance > 120.0f) {
            flat = flat * 120.0f * (1.0f / distance);
            start.x = flat.x + target.x;
            start.z = flat.z + target.z;
        } else if (distance < 25.0f) {
            if (distance < 15.0f) {
                flat = flat * 15.0f * (1.0f / distance);
                start.x = flat.x + target.x;
                start.z = flat.z + target.z;
                distance = 15.0f;
            }

            float maxHeight = 10.0f + 10.0f * (distance - 15.0f) / 10.0f;

            if (height > maxHeight) {
                height = maxHeight;
            }
        }

        flat.y = height;
        start.y = target.y + flat.y;

        const Fn8040Vector3 &end = start - flat;

        fn_8000A5D4(&m_points, &start, &end);
    }
}

/* When the word at 0xC of entry is not 0, copies the points that fn_80009370 returns for entry 0
 * of the camera manager into the mode's points (fn_8000A544). */
void CameraModeTestPlayer::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry) {
    if (entry->field_0xC != 0) {
        fn_8000A544(&m_points, fn_80009370(UnkManager_80009548::Instance(), 0));
    }
}

void CameraModeTestPlayer::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeTestPlayer::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeTestPlayer(params, arg1);
}

int CameraModeTestPlayer::UnkSlot0() {
    return 2;
}
