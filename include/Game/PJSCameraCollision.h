#ifndef GAME_PJSCAMERACOLLISION_H
#define GAME_PJSCAMERACOLLISION_H

#include "Game/BitSet.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* Addresses in this header are USA (GUPE8P). */

namespace PJSCamera {
namespace Collision {

/* PJSCamera::Collision::ProcessBase (class name from RTTI): the base class of the collision
 * processes that the camera code owns through a shared pointer and runs after it has placed the
 * mode's points (CameraModeFixLook, 0x801C11FC-0x801C1220).
 * Its vtable (0x8053C284) holds the destructor (0x801C6E68) and two null (pure) slots. The UnkSlot
 * names are placeholders; the parameter kinds follow the implementations and the callers named
 * in the comments. The parameter names and the bool result are inferred: both implementations
 * return fn_801C7A20's result (0 or 1) or 0, and the callers named here do not use it. */
class ProcessBase {
  public:
    virtual ~ProcessBase() {}
    /* Resets the process (inferred from ProcessDeltaMoveNoLook's implementation, which its
     * constructor calls). */
    virtual void UnkSlot0() = 0;
    /* Runs the process for the camera mode. CameraModeFixLook (call at 0x801C1220) passes the
     * point it computed from its target object and that object's vector at 0x0; the code that
     * calls at 0x801B7924 passes the vector that its pointer at 0x18 refers to and its own vector
     * at 0x34. */
    virtual bool UnkSlot1(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 *first,
                          const Vector3 *second) = 0;
};
CHECK_SIZEOF(ProcessBase, 0x4);

/* PJSCamera::Collision::ProcessDeltaMoveNoLook (class name from RTTI; base ProcessBase). It
 * remembers the mode's start point after each run. The first run after UnkSlot0 runs the test of
 * fn_801C7A20; later runs return 0 while the start point has not moved, and otherwise run that
 * test only when fn_801C7C70 returns an object for the movement (else 0). Created by
 * fn_801C68E8. */
class ProcessDeltaMoveNoLook : public ProcessBase {
  public:
    /* 0x801C6E08: calls UnkSlot0 through the vtable. */
    ProcessDeltaMoveNoLook();
    /* 0x801C6DAC. */
    virtual ~ProcessDeltaMoveNoLook();
    /* 0x801C6D60: clears the flags, sets bit 0 and stores g_zeroVector as the last start point. */
    virtual void UnkSlot0();
    /* 0x801C6D1C. */
    virtual bool UnkSlot1(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 *first,
                          const Vector3 *second);
    /* 0x801C6A98. */
    bool fn_801C6A98(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 *first,
                     const Vector3 *second);

    /* Bit 0 is set by UnkSlot0 and cleared by the next run (behaviour from those functions). */
    /* 0x4 */ BitSet32 m_flags;
    /* The mode's start point after the last run (name inferred). */
    /* 0x8 */ Vector3 m_lastStart;
};
CHECK_OFFSETOF(ProcessDeltaMoveNoLook, m_flags, 0x4);
CHECK_OFFSETOF(ProcessDeltaMoveNoLook, m_lastStart, 0x8);
CHECK_SIZEOF(ProcessDeltaMoveNoLook, 0x14);

/* PJSCamera::Collision::ProcessRay2Eye (class name from RTTI; base ProcessBase): runs the test of
 * fn_801C7A20 every time. Created by fn_801C6EB0. */
class ProcessRay2Eye : public ProcessBase {
  public:
    /* The destructor is the implicit one (its copy is at 0x801C702C). */

    /* Does nothing (0x801C71C0). */
    virtual void UnkSlot0() {}
    /* 0x801C70D8. */
    virtual bool UnkSlot1(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 *first,
                          const Vector3 *second);
};
CHECK_SIZEOF(ProcessRay2Eye, 0x4);

} // namespace Collision
} // namespace PJSCamera

extern "C" {
/* Create a ProcessDeltaMoveNoLook (fn_801C68E8) and a ProcessRay2Eye (fn_801C6EB0) and return
 * the new object in a shared pointer to the base class (behaviour from their bodies).
 * CameraModeFixLook stores the result in its shared pointer at 0xB4 through that pointer type's
 * assignment (0x801C1080, 0x801C10A4). */
boost::shared_ptr<PJSCamera::Collision::ProcessBase> fn_801C68E8(void);
boost::shared_ptr<PJSCamera::Collision::ProcessBase> fn_801C6EB0(void);
}

#endif
