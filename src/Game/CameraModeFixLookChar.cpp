/* PJSCamera::CameraModeFixLookChar (described in Game/CameraModeFixLookChar.h), USA (GUPE8P)
 * 0x801FA710-0x801FAAA4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixLookChar.h"
#include "Game/CameraModeUser.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/PlayerManage.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using PJSCamera::CameraModeFixLookChar;
using SonicteamUSA::System::Camera::CameraMode;

/* Initialises field_0xAC to 60 and field_0xB0 to 0, replaces the record at 0x0 with one built
 * from the mode's copy of the parameter block, then sets field_0xAC and field_0xB0 to that copy's
 * first two floats at 0x4C. */
CameraModeFixLookChar::CameraModeFixLookChar(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : PJSCameraMode(params, arg1), field_0xAC(60.0f), field_0xB0(0.0f), field_0xBC(lbl_805E07A0) {
    m_points = fn_8000B3B4(m_params);
    field_0xAC = m_params.field_0x4C[0];
    field_0xB0 = m_params.field_0x4C[1];
}

CameraModeFixLookChar::~CameraModeFixLookChar() {}

/* Does nothing unless field_0xB4 locks to a non-null character info. Then the end point is that
 * character info's position plus field_0xBC rotated by its rotation (fn_80410098, in the order at
 * 0x30), and is set with the current start point. Then, only when the character info that
 * fn_800A8C54 returns for the word at 0xA0 locks to a non-null pointer: the target point is that
 * character info's position with field_0xB0 added to its y; the start point is the target point
 * moved field_0xAC further along the direction from the end point to the target point (the scale
 * divides by the distance between them with no check for 0), and is set with the end point; and
 * the collision process, when the shared pointer to it is not null, is run with the target point
 * and the second character info's position. */
void CameraModeFixLookChar::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    boost::shared_ptr<CharInfo> owner(field_0xB4.lock());

    if (owner) {
        Fn8040Vector3 end(owner->m_position +
                          fn_80410098(field_0xBC, &owner->m_rotation, owner->field_0x30));

        fn_8000A5D4(&m_points, &m_points.m_start, &end);

        boost::shared_ptr<CharInfo> character(
            fn_800A8C54(UnkManager_80074194::Instance(), field_0xA0).lock());

        if (character) {
            Fn8040Vector3 offset;
            Fn8040Vector3 target(character->m_position);

            target.y += field_0xB0;
            offset = target - end;

            float distance = fn_8040CF50(offset);

            fn_8040CE38(&offset, (distance + field_0xAC) / distance);

            SetPoints(offset + end, m_points.m_end);

            if (m_process) {
                m_process->UnkSlot1(this, &target, &character->m_position);
            }
        }
    }
}

/* With bit 0x4 of the entry's flags set, empties the shared pointer to the collision process;
 * otherwise assigns it the shared pointer that fn_801C68E8 returns when bit 0x8 is set, or that
 * fn_801C6EB0 returns when it is clear (see CameraModeFixLook2::UnkSlot2). entry is read without
 * a null check. */
void CameraModeFixLookChar::UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry) {
    if (entry->field_0x14 & 0x4) {
        m_process.reset();
    } else if (entry->field_0x14 & 0x8) {
        m_process = fn_801C68E8();
    } else {
        m_process = fn_801C6EB0();
    }
}

void CameraModeFixLookChar::UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *) {}

CameraMode *CameraModeFixLookChar::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeFixLookChar(params, arg1);
}

int CameraModeFixLookChar::UnkSlot0() {
    return 0xE;
}
