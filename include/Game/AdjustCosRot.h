#ifndef GAME_ADJUSTCOSROT_H
#define GAME_ADJUSTCOSROT_H

#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/Geometry.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::AdjustCosRot (class name from RTTI): the camera adjuster that PJSCameraFactory
 * registers under "CosRot" with the id 4. It moves the camera from its old points to the mode's
 * by rotating the offsets about the up direction, with a cosine ease. The virtual functions are
 * declared in the order of its vtable (0x8055F79C). */
class AdjustCosRot : public SonicteamUSA::System::Camera::CameraAdjust {
  public:
    /* 0x80358F04. */
    AdjustCosRot(const UnkCameraParams_8000B31C &params);
    /* Creates an adjuster with new (0x80358BD0; name inferred, as for the other adjusters).
     * PJSCameraFactory's constructor registers it with the id 4. */
    static SonicteamUSA::System::Camera::CameraAdjust *
    Create(const UnkCameraParams_8000B31C &params);

    /* Returns 4 (0x80358BC8). */
    virtual int UnkSlot0();
    /* 0x80358E24. */
    virtual void UnkSlot1(const UnkCameraModePoints_8000AA70 *points,
                          SonicteamUSA::System::Camera::CameraMode *mode);
    /* 0x80358C54. */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraMode *mode, float arg1);
    /* Eases arg0 / arg1 with a half cosine wave: 0 at 0, 1 at 1 (0x80358C18). */
    virtual float UnkSlot3(float arg0, float arg1);
    /* 0x80358EAC. */
    virtual ~AdjustCosRot();

    /* UnkSlot1 stores the start point of the record at 0x30 minus the vector at 0x40 of the part at
     * 0xF8 of the mode's camera unit (member names below inferred from UnkSlot1 and UnkSlot2). */
    /* 0xB0 */ Vector3 m_startOffset;
    /* UnkSlot1 stores the end point of the record at 0x30 minus its start point, normalised with
     * Vector3::Normalize, and the length before normalisation in m_distance. */
    /* 0xBC */ Vector3 m_direction;
    /* 0xC8 */ float m_distance;
};
CHECK_SIZEOF(AdjustCosRot, 0xCC);

} // namespace PJSCamera

#endif
