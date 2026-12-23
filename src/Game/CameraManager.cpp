/* CameraManager (file name inferred; USA/JP/PAL .text 0x8000D094..0x8000E88C). Manages the two
 * SonicteamUSA::System::Camera::CameraManagerUnit slots, their active camera modes, and camera
 * shakes. Definitions are in reverse address order because the C++ compiler emits them in reverse
 * definition order. */
/* Matching workaround: <vector> before Boost places __vector_obj_imp::at after both
 * dispose/get_deleter pairs. Recheck if the container or shared pointer headers change. */
#include <vector>

#include "Game/CameraFactory.h"
#include "Game/CameraModeUser.h"
#include "Game/UnkManager_80009548.h"
/* Every file that includes the header of a singleton has its instance pointer, and the linker keeps
 * the first file's. The game has the pointers of these four in this file's .sbss (USA (GUPE8P)
 * 0x805EDFBC-0x805EDFCC), so the original included their headers too, although it uses only the
 * first. The compiler puts the pointer of the class that is defined last first. */
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/Render.h"
#include "Game/fn_8003A840.h"

using SonicteamUSA::System::Camera::CameraManagerUnit;

UnkManager_80009548::UnkManager_80009548() : m_factory(NULL) {
    m_units.clear();
    m_units.reserve(2);
    UnkSingleton_8000DCC0::Instance()->fn_80271DB0();
}

UnkManager_80009548::~UnkManager_80009548() {
    if (m_factory != NULL) {
        delete m_factory;
        m_factory = NULL;
    }
}

void UnkManager_80009548::SetStart(const Vector3 &start, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetStart(start);
    }
}

void UnkManager_80009548::SetEnd(const Vector3 &end, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetEnd(end);
    }
}

void UnkManager_80009548::SetPoints(const Vector3 &start, const Vector3 &end, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetPoints(start, end);
    }
}

void UnkManager_80009548::SetRoll(float roll, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetRoll(roll);
    }
}

void UnkManager_80009548::SetAngles(const UnkRotation3 &angles, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetAngles(angles);
    }
}

void UnkManager_80009548::SetViewAngle(float angle, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetViewAngle(angle);
    }
}

void UnkManager_80009548::SetViewAngles(const UnkViewAngles_80171D6C &angles, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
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

void UnkManager_80009548::StartShake(float duration, CameraShakeType type, int index) {
    GetUnit(index)->m_shake = CameraShake::Create(duration, type);
}

void UnkManager_80009548::StartShake(float duration, float amplitude, float frequency, int index) {
    GetUnit(index)->m_shake = CameraShake::Create(duration, amplitude, frequency);
}

void UnkManager_80009548::StopShake(int index) {
    CameraShake::Destroy(GetUnit(index)->m_shake);
}

void UnkManager_80009548::Initialize(CameraFactory *factory) {
    if (m_factory == NULL) {
        m_factory = factory;
        for (u32 i = 0; i < 2; i++) {
            m_units.push_back(boost::shared_ptr<CameraManagerUnit>(new CameraManagerUnit(i)));
        }
        EnableUnit(0);
    }
}

void UnkManager_80009548::Update(float dt) {
    for (std::vector<boost::shared_ptr<CameraManagerUnit> >::iterator it = m_units.begin();
         it != m_units.end(); it++) {
        if ((*it)->m_enabled) {
            (*it)->Update(dt);
        }
    }
}

boost::shared_ptr<CameraManagerUnit> UnkManager_80009548::GetUnit(int index) {
    return m_units.at(index);
}

/* Matching workaround: stands in for a function that the linker removed. The file starts with the
 * copies of the vector's end() and begin() (USA (GUPE8P) 0x8000D094-0x8000D0F0), ahead of GetUnit,
 * which does not call them. The compiler puts an inline function's copy behind the first function
 * that calls it, and it generates a file's last function first, so the file ended in a function
 * that called begin() and then end(). The PS2 release (SLUS-21261) has the functions of a loop at
 * the same place, among them the iterator's increment (0x2B4C80-0x2B4D68). What the loop did is not
 * known. Revisit if a build that keeps the function turns up. */
void UnkDeadStripped_8000D094(UnkManager_80009548 *manager) {
    std::vector<boost::shared_ptr<CameraManagerUnit> >::iterator it;
    for (it = manager->m_units.begin(); it != manager->m_units.end(); it++) {
    }
}
