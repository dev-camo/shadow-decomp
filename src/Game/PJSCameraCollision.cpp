/* The PJSCamera collision processes (described in Game/PJSCameraCollision.h), USA (GUPE8P)
 * 0x801C68E8-0x801C72B8. File name inferred from the namespace. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/PJSCameraCollision.h"
#include "Game/CameraMode.h"
#include "Game/MetersToUnits.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/PJSCameraObstacle.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::Collision::ProcessBase;
using PJSCamera::Collision::ProcessDeltaMoveNoLook;
using PJSCamera::Collision::ProcessRay2Eye;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Collision::CollisionResult;

/* The margin that both processes pass to fn_801C7A20 and by which ProcessDeltaMoveNoLook lengthens
 * the movement it tests (name inferred). */
static const float s_margin = MetersToUnits(0.2f);

bool ProcessRay2Eye::UnkSlot1(CameraMode *mode, const Vector3 *first, const Vector3 *second) {
    return fn_801C7A20(mode, first, second, s_margin);
}

extern "C" boost::shared_ptr<ProcessBase> fn_801C6EB0(void) {
    return boost::shared_ptr<ProcessBase>(new ProcessRay2Eye);
}

ProcessDeltaMoveNoLook::ProcessDeltaMoveNoLook() {
    UnkSlot0();
}

ProcessDeltaMoveNoLook::~ProcessDeltaMoveNoLook() {}

void ProcessDeltaMoveNoLook::UnkSlot0() {
    m_flags.Clear();
    m_flags.Set(0);
    m_lastEye = g_zeroVector;
}

/* Runs fn_801C6A98 and then remembers the mode's eye. */
bool ProcessDeltaMoveNoLook::UnkSlot1(CameraMode *mode, const Vector3 *first,
                                      const Vector3 *second) {
    bool result = fn_801C6A98(mode, first, second);

    m_lastEye = mode->m_view.m_eye;
    return result;
}

/* With bit 0 of the flags set (after UnkSlot0), runs fn_801C7A20, clears the bit and returns
 * fn_801C7A20's result. Otherwise returns false when all three components of the mode's eye equal
 * the last eye's. Else it normalises the movement in place (Vector3::Normalize, which leaves the
 * zero vector when the movement is too short), scales it by the movement's length plus s_margin and
 * returns false when fn_801C7C70 returns null for the segment from the last eye to that point plus
 * the scaled movement; otherwise it returns fn_801C7A20's result. A movement too short to normalise
 * leaves the segment's end equal to the last eye, so fn_801C7C70 returns null without a test and
 * the result is false. */
bool ProcessDeltaMoveNoLook::fn_801C6A98(CameraMode *mode, const Vector3 *first,
                                         const Vector3 *second) {
    if (m_flags.Test(0)) {
        bool result = fn_801C7A20(mode, first, second, s_margin);

        m_flags.Reset(0);
        return result;
    }

    Vector3 eye(mode->m_view.m_eye);
    /* The original sets a bool from the three comparisons and then tests it (0x801C6B14-0x801C6B4C);
     * the comparisons written in the if condition branch on each one instead (0x10 bytes shorter,
     * measured). */
    bool unchanged = eye.x == m_lastEye.x && eye.y == m_lastEye.y && eye.z == m_lastEye.z;

    if (unchanged) {
        return false;
    }

    Vector3 movement(eye - m_lastEye);
    float length = movement.Length();

    movement.Normalize();
    movement *= length + s_margin;

    const Vector3 &end = m_lastEye + movement;
    boost::shared_ptr<CollisionResult> hit(fn_801C7C70(&m_lastEye, &end));

    if (!hit) {
        return false;
    }
    return fn_801C7A20(mode, first, second, s_margin);
}

extern "C" boost::shared_ptr<ProcessBase> fn_801C68E8(void) {
    return boost::shared_ptr<ProcessBase>(new ProcessDeltaMoveNoLook);
}
