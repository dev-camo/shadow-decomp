/* SonicteamUSA::System::Camera::CameraModeUser (described in Game/CameraModeUser.h), USA (GUPE8P)
 * 0x80009610-0x8000A2D4. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * NonMatching residual (identical across GUPE8P/GUPJ8P/GUPP8P):
 *   47/47 functions at 100.00% (3,268/3,268 code bytes; 100.00% fuzzy match); .rodata, .data,
 *   .sdata, and .sbss match apart from discarded weak sp_counted_base metadata (.rodata has the
 *   original eight strings in the original order plus one extra "boost::detail::sp_counted_base"
 *   type name, 0x1F bytes at +0x5C). Kept NonMatching because the final two weak template
 *   instantiations, std::_RefCountedPtr<char>::~_RefCountedPtr (0x8000A1D0, 0x70 B) and
 *   std::_RefCountedPtr<char>::_RefCountedPtr(char *) (0x8000A240, 0x94 B), emit in reversed
 *   order in our object. Whole-object USA sizes: .text 0xE54 vs 0xCC4 (extra discarded weak
 *   CameraMode/boost/_MSLstring copies), .rodata 0x105 vs 0xE8, .data 0x94 vs 0x80,
 *   .sdata 0x30 vs 0x28, .sbss 0x1 vs 0x8. */
#include "Game/CameraModeUser.h"

using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeUser;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeUser::CameraModeUser(const UnkCameraModeParams_8000EBB0 *params, int arg1)
    : CameraMode(params, arg1) {}

CameraModeUser::~CameraModeUser() {}

void CameraModeUser::UnkSlot1(CameraRequest *entry, float arg1) {
    if (!m_callback.IsEmpty()) {
        UpdateEventArgs args;
        args.m_dt = arg1;
        args.m_request = entry;
        m_callback.Invoke(args);
    }
}

void CameraModeUser::UnkSlot2(CameraRequest *entry) {
    if (!field_0xAC.IsEmpty()) {
        SwitchEventArgs args;
        args.m_request = entry;
        field_0xAC.Invoke(args);
    }
}

void CameraModeUser::UnkSlot3(CameraRequest *entry) {
    if (!field_0xB8.IsEmpty()) {
        SwitchEventArgs args;
        args.m_request = entry;
        field_0xB8.Invoke(args);
    }
}

CameraMode *CameraModeUser::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeUser(params, arg1);
}

extern "C" boost::shared_ptr<CameraModeUser> fn_80009704(const UnkCameraModeParams_8000EBB0 *params,
                                                         int arg1) {
    boost::shared_ptr<CameraMode> mode = fn_8026F6A4(-0x3FE, params, arg1);
    boost::shared_ptr<CameraModeUser> user = boost::dynamic_pointer_cast<CameraModeUser>(mode);
    return user;
}

extern "C" void fn_80009618(boost::shared_ptr<CameraModeUser> &mode) {
    mode.reset();
}

int CameraModeUser::UnkSlot0() {
    return -0x3FE;
}
