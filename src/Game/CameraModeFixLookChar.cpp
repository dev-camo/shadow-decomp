/* PJSCamera::CameraModeFixLookChar (described in Game/CameraModeFixLookChar.h), USA (GUPE8P)
 * 0x801FA710-0x801FAAA4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/CameraModeFixLookChar.h"
#include "Game/CameraRequest.h"
#include "Game/CharInfo.h"
#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using PJSCamera::CameraModeFixLookChar;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;

/* Initialises m_behindOffset to 60 and m_headOffset to 0, replaces the record at 0x0 with one built
 * from the mode's copy of the parameter block, then sets m_behindOffset and m_headOffset to the
 * first two of that copy's m_float. */
CameraModeFixLookChar::CameraModeFixLookChar(const CameraModeParam *params, int arg1)
    : PJSCameraMode(params, arg1), m_behindOffset(60.0f), m_headOffset(0.0f),
      m_offset(g_zeroVector) {
    m_points = fn_8000B3B4(m_params);
    m_behindOffset = m_params.m_float[0];
    m_headOffset = m_params.m_float[1];
}

CameraModeFixLookChar::~CameraModeFixLookChar() {}

/* Does nothing unless m_target locks to a non-null character info. Then the end point is that
 * character info's position plus m_offset rotated by its rotation (RotateVector, in its rotate
 * order), and is set with the current start point. Then, only when the character info that
 * PlayerManager::GetPlayerByUser returns for the word at 0xA0 locks to a non-null pointer: the
 * target point is that character info's position with m_headOffset added to its y; the start point
 * is the target point moved m_behindOffset further along the direction from the end point to the
 * target point (the scale divides by the distance between them with no check for 0), and is set
 * with the end point; and the collision process, when the shared pointer to it is not null, is run
 * with the target point and the second character info's position. */
void CameraModeFixLookChar::UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *, float) {
    boost::shared_ptr<CharInfo> owner(m_target.lock());

    if (owner) {
        Vector3 end(owner->m_position +
                    RotateVector(m_offset, &owner->m_rotation, owner->m_rotateOrder));

        m_points.SetEnd(end);

        boost::shared_ptr<CharInfo> character(
            PlayerManager::Instance()->GetPlayerByUser(field_0xA0).lock());

        if (character) {
            Vector3 offset;
            Vector3 target(character->m_position);

            target.y += m_headOffset;
            offset = target - end;

            float distance = offset.Length();

            offset *= (distance + m_behindOffset) / distance;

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

CameraMode *CameraModeFixLookChar::Create(const CameraModeParam *params, int arg1) {
    return new CameraModeFixLookChar(params, arg1);
}

int CameraModeFixLookChar::UnkSlot0() {
    return 0xE;
}
