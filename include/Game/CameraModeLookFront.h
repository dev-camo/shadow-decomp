#ifndef GAME_CAMERAMODELOOKFRONT_H
#define GAME_CAMERAMODELOOKFRONT_H

#include "Game/CameraModeUser.h"
#include "Game/PJSCameraMode.h"
#include "Game/Player.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

class CameraModeLookFront;

/* The object that PJSCamera::CameraModeLookFront owns at 0xAC (placeholder name after its
 * constructor, USA (GUPE8P) 0x801C557C; the original class is unknown). It keeps the direction
 * that the camera looks along and turns it towards the player's vector at 0x18. The six floats
 * are its parameters: the constructor sets them and CameraModeLookFront's constructor overwrites
 * them with the first six of the parameter block's m_float when there is one. Recovered view: the
 * word at 0x24 is not accessed by the recovered code. */
struct UnkLookFrontState_801C557C {
    /* 0x801C557C: the first three floats from the file's static floats (200, 25 and 5), the
     * other three 120, 60 and 155. */
    UnkLookFrontState_801C557C();
    /* Empty. Declared in the class (inferred): boost::checked_delete for this class is called out
     * of line (0x801C50A8, called at 0x801C507C in the scoped pointer's destructor). This
     * compiler keeps checked_delete out of line when its delete calls an inline destructor;
     * without a declared destructor it is expanded into the scoped pointer's destructor
     * (measured). */
    ~UnkLookFrontState_801C557C() {}

    /* 0x801C51D4. */
    void fn_801C51D4(CameraModeLookFront *mode, boost::shared_ptr<Player::Player> player,
                     float arg2);
    /* 0x801C5330. */
    void fn_801C5330(const Vector3 *target, float maxYaw, float maxPitch);

    /* The distance of the end point ahead of the player along field_0x18. */
    /* 0x00 */ float field_0x0;
    /* The distance of the start point from the raised point, away from the end point. */
    /* 0x04 */ float field_0x4;
    /* The height of the raised point above the player, along PlayerBase::GetUp's vector. */
    /* 0x08 */ float field_0x8;
    /* The turn rates in degrees that fn_801C51D4 scales by its float argument, for the yaw
     * (field_0xC) and the pitch (field_0x10). */
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* The yaw difference in degrees above which fn_801C5330 sets its yaw angle to 0, before
     * limiting that angle to maxYaw. */
    /* 0x14 */ float field_0x14;
    /* The direction that the camera looks along (normalised by UnkSlot2 and at the end of
     * fn_801C5330). */
    /* 0x18 */ Vector3 field_0x18;
    /* 0x24 */ u8 field_0x24[0x28 - 0x24];

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    UnkLookFrontState_801C557C(const UnkLookFrontState_801C557C &);
    UnkLookFrontState_801C557C &operator=(const UnkLookFrontState_801C557C &);
};
CHECK_OFFSETOF(UnkLookFrontState_801C557C, field_0x18, 0x18);
CHECK_SIZEOF(UnkLookFrontState_801C557C, 0x28);

/* PJSCamera::CameraModeLookFront (class name from RTTI): a camera mode that follows the player
 * whose character info PlayerManager::GetPlayerByUser returns for the mode's word at 0xA0, looking
 * ahead along a direction that turns towards the player's vector at 0x18. Create allocates 0xB0
 * bytes. The virtual functions are declared in the order of its vtable (0x8053C120). */
class CameraModeLookFront : public PJSCameraMode {
  public:
    /* 0x801C50D0. */
    CameraModeLookFront(const UnkCameraModeParams_8000EBB0 *params, int arg1);
    /* Creates a mode with new (0x801C4D68; name inferred). PJSCameraFactory's constructor
     * registers it with the id 0xB and the name "LookFront" (0x801D05C8). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns 0xB, the id of this mode in PJSCameraFactory (0x801C4D60). */
    virtual int UnkSlot0();
    /* 0x801C4EEC. */
    virtual void UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *entry, float arg1);
    /* 0x801C4DBC. */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* Does nothing (0x801C4DB8). */
    virtual void UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* 0x801C4FF4. */
    virtual ~CameraModeLookFront();

    /* 0xAC */ boost::scoped_ptr<UnkLookFrontState_801C557C> field_0xAC;
};
CHECK_OFFSETOF(CameraModeLookFront, field_0xAC, 0xAC);
CHECK_SIZEOF(CameraModeLookFront, 0xB0);

} // namespace PJSCamera

#endif
