#ifndef GAME_EXTERNALCAMERAREQUEST_H
#define GAME_EXTERNALCAMERAREQUEST_H

#include "Game/CameraAdjustParam.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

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
                          int arg1, int arg2,
                          const SonicteamUSA::System::Camera::CameraAdjustParam *arg3, int arg4,
                          const SonicteamUSA::System::Camera::CameraAdjustParam *arg5, int arg6);
    /* 0x801C8B30: resets the camera mode pointer with ReleaseCameraMode before the members are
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
    /* 0x10 */ SonicteamUSA::System::Camera::CameraAdjustParam field_0x10;
    /* 0x3C */ int field_0x3C;
    /* 0x40 */ SonicteamUSA::System::Camera::CameraAdjustParam field_0x40;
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

extern const SonicteamUSA::System::Camera::CameraAdjustParam lbl_8058135C;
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
            const SonicteamUSA::System::Camera::CameraAdjustParam *arg3, int arg4,
            const SonicteamUSA::System::Camera::CameraAdjustParam *arg5, int arg6);
/* When the request still exists and fn_801CE644 finds an object for the word at 0xA0 of the
 * request's camera mode in the manager that fn_80099954 returns, passes the request to that
 * object's fn_801C93B4; then resets the weak pointer (from its body; inferred: the request is
 * withdrawn). The caller's weak pointer is reset in place; the reference spelling is inferred. */
void fn_801CEAD4(boost::weak_ptr<PJSCamera::ExternalCameraRequest> &request);
}

#endif
