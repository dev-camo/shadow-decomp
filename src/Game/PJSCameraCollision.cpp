/* The PJSCamera collision processes (described in Game/PJSCameraCollision.h), USA (GUPE8P)
 * 0x801C68E8-0x801C72B8. File name inferred from the namespace. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/PJSCameraCollision.h"
#include "Game/CameraModeUser.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_801C7A20.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"

using PJSCamera::Collision::ProcessBase;
using PJSCamera::Collision::ProcessDeltaMoveNoLook;
using PJSCamera::Collision::ProcessRay2Eye;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Collision::CollisionResult;

/* The margin that both processes pass to fn_801C7A20 and by which ProcessDeltaMoveNoLook lengthens
 * the movement it tests (name inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown way the original
 * initialises this float at startup. The original's static initialiser (0x801C72AC) stores it to
 * .sbss; a constant initialiser would give initialised data and no store. Revisit when the
 * original initialiser expression is found. */
static const float s_margin = UnkStartupFloat_800E2570(2.0f).value;

bool ProcessRay2Eye::UnkSlot1(CameraMode *mode, const Fn8040Vector3 *first,
                              const Fn8040Vector3 *second) {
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
    m_lastStart = lbl_805E07A0;
}

/* Runs fn_801C6A98 and then remembers the mode's start point. */
bool ProcessDeltaMoveNoLook::UnkSlot1(CameraMode *mode, const Fn8040Vector3 *first,
                                      const Fn8040Vector3 *second) {
    bool result = fn_801C6A98(mode, first, second);

    m_lastStart = mode->m_points.m_start;
    return result;
}

/* With bit 0 of the flags set (after UnkSlot0), runs fn_801C7A20, clears the bit and returns
 * fn_801C7A20's result. Otherwise returns false when all three components of the mode's start
 * point equal the last start point's. Else it normalises the movement in place (fn_8040CE74, which
 * leaves the zero vector when the movement is too short), scales it by the movement's length plus
 * s_margin and returns false when fn_801C7C70 returns null for the segment from the last start
 * point to that point plus the scaled movement; otherwise it returns fn_801C7A20's result. A
 * movement too short to normalise leaves that end point equal to the last start point, so
 * fn_801C7C70 returns null without a test and the result is false. */
bool ProcessDeltaMoveNoLook::fn_801C6A98(CameraMode *mode, const Fn8040Vector3 *first,
                                         const Fn8040Vector3 *second) {
    if (m_flags.Test(0)) {
        bool result = fn_801C7A20(mode, first, second, s_margin);

        m_flags.Reset(0);
        return result;
    }

    Fn8040Vector3 start(mode->m_points.m_start);
    /* The original sets a bool from the three comparisons and then tests it (0x801C6B14-0x801C6B4C);
     * the comparisons written in the if condition branch on each one instead (0x10 bytes shorter,
     * measured). */
    bool unchanged =
        start.x == m_lastStart.x && start.y == m_lastStart.y && start.z == m_lastStart.z;

    if (unchanged) {
        return false;
    }

    Fn8040Vector3 movement(start - m_lastStart);
    float length = fn_8040CF50(movement);

    fn_8040CE74(&movement);
    fn_8040CE38(&movement, length + s_margin);

    const Fn8040Vector3 &end = m_lastStart + movement;
    boost::shared_ptr<CollisionResult> hit(fn_801C7C70(&m_lastStart, &end));

    if (!hit) {
        return false;
    }
    return fn_801C7A20(mode, first, second, s_margin);
}

extern "C" boost::shared_ptr<ProcessBase> fn_801C68E8(void) {
    return boost::shared_ptr<ProcessBase>(new ProcessDeltaMoveNoLook);
}
