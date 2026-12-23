#ifndef GAME_CAMERATARGETINFO_H
#define GAME_CAMERATARGETINFO_H

#include "Game/Vector3.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraTargetInfo (class name from RTTI, no bases). Its
 * constructor (0x80286F1C) only stores the vtable (0x8054E678) at 0x3C, after five vectors that
 * PJSCameraTargetInfo's UnkSlot0 assigns. The vtable leaves the first two slots null (pure); the
 * third is the destructor (0x80286ED4). The UnkSlot names are placeholders. */
class CameraTargetInfo {
  public:
    /* 0x80286F1C. */
    CameraTargetInfo();

    /* The stage camera of the North American Xbox release checks its three floats before it updates
     * its flags and prints "CameraTargetPos is NAN!" when one is not a number (0x162080, USA
     * (GUPE8P) 0x801CB408). */
    /* 0x00 */ Vector3 m_cameraTargetPos;
    /* 0x0C */ Vector3 field_0xC;
    /* 0x18 */ Vector3 field_0x18;
    /* 0x24 */ Vector3 field_0x24;
    /* 0x30 */ Vector3 field_0x30;
    /* 0x3C: vtable */

    virtual void UnkSlot0() = 0;
    /* PJSCameraTargetInfo's implementation passes this object and its argument to 0x801C4198,
     * which copies the second object's members into the first, including the members that only
     * PJSCameraTargetInfo has (0x40-0x50). The base-class pointer parameter is inferred. */
    virtual void UnkSlot1(const CameraTargetInfo *other) = 0;
    /* 0x80286ED4. */
    virtual ~CameraTargetInfo();
};
CHECK_SIZEOF(CameraTargetInfo, 0x40);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
