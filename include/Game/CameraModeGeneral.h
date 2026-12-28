#ifndef GAME_CAMERAMODEGENERAL_H
#define GAME_CAMERAMODEGENERAL_H

#include "Game/PJSCameraMode.h"
#include "Game/PJSCameraTargetInfo.h"
#include "Game/BitSet.h"
#include "Game/CameraManager.h"
#include "Game/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

class CameraModeGeneral;

/* The object that PJSCamera::CameraModeGeneral owns at 0xAC (placeholder name after its
 * constructor, USA (GUPE8P) 0x801C4594; the original class is unknown). It follows the target of
 * the mode's camera unit, keeping the camera's points in field_0x74 and copying them into the mode
 * after each update. Its members are named after their offsets: the meanings that the code shows
 * are given at each member, the rest is not established. */
struct UnkGeneralState_801C4594 {
    /* 0x801C4594. Precondition: params must not be null; when it does not have
     * CameraModeParam::FLAG_USE_DEFAULT_PARAM, the first five members point into params, which must
     * then outlive this object. */
    UnkGeneralState_801C4594(const SonicteamUSA::System::Camera::CameraModeParam *params,
                             CameraModeGeneral *mode, int index);

    /* 0x801C21D4: empty. */
    void fn_801C21D4();
    /* 0x801C21D8. */
    void fn_801C21D8(float dt);
    /* 0x801C2510. */
    void fn_801C2510(float dt);
    /* 0x801C282C. */
    void fn_801C282C(float dt);
    /* 0x801C2BE8. */
    void fn_801C2BE8();
    /* 0x801C2C24. */
    void fn_801C2C24(float dt);
    /* 0x801C2DC8. */
    void fn_801C2DC8(float dt);
    /* 0x801C3314. */
    void fn_801C3314(float dt);
    /* 0x801C33CC. */
    bool fn_801C33CC();
    /* 0x801C3534. */
    bool fn_801C3534(const Vector3 &direction, const Vector3 &center, float limit);
    /* 0x801C36FC. */
    void fn_801C36FC(Vector3 *eye, float dt);
    /* 0x801C3994. */
    void fn_801C3994(float dt);
    /* 0x801C3AFC. */
    void fn_801C3AFC(Vector3 *result, const SonicteamUSA::System::Camera::CameraView *view,
                     const Vector3 &direction, float dt);
    /* 0x801C3F44. */
    void fn_801C3F44(float dt);
    /* 0x801C4070. */
    void fn_801C4070();
    /* 0x801C409C. */
    void fn_801C409C();
    /* 0x801C40EC. */
    void fn_801C40EC();
    /* 0x801C4150. */
    void fn_801C4150();
    /* 0x801C424C. */
    void fn_801C424C();
    /* 0x801C4304. */
    void fn_801C4304();
    /* 0x801C4344 (CameraModeGeneral::OnSwitchOn calls it): request must not be null. The target in
     * field_0x18 is copied into field_0x1C. */
    void fn_801C4344(SonicteamUSA::System::Camera::CameraRequest *request);

    /* The bodies of CameraModeGeneral's OnSwitchOff and OnInput, which forward to them (inline
     * members inferred, named like the slots). Matching workaround: the original's slots call
     * boost::scoped_ptr's operator-> out of line (USA (GUPE8P) 0x801C1E1C, called at 0x801C1DB8 and
     * 0x801C1E34) and then have no other call, or set the flags inline; the operator is expanded
     * when the slots reach the members directly. Revisit when the original members are
     * identified. */
    void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *) {}
    void OnInput(int flags) {
        using SonicteamUSA::System::Camera::CameraMode;

        if (flags & CameraMode::INPUT_FLAG_SUB_STICK) {
            field_0xE0.Set(1);
        }
        if (flags & CameraMode::INPUT_FLAG_PARALLEL_MOVE) {
            field_0xE0.Set(5);
            if (!field_0xDC.Test(2)) {
                field_0xE0.Set(6);
            }
        }
    }

    /* 0x00 */ const float *field_0x0;
    /* 0x04 */ const float *field_0x4;
    /* 0x08 */ const float *field_0x8;
    /* 0x0C */ const float *field_0xC;
    /* 0x10 */ const float *field_0x10;
    /* The index of the mode's camera unit (CameraMode::m_unitIndex). */
    /* 0x14 */ int field_0x14;
    /* The unit's target information, which the unit owns. The constructor looks it up once, and
     * fn_801C4344 and the update functions dereference it without a check or a new lookup, so it
     * must not be null and must stay live and in place for as long as this object is used. */
    /* 0x18 */ PJSCameraTargetInfo *field_0x18;
    /* 0x1C */ PJSCameraTargetInfo field_0x1C;
    /* 0x70 */ CameraModeGeneral *field_0x70;
    /* 0x74 */ SonicteamUSA::System::Camera::CameraView field_0x74;
    /* 0xA8 */ SonicteamUSA::System::Camera::CameraView field_0xA8;
    /* 0xDC */ BitSet32 field_0xDC;
    /* 0xE0 */ BitSet32 field_0xE0;
    /* 0xE4 */ BitSet32 field_0xE4;
    /* 0xE8 */ Vector3 field_0xE8;
    /* 0xF4 */ float field_0xF4;
    /* 0xF8 */ float field_0xF8;
    /* 0xFC */ float field_0xFC;
    /* 0x100 */ Vector3 field_0x100;
    /* 0x10C */ float field_0x10C;
    /* 0x110 */ float field_0x110;
    /* 0x114 */ float field_0x114;
    /* 0x118 */ Vector2 field_0x118;
    /* 0x120 */ Vector2 field_0x120;
    /* 0x128 */ Vector2 field_0x128;
    /* 0x130 */ float field_0x130;
    /* 0x134 */ float field_0x134;
    /* 0x138 */ Vector2 field_0x138;
    /* 0x140 */ Vector3 field_0x140;
    /* 0x14C */ float field_0x14C;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    UnkGeneralState_801C4594(const UnkGeneralState_801C4594 &);
    UnkGeneralState_801C4594 &operator=(const UnkGeneralState_801C4594 &);
};
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0x1C, 0x1C);
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0x70, 0x70);
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0x74, 0x74);
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0xDC, 0xDC);
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0xE8, 0xE8);
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0x100, 0x100);
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0x118, 0x118);
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0x138, 0x138);
CHECK_OFFSETOF(UnkGeneralState_801C4594, field_0x14C, 0x14C);
CHECK_SIZEOF(UnkGeneralState_801C4594, 0x150);

/* PJSCamera::CameraModeGeneral (class name from RTTI): the camera mode that PJSCameraFactory
 * registers under "General" with the id 10. Create allocates 0xB0 bytes. The virtual functions are
 * declared in the order of its vtable (0x8053C0B8). */
class CameraModeGeneral : public PJSCameraMode {
  public:
    /* 0x801C2168. */
    CameraModeGeneral(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* Creates a mode with new (0x801C200C; name inferred, as for the other modes). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns 0xA, the id of this mode in PJSCameraFactory (0x801C1D98). */
    virtual int GetId();
    /* 0x801C1E88. */
    virtual void OnUpdate(SonicteamUSA::System::Camera::CameraRequest *request, float dt);
    /* 0x801C1E48. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing but take the state (0x801C1E24). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1DA0. */
    virtual void OnInput(int flags);
    /* 0x801C205C. */
    virtual ~CameraModeGeneral();

    /* 0xAC */ boost::scoped_ptr<UnkGeneralState_801C4594> field_0xAC;
};
CHECK_OFFSETOF(CameraModeGeneral, field_0xAC, 0xAC);
CHECK_SIZEOF(CameraModeGeneral, 0xB0);

} // namespace PJSCamera

#endif
