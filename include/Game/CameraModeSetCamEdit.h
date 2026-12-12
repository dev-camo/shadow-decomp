#ifndef GAME_CAMERAMODESETCAMEDIT_H
#define GAME_CAMERAMODESETCAMEDIT_H

#include "Game/CameraModeUser.h"
#include "Game/PJSCameraMode.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeSetCamEdit (class name from RTTI): a camera mode that moves its end point,
 * or turns its start point around the end point, with the floats and bits of the first element of
 * fn_80051734's object. Create allocates 0xD4 bytes. The virtual
 * functions are declared in the order of its vtable (0x8053C160). */
class CameraModeSetCamEdit : public PJSCameraMode {
  public:
    /* 0x801C5CD4. */
    CameraModeSetCamEdit(const UnkCameraModeParams_8000EBB0 *params, int arg1);
    /* Creates a mode with new (0x801C55DC; name inferred). PJSCameraFactory's constructor
     * registers it with the id 6 and the name "SetCamEdit" (0x801D0558). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns 6, the id of this mode in PJSCameraFactory (0x801C55D4). */
    virtual int UnkSlot0();
    /* Calls fn_801C593C when field_0xD0 is not 0, otherwise fn_801C562C (0x801C5C48). */
    virtual void UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *entry, float arg1);
    /* Do nothing (0x801C5C44, 0x801C5C40). */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry);
    virtual void UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* 0x801C5C7C. */
    virtual ~CameraModeSetCamEdit();

    /* The two updates that UnkSlot1 chooses between (0x801C562C, 0x801C593C). */
    void fn_801C562C();
    void fn_801C593C();

    /* The angles in radians by which the updates rotate the offset of the start point from the
     * end point: x about the x axis, then y about the y axis (z is only cleared). */
    /* 0xAC */ UnkRotation3 field_0xAC;
    /* The factor of the movement of the end point and of the change of field_0xBC (2.5 after
     * construction). */
    /* 0xB8 */ float field_0xB8;
    /* The z of the start point's offset from the end point before the offset is rotated by
     * field_0xAC.x and then field_0xAC.y (100 after construction). The updates add a signed
     * amount to it with no clamp (USA (GUPE8P) 0x801C5754-0x801C575C and
     * 0x801C5B10-0x801C5B18), so it can become 0 or negative; the paths that take the angles
     * from the points store the measured distance between the points instead (0x801C58DC,
     * 0x801C5BF8). */
    /* 0xBC */ float field_0xBC;
    /* Flags of fn_801C593C, all 1 after construction: field_0xC0 enables the movement of the end
     * point; field_0xC4 enables the turns and the change of field_0xBC, which also need
     * field_0xC8 and field_0xCC respectively, and the placement of the start point by field_0xAC
     * and field_0xBC (otherwise both are taken from the points). UnkSlot1 tests field_0xD0. */
    /* 0xC0 */ int field_0xC0;
    /* 0xC4 */ int field_0xC4;
    /* 0xC8 */ int field_0xC8;
    /* 0xCC */ int field_0xCC;
    /* 0xD0 */ int field_0xD0;
};
CHECK_OFFSETOF(CameraModeSetCamEdit, field_0xAC, 0xAC);
CHECK_OFFSETOF(CameraModeSetCamEdit, field_0xB8, 0xB8);
CHECK_OFFSETOF(CameraModeSetCamEdit, field_0xBC, 0xBC);
CHECK_OFFSETOF(CameraModeSetCamEdit, field_0xC0, 0xC0);
CHECK_OFFSETOF(CameraModeSetCamEdit, field_0xD0, 0xD0);
CHECK_SIZEOF(CameraModeSetCamEdit, 0xD4);

} // namespace PJSCamera

#endif
