#ifndef GAME_EXTERNALCAMERAREQUEST_H
#define GAME_EXTERNALCAMERAREQUEST_H

#include "Game/CameraModeUser.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x2C-byte block that the constructors at 0x8000B31C, 0x8000B2C0 and 0x8000B264 build
 * (placeholder name; the original class is unknown). ExternalCameraRequest holds two of them, at
 * 0x10 and 0x40, and copies the blocks fn_801CED24 is given into them; the Coaster gadget passes
 * one to fn_801CEA54. The constructors store the floats at 0x0 and 0x4 (0.0, the one argument
 * twice, or the two arguments), clear the word at 0x8 and clear the 0x10 bytes at 0xC and at 0x1C
 * with one memset each; the destructor (0x8000B228) does nothing. The size is the distance between
 * two such blocks on the stack of Game/PlayerEffect.cpp's camera demo (USA (GUPE8P) 0x800A5C74, at
 * r1+0x30 and r1+0x5C). The meanings of the words after the floats are unknown. The split after the
 * floats follows those constructors and the implicit copies in ExternalCameraRequest's constructor
 * (0x801C8B9C) and UnkCameraSources_801C9200::SetExternal (0x801C9018), which copy the floats with
 * floating-point loads and stores, then the word at 0x8 on its own and then each array in pairs of
 * words. The arrays' element type is not known (byte arrays copy the same way). */
class UnkCameraParams_8000B31C {
  public:
    /* 0x8000B31C: stores 0.0 (the constant at 0x805F1740) in both floats. */
    UnkCameraParams_8000B31C();
    UnkCameraParams_8000B31C(float sec);
    UnkCameraParams_8000B31C(float sec, float aovSec);
    ~UnkCameraParams_8000B31C();

    /* The seconds that an adjustment of the camera takes, for the points and for the angle of view,
     * named after the labels SEC and AOV_SEC of the set camera editor in the North American Xbox
     * release (0x169313, 0x1693D4). */
    /* 0x00 */ float m_sec;
    /* 0x04 */ float m_aovSec;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ u32 field_0xC[4];
    /* 0x1C */ u32 field_0x1C[4];
};
CHECK_SIZEOF(UnkCameraParams_8000B31C, 0x2C);

namespace PJSCamera {

/* PJSCamera::ExternalCameraRequest (class name from the type name of its shared pointer's counter,
 * boost::detail::sp_counted_base_impl<PJSCamera::ExternalCameraRequest *, ...> at 0x804CF218): the
 * 0x70-byte object that fn_801CED24 creates and the checked deleter at 0x801CEFF0 destroys. The
 * members keep fn_801CED24's arguments in their order; their meanings are not understood. */
class ExternalCameraRequest {
  public:
    /* 0x801C8B9C: stores the arguments and copies *arg3 and *arg5 into the blocks at 0x10 and
     * 0x40 when they are not null; a null argument leaves its block as the default constructor
     * built it. The parameter names and const qualifiers are inferred; the camera mode is taken
     * by value (fn_801CED24 passes a copy and destroys it after the call). */
    ExternalCameraRequest(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode,
                          int arg1, int arg2, const UnkCameraParams_8000B31C *arg3, int arg4,
                          const UnkCameraParams_8000B31C *arg5, int arg6);
    /* 0x801C8B30: resets the camera mode pointer with fn_8026F684 before the members are
     * destroyed. */
    ~ExternalCameraRequest();

    /* Returns a copy of m_mode (name inferred). The linked copy at USA 0x801CA8D0 follows the
     * stage camera manager's state change (0x801C9EA4), its first caller. */
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> GetCameraMode() {
        return m_mode;
    }

    /* 0x00 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> m_mode;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ UnkCameraParams_8000B31C field_0x10;
    /* 0x3C */ int field_0x3C;
    /* 0x40 */ UnkCameraParams_8000B31C field_0x40;
    /* 0x6C */ int field_0x6C;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    ExternalCameraRequest(const ExternalCameraRequest &);
    ExternalCameraRequest &operator=(const ExternalCameraRequest &);
};
CHECK_OFFSETOF(ExternalCameraRequest, field_0x10, 0x10);
CHECK_OFFSETOF(ExternalCameraRequest, field_0x40, 0x40);
CHECK_SIZEOF(ExternalCameraRequest, 0x70);

} // namespace PJSCamera

extern const UnkCameraParams_8000B31C lbl_8058135C;
extern int g_unk805E87D8;
extern const int g_unk805F5D18;

extern "C" {
/* Creates an ExternalCameraRequest for the camera mode in a shared pointer. When fn_801CE644 finds
 * an object for the mode's word at 0xA0 in the manager that fn_80099954 returns, the request is
 * passed to that object's fn_801C948C (inferred: the request is registered) and the returned weak
 * pointer refers to it. Otherwise the request is passed to fn_801CEE4C, which swaps it with an
 * empty shared pointer and releases that reference, and the weak pointer is built from the emptied
 * pointer (0x801CEE28), so no request is registered and the result is empty. arg1, arg2, arg4 and
 * arg6 are stored in the request; arg3 and arg5 are copied into it when they are not null. Their
 * meanings are not understood, and the const qualifiers of arg3 and arg5 are inferred. */
boost::weak_ptr<PJSCamera::ExternalCameraRequest>
fn_801CED24(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1, int arg2,
            const UnkCameraParams_8000B31C *arg3, int arg4, const UnkCameraParams_8000B31C *arg5,
            int arg6);
/* When the request still exists and fn_801CE644 finds an object for the word at 0xA0 of the
 * request's camera mode in the manager that fn_80099954 returns, passes the request to that
 * object's fn_801C93B4; then resets the weak pointer (from its body; inferred: the request is
 * withdrawn). The caller's weak pointer is reset in place; the reference spelling is inferred. */
void fn_801CEAD4(boost::weak_ptr<PJSCamera::ExternalCameraRequest> &request);
}

#endif
