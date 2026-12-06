#ifndef GAME_ADJUSTLINERLOCAL_H
#define GAME_ADJUSTLINERLOCAL_H

#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::AdjustLinerLocal (class name from RTTI): the camera adjuster with the id 2 in
 * PJSCameraFactory. Create allocates 0xCC bytes. The virtual functions are declared in the order
 * of its vtable (0x8053C35C). */
class AdjustLinerLocal : public SonicteamUSA::System::Camera::CameraAdjust {
  public:
    /* 0x801CFAEC. */
    AdjustLinerLocal(const UnkCameraParams_8000B31C &params);
    /* Creates an adjuster with new (0x801CF758; name inferred). PJSCameraFactory's constructor
     * registers it with the id 2 (0x801D0678). */
    static SonicteamUSA::System::Camera::CameraAdjust *
    Create(const UnkCameraParams_8000B31C &params);

    /* Returns 2 (0x801CF750). */
    virtual int UnkSlot0();
    /* 0x801CF9C4. */
    virtual void UnkSlot1(const UnkCameraModePoints_8000AA70 *points,
                          SonicteamUSA::System::Camera::CameraMode *mode);
    /* 0x801CF7A0. */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraMode *mode, float arg1);
    /* 0x801CFA94. */
    virtual ~AdjustLinerLocal();

    /* UnkSlot1 stores the start point of the record at 0x30 minus the vector at 0x40 of the object
     * that fn_801CFA4C returns for the mode's word at 0xA0. */
    /* 0xB0 */ Fn8040Vector3 field_0xB0;
    /* UnkSlot1 stores the end point of the record at 0x30 minus its start point, normalised with
     * fn_8040CE74, and the length before normalisation in field_0xC8. */
    /* 0xBC */ Fn8040Vector3 field_0xBC;
    /* 0xC8 */ float field_0xC8;
};
CHECK_SIZEOF(AdjustLinerLocal, 0xCC);

} // namespace PJSCamera

#endif
