/* Matching workaround: CharaColliBaseCharInfo.h is included for the CharaColliBase RTTI data that
 * its never-called stand-in function emits at the start of .rodata, .data and .sdata (0x804CD8F0,
 * 0x8053B900, 0x805E8510 in USA (GUPE8P)), as in AirWingCamera.cpp; this file does not use
 * CharaColliBase directly. Revisit when the original inline function behind that RTTI data is
 * found. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TVehicleCamera.h"

#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/PJSCameraCollision.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Camera::CameraModeUser;

namespace Vehicle {

TVehicleCamera::TVehicleCamera(const Fn8040Vector3 *position, const UnkRotation3 *rotation,
                               const Fn8040Vector3 *offset) {
    m_camera = fn_80009704(0, 0);
    m_camera->field_0xAC = CameraSwitchCallback(boost::bind(&TVehicleCamera::OnEnter, this, _1));
    m_camera->m_callback = CameraUpdateCallback(boost::bind(&TVehicleCamera::OnUpdate, this, _1));
    m_camera->field_0xB8 = CameraSwitchCallback(boost::bind(&TVehicleCamera::OnLeave, this, _1));
    m_request = fn_801CED24(m_camera, 0, 0, 0, -1, 0, 0);

    m_target.m_position = position;
    m_target.m_rotation = rotation;
    m_target.m_offset = *offset;
    m_distance = fn_8040CF50(*offset);
    m_first = true;
    m_collision = fn_801C6EB0();
}

TVehicleCamera::~TVehicleCamera() {
    fn_801CEAD4(m_request);
    fn_80009618(m_camera);
}

void TVehicleCamera::OnEnter(CameraModeUser::SwitchEventArgs &args) {
    (void)args;
}

void TVehicleCamera::OnLeave(CameraModeUser::SwitchEventArgs &args) {
    (void)args;
}

/* The share of the remaining way that the camera moves on each update (placeholder name). */
static float lbl_805E8528 = 0.025f;

void TVehicleCamera::OnUpdate(CameraModeUser::UpdateEventArgs &args) {
    (void)args;

    Fn8040Vector3 offset(fn_8040D0AC(m_target.m_offset, m_target.m_rotation->y));
    offset = fn_8040D118(offset, m_target.m_rotation->x);
    offset = fn_8040D044(offset, m_target.m_rotation->z);
    Fn8040Vector3 target(offset + *m_target.m_position);

    if (m_first) {
        m_cameraPosition = target;
        m_first = false;
    } else {
        /* The original assigns the sum to a declared vector (the assignment at 0x801B788C)
         * where it copy-constructs the other two. */
        Fn8040Vector3 moved;
        moved = target * lbl_805E8528 + m_cameraPosition * (1.0f - lbl_805E8528);
        /* fn_8040CEE8 returns the zero vector for a direction shorter than 1e-6, which puts the
         * camera on the position itself. */
        Fn8040Vector3 direction(moved - *m_target.m_position);
        m_cameraPosition = *m_target.m_position + fn_8040CEE8(direction) * m_distance;
    }

    m_camera->SetPoints(m_cameraPosition, *m_target.m_position);
    /* The process runs only when the pointer holds one (it is tested; fn_801C6EB0 sets it). */
    if (m_collision) {
        m_collision->UnkSlot1(m_camera.get(), m_target.m_position, &m_cameraPosition);
    }
}

} // namespace Vehicle
