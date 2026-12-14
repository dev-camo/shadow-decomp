/* SonicteamUSA::System::Camera::CameraModeStop (described in Game/CameraModeStop.h), USA (GUPE8P)
 * 0x800092CC-0x80009610. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * NonMatching residual (identical across GUPE8P/GUPJ8P/GUPP8P):
 *   13/13 functions at 100.00% (836/836 code bytes; 100.00% fuzzy match); .rodata, .data, and
 *   .sdata match (184/268 data bytes). Kept NonMatching because lbl_805EDF94 (fn_80009548's
 *   s_instance pointer) is 4-byte-aligned at the end of CameraModeMtnViewer.o's .sbss
 *   (0x805EDF80..0x805EDF98) while lbl_805EDF98 (the init guard) starts CameraModeStop.o's
 *   8-byte-aligned .sbss; the split keeps 0x805EDF94 in this unit because CameraModeMtnViewer.cpp
 *   does not emit the pointer, and defining s_instance inside fn_80009548 here places both at
 *   0x805EDF98 instead of 0x805EDF94/0x805EDF98. Also, .bss is 0x1C vs 0x20 because
 *   UnkManager_80009548 is 0x10 bytes (USA lbl_8056EE14) followed by 4 bytes of alignment padding
 *   before fn_8000A2D4.o's 8-byte-aligned .bss.
 *   Whole-object USA sizes: .text 0x348 vs 0x344 (+4 B discarded weak CameraMode::UnkSlot4),
 *   .rodata 0x7B vs 0x80, .data 0x44 vs 0x48, .bss 0x1C vs 0x20, .sdata 0x18 vs 0x18,
 *   .sbss 0x5 vs 0xC. */
#include "Game/CameraModeStop.h"
#include "Game/UnkManager_80009548.h"

using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeStop;
using SonicteamUSA::System::Camera::CameraRequest;

CameraModeStop::~CameraModeStop() {}

void CameraModeStop::UnkSlot1(CameraRequest *, float) {}

/* Returns the singleton camera manager, constructing it on first use (extern "C" to match
 * UnkManager_80009548.h and its callers; in the original binary this is inferred to be a
 * Singleton<UnkManager_80009548, CreateStatic<...>>::Instance() instantiation). */
extern "C" UnkManager_80009548 *fn_80009548(void) {
    static UnkManager_80009548 *s_instance;
    if (s_instance == NULL) {
        static UnkManager_80009548 instance;
        s_instance = &instance;
    }
    return s_instance;
}

extern "C" UnkCameraModePoints_8000AA70 *fn_80009370(UnkManager_80009548 *manager, int index) {
    /* Returns the address after the temporary shared_ptr is destroyed, relying on the manager
     * holding another reference to the entry. */
    SonicteamUSA::System::Camera::CameraManagerUnit *entry = fn_8000D0F0(manager, index).get();
    return &entry->field_0x8;
}

void CameraModeStop::UnkSlot2(CameraRequest *) {
    fn_8000A544(&m_points, fn_80009370(fn_80009548(), 0));
}

void CameraModeStop::UnkSlot3(CameraRequest *) {}

CameraMode *CameraModeStop::Create(const UnkCameraModeParams_8000EBB0 *params, int arg1) {
    return new CameraModeStop(params, arg1);
}

int CameraModeStop::UnkSlot0() {
    return -0x400;
}
