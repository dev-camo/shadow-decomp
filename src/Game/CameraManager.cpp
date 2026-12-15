/* CameraManager (file name inferred; USA/JP/PAL .text 0x8000D094..0x8000E88C). Manages the two
 * SonicteamUSA::System::Camera::CameraManagerUnit slots, their active camera modes, and camera
 * shakes, and provides the fn_8000DCC0 singleton accessor. Definitions are in reverse address
 * order because the C++ compiler emits them in reverse definition order.
 *
 * NonMatching: 85/85 functions (6,136/6,136 code bytes, 100.00% exact / 100.00% fuzzy) match in
 * GUPE8P, GUPJ8P, and GUPP8P; data reports 120/940 bytes matched (raw section sizes: .text 0x1B40
 * vs 0x17F8, .rodata 0x292 vs 0x288, .data 0x8C vs 0x68, .bss 0x78 vs 0x78, .sdata 0x38 vs 0x38,
 * .sbss 0xD vs 0xC). Kept NonMatching because:
 * - weak template instantiations emit in a different order (begin/end follow fn_8000D170 instead
 *   of preceding fn_8000D0F0, and vector::at precedes dispose/get_deleter instead of following
 *   them), and our object contains linker-discarded weak boost/std::exception copies and metadata
 *   (.rodata +0xA "exception", .data +0x24 weak vtables);
 * - unnamed .rodata/.data/.sdata/.bss/.sbss placeholder symbols are not renamed in symbols.txt.
 *
 * The 20 .sbss bytes following this split (USA (GUPE8P) 0x805EDFBC..0x805EDFD0: lbl_805EDFBC,
 * lbl_805EDFC0, lbl_805EDFC4, and g_unkSingleton_8000DCC0) are left in their own auto split for
 * now. */
#include "Game/CameraFactory.h"
#include "Game/CameraModeUser.h"
#include "Game/CameraShake.h"
#include "Game/PJSCameraFactory.h"
#include "Game/Singleton.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkSingleton_8000DCC0.h"

using SonicteamUSA::System::Camera::CameraFactory;
using SonicteamUSA::System::Camera::CameraManagerUnit;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraShake;

extern "C" UnkSingleton_8000DCC0 *fn_8000DCC0(void) {
    if (g_unkSingleton_8000DCC0 == NULL) {
        g_unkSingleton_8000DCC0 = Sonicteam::System::CreateStatic<UnkSingleton_8000DCC0>::Create();
    }
    return g_unkSingleton_8000DCC0;
}

UnkManager_80009548::UnkManager_80009548() : field_0x0(NULL) {
    m_units.clear();
    m_units.reserve(2);
    fn_8000DCC0()->fn_80271DB0();
}

UnkManager_80009548::~UnkManager_80009548() {
    if (field_0x0 != NULL) {
        delete field_0x0;
        field_0x0 = NULL;
    }
}

extern "C" void fn_8000DB78(SonicteamUSA::System::Camera::CameraModeUser *mode,
                            const Fn8040Vector3 *start) {
    fn_8000A5D4(&mode->m_points, start, &mode->m_points.m_end);
}

extern "C" void fn_8000DB50(SonicteamUSA::System::Camera::CameraModeUser *mode,
                            const Fn8040Vector3 *end) {
    fn_8000A5D4(&mode->m_points, &mode->m_points.m_start, end);
}

extern "C" void fn_8000DAB8(UnkManager_80009548 *manager, const Fn8040Vector3 *start,
                            const Fn8040Vector3 *end, int index) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(manager, index)->fn_802709D8();
    if (mode) {
        mode->SetPoints(*start, *end);
    }
}

extern "C" void fn_8000DAB0(UnkCameraModePoints_8000AA70 *points, float value) {
    points->field_0x18 = value;
}

extern "C" void fn_8000DA24(UnkManager_80009548 *manager, int index, float value) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(manager, index)->fn_802709D8();
    if (mode.get() != NULL) {
        fn_8000DAB0(&mode->m_points, value);
    }
}

extern "C" void fn_8000D988(UnkManager_80009548 *manager, int index, float angle) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(manager, index)->fn_802709D8();
    if (mode) {
        mode->SetViewAngle(angle);
    }
}

extern "C" void fn_8000D968(UnkCameraModePoints_8000AA70 *points, const Fn8040Vector2 &pair) {
    fn_8000AF60(points, pair);
}

extern "C" void fn_8000D8EC(UnkManager_80009548 *manager, float duration, int type, int index) {
    fn_8000D0F0(manager, index)->m_shake = CameraShake::fn_8000EDD0(duration, type);
}

extern "C" boost::shared_ptr<CameraShake> fn_8000D728(float duration, float amplitude,
                                                      float frequency) {
    return boost::shared_ptr<CameraShake>(new CameraShake(duration, amplitude, frequency));
}

extern "C" void fn_8000D664(UnkManager_80009548 *manager, int index, float duration,
                            float amplitude, float frequency) {
    fn_8000D0F0(manager, index)->m_shake = fn_8000D728(duration, amplitude, frequency);
}

extern "C" void fn_8000D578(boost::shared_ptr<CameraShake> *shake) {
    shake->reset();
}

extern "C" void fn_8000D534(UnkManager_80009548 *manager, int index) {
    fn_8000D578(&fn_8000D0F0(manager, index)->m_shake);
}

extern "C" void fn_8000D270(UnkManager_80009548 *manager, int index) {
    fn_8000D0F0(manager, index)->field_0x0 = 1;
}

extern "C" void fn_8000D1E0(UnkManager_80009548 *manager, PJSCamera::PJSCameraFactory *factory) {
    if (manager->field_0x0 == NULL) {
        manager->field_0x0 = factory;
        for (u32 i = 0; i < 2; i++) {
            manager->m_units.push_back(
                boost::shared_ptr<CameraManagerUnit>(new CameraManagerUnit(i)));
        }
        fn_8000D270(manager, 0);
    }
}

extern "C" void fn_8000D170(UnkManager_80009548 *manager, float dt) {
    for (std::vector<boost::shared_ptr<CameraManagerUnit> >::iterator it = manager->m_units.begin();
         it != manager->m_units.end(); ++it) {
        if ((*it)->field_0x0 != 0) {
            (*it)->fn_80270618(dt);
        }
    }
}

extern "C" boost::shared_ptr<CameraManagerUnit> fn_8000D0F0(UnkManager_80009548 *manager,
                                                            int index) {
    return manager->m_units.at(index);
}
