#ifndef GAME_CAMERAMODEFIXEYE2_H
#define GAME_CAMERAMODEFIXEYE2_H

#include "Game/PJSCameraMode.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

/* The object that PJSCamera::CameraModeFixEye2 owns (placeholder name after its constructor at
 * USA (GUPE8P) 0x801C0F90; the original class is unknown): the two ends of the segment that the
 * mode moves its start point along and the clamped fraction of the last point on it. */
struct UnkFixEye2Segment_801C0F90 {
    /* 0x801C0F90: copies lbl_8056EE28 into both ends and clears the fraction. Its only caller is
     * the mode's constructor. */
    UnkFixEye2Segment_801C0F90();
    /* Empty. Declared in the class (inferred): boost::checked_delete for this class is called out
     * of line (0x801C0E68, called at 0x801C0E3C in the scoped pointer's destructor). This compiler
     * keeps checked_delete out of line when its delete expression expands a declared inline
     * destructor; without a declared destructor, checked_delete is expanded into the scoped
     * pointer's destructor (measured). */
    ~UnkFixEye2Segment_801C0F90() {}

    /* The E3 2005 prototype (G9SJ8P) displays them as "Eye1", "Eye2" and "CurrentRate" (0x80218C60;
     * names inferred from these labels). */
    /* 0x00 */ Vector3 eye1;
    /* 0x0C */ Vector3 eye2;
    /* 0x18 */ float currentRate;
};
CHECK_SIZEOF(UnkFixEye2Segment_801C0F90, 0x1C);

/* PJSCamera::CameraModeFixEye2 (class name from RTTI): a camera mode that keeps its start point on
 * a segment and takes its end point from the target information of its camera unit. Create
 * allocates 0xB0 bytes. The virtual functions are declared in the order of its vtable
 * (0x8053BFB8). */
class CameraModeFixEye2 : public PJSCameraMode {
  public:
    /* 0x801C0E90. */
    CameraModeFixEye2(const SonicteamUSA::System::Camera::CameraModeParam *params, int arg1);
    /* Creates a mode with new (0x801C0CA4; name inferred). PJSCameraFactory's constructor
     * registers it with the id 12 (0x801D05FC). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int arg1);

    /* Returns 12, the id of this mode in PJSCameraFactory (0x801C0C9C). */
    virtual int UnkSlot0();
    /* 0x801C0CFC. */
    virtual void UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *entry, float arg1);
    /* Do nothing (0x801C0CF8, 0x801C0CF4). */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry);
    virtual void UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* 0x801C0DB4. */
    virtual ~CameraModeFixEye2();

    /* 0xAC */ boost::scoped_ptr<UnkFixEye2Segment_801C0F90> field_0xAC;
};
CHECK_OFFSETOF(CameraModeFixEye2, field_0xAC, 0xAC);
CHECK_SIZEOF(CameraModeFixEye2, 0xB0);

} // namespace PJSCamera

#endif
