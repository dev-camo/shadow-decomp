#ifndef GAME_CAMERAMODEFIXLOOKCHAR_H
#define GAME_CAMERAMODEFIXLOOKCHAR_H

#include "Game/CameraModeUser.h"
#include "Game/PJSCameraCollision.h"
#include "Game/PJSCameraMode.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace PJSCamera {

/* PJSCamera::CameraModeFixLookChar (class name from RTTI): a camera mode that sets its end point to
 * a point fixed relative to one character info (field_0xB4) and its start point on the line from
 * that end point through a point above a second character info, the one that
 * PlayerManager::GetPlayerByUser returns for the mode's word at 0xA0; then it runs its collision
 * process when it has one. Create allocates 0xD0 bytes. The virtual functions are declared in the
 * order of its vtable (0x80542670). */
class CameraModeFixLookChar : public PJSCameraMode {
  public:
    /* 0x801FAA04. */
    CameraModeFixLookChar(const UnkCameraModeParams_8000EBB0 *params, int arg1);
    /* Creates a mode with new (0x801FA718; name inferred). PJSCameraFactory's constructor
     * registers it with the id 0xE and the name "FixLookChar" (0x801D0634). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const UnkCameraModeParams_8000EBB0 *params, int arg1);

    /* Returns 0xE, the id of this mode in PJSCameraFactory (0x801FA710). */
    virtual int UnkSlot0();
    /* 0x801FA7F8. Once the owner's character info locks, it passes the player manager
     * (PlayerManager) to PlayerManager::GetPlayerByUser, which reads the manager's player list at
     * once, so a live player manager is required. When the second character info also locks, it
     * divides by the length from the computed end point to the height-adjusted target, so the two
     * points must be distinct with a finite, nonzero separation (the original does not check
     * either). */
    virtual void UnkSlot1(SonicteamUSA::System::Camera::CameraRequest *entry, float arg1);
    /* 0x801FA76C. */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* Does nothing (0x801FA768). */
    virtual void UnkSlot3(SonicteamUSA::System::Camera::CameraRequest *entry);
    /* 0x801FA990. */
    virtual ~CameraModeFixLookChar();

    /* The distance beyond the target point (see m_headOffset) at which UnkSlot1 places the start
     * point. The constructor sets it to 60 and then to m_float[0] of the mode's copy of the
     * parameter block. The E3 2005 prototype (G9SJ8P) displays this float as "BehindOfst" and the
     * next one as "HeadOfst" (0x80264B54; names inferred from these labels). */
    /* 0xAC */ float m_behindOffset;
    /* The height that UnkSlot1 adds to the y of the second character info's position for the
     * target point. The constructor sets it to 0 and then to m_float[1] of the mode's copy
     * of the parameter block. */
    /* 0xB0 */ float m_headOffset;
    /* The character info that the end point follows. Empty after construction; this file never
     * assigns it. BossCtrlUnit_FixLookCharCamera::Update assigns it (through 0x802914B0, USA
     * (GUPE8P)) after a dynamic cast of the camera mode that fn_8026F6A4 returns. While it is
     * empty or expired, UnkSlot1 does nothing. */
    /* 0xB4 */ boost::weak_ptr<CharInfo> field_0xB4;
    /* The end point's offset from that character info's position before the rotation by that
     * character info's rotation. Constructed from the zero vector lbl_805E07A0;
     * BossCtrlUnit_FixLookCharCamera::Update assigns it (through 0x8029148C). */
    /* 0xBC */ Vector3 field_0xBC;
    /* The shared pointer to the collision process: UnkSlot2 empties it or assigns it the result
     * of a process factory (null when the factory's allocation failed), and UnkSlot1 runs the
     * process when it is not null (name inferred, as in CameraModeFixLook2). */
    /* 0xC8 */ boost::shared_ptr<Collision::ProcessBase> m_process;

    /* Set field_0xB4 and field_0xBC (names inferred). BossCtrlUnit_FixLookCharCamera::Update
     * calls their out-of-line copies (USA (GUPE8P) 0x802914B0 and 0x8029148C). */
    void SetTarget(const boost::weak_ptr<CharInfo> &target) {
        field_0xB4 = target;
    }
    void SetOffset(const Vector3 &offset) {
        field_0xBC = offset;
    }

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    CameraModeFixLookChar(const CameraModeFixLookChar &);
    CameraModeFixLookChar &operator=(const CameraModeFixLookChar &);
};
CHECK_OFFSETOF(CameraModeFixLookChar, m_behindOffset, 0xAC);
CHECK_OFFSETOF(CameraModeFixLookChar, field_0xB4, 0xB4);
CHECK_OFFSETOF(CameraModeFixLookChar, field_0xBC, 0xBC);
CHECK_OFFSETOF(CameraModeFixLookChar, m_process, 0xC8);
CHECK_SIZEOF(CameraModeFixLookChar, 0xD0);

} // namespace PJSCamera

#endif
