#ifndef GAME_CAMERAMODESETEDITOR_H
#define GAME_CAMERAMODESETEDITOR_H

#include "Game/CameraModeUser.h"
#include "Game/PJSCameraMode.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeSetEditor (class name from RTTI): a camera mode that turns and moves with
 * the floats and bits of the first element of fn_80051734's object and looks at its end point
 * from a distance. Create allocates 0xC0 bytes. The virtual functions are declared in the order
 * of its vtable (0x8053C1A0). */
class CameraModeSetEditor : public PJSCameraMode {
  public:
    /* 0x801C6004. */
    CameraModeSetEditor(const UnkCameraModeParams_8000EBB0 *params, int arg1);
    /* Creates a mode with new (0x801C5D58; name inferred). PJSCameraFactory's constructor
     * registers it with the id 5 and the name "SetEditor" (0x801D053C). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns 5, the id of this mode in PJSCameraFactory (0x801C5D50). */
    virtual int UnkSlot0();
    /* 0x801C5DB0. */
    virtual void UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *entry, float arg1);
    /* Do nothing (0x801C5DAC, 0x801C5DA8). */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry);
    virtual void UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* 0x801C5FAC. */
    virtual ~CameraModeSetEditor();

    /* The angles in radians that UnkSlot1 rotates the offset of the start point by: x about the
     * x axis, then y about the y axis (z is only cleared). */
    /* 0xAC */ UnkRotation3 field_0xAC;
    /* The factor of UnkSlot1's movement of the end point's x and z (10 after construction); its
     * movement of the y uses the constant -10 instead. */
    /* 0xB8 */ float field_0xB8;
    /* The z of the start point's offset from the end point before the offset is rotated by
     * field_0xAC.x and then field_0xAC.y (100 after construction). UnkSlot1 adds twice field_0x14
     * of the first element of fn_80051734's object to it with no clamp (USA (GUPE8P)
     * 0x801C5EEC-0x801C5EF4), so nothing keeps it positive. */
    /* 0xBC */ float field_0xBC;
};
CHECK_OFFSETOF(CameraModeSetEditor, field_0xAC, 0xAC);
CHECK_OFFSETOF(CameraModeSetEditor, field_0xB8, 0xB8);
CHECK_OFFSETOF(CameraModeSetEditor, field_0xBC, 0xBC);
CHECK_SIZEOF(CameraModeSetEditor, 0xC0);

} // namespace PJSCamera

#endif
