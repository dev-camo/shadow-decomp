/* PJSCamera::CameraModeTestPlayerNoRot (described in Game/CameraModeTestPlayerNoRot.h), USA
 * (GUPE8P) 0x801C64AC-0x801C68E8. File name inferred from the class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeTestPlayerNoRot.h"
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

using PJSCamera::CameraModeTestPlayerNoRot;
using SonicteamUSA::System::Camera::CameraMode;

CameraModeTestPlayerNoRot::CameraModeTestPlayerNoRot(const UnkCameraModeParams_8000EBB0 *params,
                                                     int arg1)
    : PJSCameraMode(params, arg1) {}

CameraModeTestPlayerNoRot::~CameraModeTestPlayerNoRot() {}

/* Does nothing unless the character info that fn_800A8C54 returns for the word at 0xA0 locks to
 * a non-null pointer. Then, with "target" for its position and "element" for the first element of
 * fn_80051734's object, it places the start point at the target plus field_0xAC and:
 * - turns it about the target at the same distance: to the pitch and yaw of the start point
 *   minus the target (fn_8003B9E8) plus twice element.field_0x20 and element.field_0x1C, as
 *   degrees, with the pitch at least -89.9 degrees;
 * - clamps its height over the target to 0 to 60;
 * - passes to fn_8000A5D4 the start point and the start point minus its horizontal offset and
 *   height, which is the target's position up to rounding, and keeps the start point minus the
 *   target in field_0xAC.
 * The update assumes that field_0xAC was initialised. The constructor (USA 0x801C68AC) leaves it
 * untouched, and UnkSlot2 stores it (0x801C6594-0x801C659C) only when its lookup by lbl_805EE588
 * locks; a failed lookup there leaves it unchanged. This function uses a different lookup and,
 * when that lock succeeds, passes field_0xAC to fn_8040CDD0 (0x801C665C-0x801C6660) without
 * checking that UnkSlot2 stored it.
 * The original also copies the identity matrix into a local (0x801C668C) and computes the
 * horizontal distance (0x801C67A4) without using either. */
void CameraModeTestPlayerNoRot::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    boost::shared_ptr<CharInfo> character;

    character = fn_800A8C54(UnkManager_80074194::Instance(), field_0xA0).lock();
    if (character) {
        Fn8040Vector3 start(m_points.m_start);
        Fn8040Vector3 target(character->m_position);

        start = target + field_0xAC;

        float turnY = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.x;
        float turnX = UnkObjectSingleton_80051734::Instance()->field_0x28[0].field_0x1C.y;
        Fn8040Matrix34 matrix(lbl_805E0720);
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
        fn_8040CF50(flat);

        float height = start.y - target.y;

        if (height > 60.0f) {
            height = 60.0f;
        } else if (height < 0.0f) {
            height = 0.0f;
        }

        flat.y = height;
        start.y = target.y + flat.y;

        const Fn8040Vector3 &end = start - flat;

        fn_8000A5D4(&m_points, &start, &end);
        field_0xAC = start - target;
    }
}

/* When the character info that fn_800A8B74 returns for lbl_805EE588 locks to a non-null pointer,
 * copies the points that fn_80009370 returns for entry 0 of the camera manager into the mode's
 * points (fn_8000A544) and keeps the new start point minus the character info's position in
 * field_0xAC. */
void CameraModeTestPlayerNoRot::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *) {
    boost::shared_ptr<CharInfo> character =
        fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588).lock();

    if (character) {
        fn_8000A544(&m_points, fn_80009370(UnkManager_80009548::Instance(), 0));
        field_0xAC = m_points.m_start - character->m_position;
    }
}

void CameraModeTestPlayerNoRot::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeTestPlayerNoRot::Create(const UnkCameraModeParams_8000EBB0 *params,
                                              int arg1) {
    return new CameraModeTestPlayerNoRot(params, arg1);
}

int CameraModeTestPlayerNoRot::UnkSlot0() {
    return 3;
}
