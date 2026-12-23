/* CameraManager (file name inferred; USA/JP/PAL .text 0x8000D094..0x8000E88C). Manages the two
 * SonicteamUSA::System::Camera::CameraManagerUnit slots, their active camera modes, and camera
 * shakes. Definitions are in reverse address order because the C++ compiler emits them in reverse
 * definition order.
 *
 * NonMatching in USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). All 85 function bodies
 * (6,136 bytes) match after accounting for relocations. The four vector end/begin functions (0x5C
 * bytes) follow fn_8000D170, the only caller of the outer wrappers. The original places them
 * before fn_8000D0F0. The object has 17 extra functions: the four setters that the linker removed,
 * the view's SetViewAngles, and 12 members of the shared pointer, vector and exception classes. It
 * also has the "exception" string, two extra vtables and the instance pointer of
 * UnkManager_80009548, which an earlier file provides. Normal links use the original object.
 *
 * The 20 .sbss bytes following this split (USA (GUPE8P) 0x805EDFBC..0x805EDFD0) hold the instance
 * pointers of UnkManager_8003A840, UnkLayerManager_80046178, UnkFileManager_800371D8 and
 * UnkSingleton_8000DCC0. They are probably this file's: it is the first file that has them, so it
 * would include the headers of all four classes (see Singleton.h). They are left in their own auto
 * split for now. */
/* Matching workaround: <vector> before Boost places __vector_obj_imp::at after both
 * dispose/get_deleter pairs. Recheck if the container or shared pointer headers change. */
#include <vector>

#include "Game/CameraFactory.h"
#include "Game/CameraModeUser.h"
#include "Game/PJSCameraFactory.h"
#include "Game/UnkManager_80009548.h"
#include "Game/fn_8000D270.h"
#include "Game/UnkSingleton_8000DCC0.h"

using SonicteamUSA::System::Camera::CameraFactory;
using SonicteamUSA::System::Camera::CameraManagerUnit;
using SonicteamUSA::System::Camera::CameraMode;

UnkManager_80009548::UnkManager_80009548() : field_0x0(NULL) {
    m_units.clear();
    m_units.reserve(2);
    UnkSingleton_8000DCC0::Instance()->fn_80271DB0();
}

UnkManager_80009548::~UnkManager_80009548() {
    if (field_0x0 != NULL) {
        delete field_0x0;
        field_0x0 = NULL;
    }
}

void UnkManager_80009548::SetStart(const Vector3 &start, int index) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(this, index)->fn_802709D8();
    if (mode) {
        mode->SetStart(start);
    }
}

void UnkManager_80009548::SetEnd(const Vector3 &end, int index) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(this, index)->fn_802709D8();
    if (mode) {
        mode->SetEnd(end);
    }
}

void UnkManager_80009548::SetPoints(const Vector3 &start, const Vector3 &end, int index) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(this, index)->fn_802709D8();
    if (mode) {
        mode->SetPoints(start, end);
    }
}

void UnkManager_80009548::SetRoll(float roll, int index) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(this, index)->fn_802709D8();
    if (mode) {
        mode->SetRoll(roll);
    }
}

void UnkManager_80009548::SetAngles(const UnkRotation3 &angles, int index) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(this, index)->fn_802709D8();
    if (mode) {
        mode->SetAngles(angles);
    }
}

void UnkManager_80009548::SetViewAngle(float angle, int index) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(this, index)->fn_802709D8();
    if (mode) {
        mode->SetViewAngle(angle);
    }
}

void UnkManager_80009548::SetViewAngles(const Vector2 &angles, int index) {
    boost::shared_ptr<CameraMode> mode = fn_8000D0F0(this, index)->fn_802709D8();
    if (mode) {
        mode->SetViewAngles(angles);
    }
}

/* Matching workaround: the factory in CameraShake.h emits the shake deleter byte.
 * Including it at the top puts that byte at .sbss+0 and the singleton guard at +1.
 * The original has the guard first and the byte at +4. Recheck when the singleton
 * definition or the factory's original header is known. */
#include "Game/CameraShake.h"

using SonicteamUSA::System::Camera::CameraShake;

extern "C" void fn_8000D8EC(UnkManager_80009548 *manager, float duration, int type, int index) {
    fn_8000D0F0(manager, index)->m_shake = CameraShake::fn_8000EDD0(duration, type);
}

extern "C" void fn_8000D664(UnkManager_80009548 *manager, int index, float duration,
                            float amplitude, float frequency) {
    fn_8000D0F0(manager, index)->m_shake = CameraShake::fn_8000D728(duration, amplitude, frequency);
}

extern "C" void fn_8000D578(boost::shared_ptr<CameraShake> *shake) {
    shake->reset();
}

extern "C" void fn_8000D534(UnkManager_80009548 *manager, int index) {
    fn_8000D578(&fn_8000D0F0(manager, index)->m_shake);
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
