#ifndef GAME_CAMERAMODEFIXLOOK2_H
#define GAME_CAMERAMODEFIXLOOK2_H

#include "Game/CameraModeUser.h"
#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

/* The object that PJSCamera::CameraModeFixLook2 owns at 0xB4 (placeholder name after its
 * constructor, USA (GUPE8P) 0x801C1804; the original class is unknown). It holds the second end of
 * the segment along which UnkSlot1 measures the target's fraction, the end point for the fraction
 * 1, the two pairs of floats that UnkSlot1 interpolates between by that fraction, and the fraction
 * of the last update. CameraModeFixLook2's constructor overwrites the four floats and the two
 * vectors from its copy of the parameter block. */
struct UnkFixLook2State_801C1804 {
    /* 0x801C1804: the behind offsets from the file's static float of 60, the head offsets from the
     * one of 10, field_0x10 from lbl_8056EE28, field_0x1C from lbl_8056EE34 and currentRate 0. */
    UnkFixLook2State_801C1804();
    /* Empty. Declared in the class (inferred): boost::checked_delete for this class is called out
     * of line (0x801C16C0, called at 0x801C1694 in the scoped pointer's destructor). This compiler
     * keeps checked_delete out of line when its delete calls an inline destructor; without a
     * declared destructor it is expanded into the scoped pointer's destructor (measured). */
    ~UnkFixLook2State_801C1804() {}

    /* The E3 2005 prototype (G9SJ8P) displays the four floats as "Boffset1", "Hoffset1", "Boffset2"
     * and "Hoffset2" and the last member as "CurrentRate" (0x8021961C). The names are inferred from
     * these labels and from "BehindOfst" and "HeadOfst" of CameraModeFixLook. */
    /* The factor along the unit direction from the end point to the target point that UnkSlot1
     * adds to the target point for the start point, at the fraction 0 (behindOffset1) and 1
     * (behindOffset2). */
    /* 0x00 */ float behindOffset1;
    /* The factor of the target's vector at 0x30 that UnkSlot1 adds to the target's vector at 0x0
     * for the target point, at the fraction 0 (headOffset1) and 1 (headOffset2). */
    /* 0x04 */ float headOffset1;
    /* 0x08 */ float behindOffset2;
    /* 0x0C */ float headOffset2;
    /* The second end of the segment; the first is the eye point of the mode's copy of the
     * parameter block. */
    /* 0x10 */ Vector3 field_0x10;
    /* The end point at the fraction 1; at the fraction 0 it is the look point of the mode's copy
     * of the parameter block. */
    /* 0x1C */ Vector3 field_0x1C;
    /* The fraction that UnkSlot1 used last. */
    /* 0x28 */ float currentRate;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    UnkFixLook2State_801C1804(const UnkFixLook2State_801C1804 &);
    UnkFixLook2State_801C1804 &operator=(const UnkFixLook2State_801C1804 &);
};
CHECK_OFFSETOF(UnkFixLook2State_801C1804, field_0x10, 0x10);
CHECK_OFFSETOF(UnkFixLook2State_801C1804, field_0x1C, 0x1C);
CHECK_OFFSETOF(UnkFixLook2State_801C1804, currentRate, 0x28);
CHECK_SIZEOF(UnkFixLook2State_801C1804, 0x2C);

/* PJSCamera::CameraModeFixLook2 (class name from RTTI): a camera mode that measures where the
 * target of its camera unit lies along a segment and, by that fraction, interpolates its end point
 * and the two factors with which it places its start point, as CameraModeFixLook does with fixed
 * ones; then it runs its collision process when it has one. Create allocates 0xB8 bytes. The
 * virtual functions are declared in the order of its vtable (0x8053C038). */
class CameraModeFixLook2 : public PJSCameraMode {
  public:
    /* 0x801C16E8. */
    CameraModeFixLook2(const UnkCameraModeParams_8000EBB0 *params, int arg1);
    /* Creates a mode with new (0x801C1330; name inferred). PJSCameraFactory's constructor
     * registers it with the id 0xD and the name "FixLook2" (0x801D0618). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns 0xD, the id of this mode in PJSCameraFactory (0x801C1328). */
    virtual int UnkSlot0();
    /* 0x801C1410. */
    virtual void UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *entry, float arg1);
    /* 0x801C1384. */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* Does nothing (0x801C1380). */
    virtual void UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* 0x801C1600. */
    virtual ~CameraModeFixLook2();

    /* The shared pointer to the collision process: UnkSlot2 empties it or assigns it the result
     * of a process factory (null when the factory's allocation failed), and UnkSlot1 runs the
     * process when it is not null (name inferred). */
    /* 0xAC */ boost::shared_ptr<Collision::ProcessBase> m_process;
    /* The state: the constructor allocates it and then writes to it without checking for a null
     * result (a failed allocation leaves the pointer null), and the destructor deletes it through
     * the scoped pointer (0x801C1630). */
    /* 0xB4 */ boost::scoped_ptr<UnkFixLook2State_801C1804> field_0xB4;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    CameraModeFixLook2(const CameraModeFixLook2 &);
    CameraModeFixLook2 &operator=(const CameraModeFixLook2 &);
};
CHECK_OFFSETOF(CameraModeFixLook2, m_process, 0xAC);
CHECK_OFFSETOF(CameraModeFixLook2, field_0xB4, 0xB4);
CHECK_SIZEOF(CameraModeFixLook2, 0xB8);

} // namespace PJSCamera

#endif
