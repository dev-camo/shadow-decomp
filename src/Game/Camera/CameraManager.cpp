/* CameraManager (file name inferred; USA/JP/PAL .text 0x8000D094..0x8000E88C). Manages the two
 * SonicteamUSA::System::Camera::CameraManagerUnit slots, their active camera modes, and camera
 * shakes. Definitions are in reverse address order because the C++ compiler emits them in reverse
 * definition order. */
/* Matching workaround: <vector> before Boost places __vector_obj_imp::at after both
 * dispose/get_deleter pairs. Recheck if the container or shared pointer headers change. */
#include <vector>

#include "Game/Camera/CameraFactory.h"
#include "Game/Camera/CameraMode.h"
#include "Game/Camera/CameraManager.h"
/* Every file that includes the header of a singleton has its instance pointer, and the linker keeps
 * the first file's. The game has the pointers of these four in this file's .sbss (USA (GUPE8P)
 * 0x805EDFBC-0x805EDFCC), so the original included their headers too, although it uses only the
 * first. The compiler puts the pointer of the class that is defined last first. */
#include "Game/Camera/CameraScreenManager.h"
#include "Game/System/FileManager.h"
#include "Game/System/Render.h"
#include "Game/System/LandManager.h"

using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraManagerUnit;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::ViewAngles;

CameraManager::CameraManager() : m_factory(NULL) {
    m_units.clear();
    m_units.reserve(2);
    CameraScreenManager::Instance()->CreateScreens();
}

CameraManager::~CameraManager() {
    if (m_factory) {
        delete m_factory;
        m_factory = NULL;
    }
}

void CameraManager::SetEye(const Vector3 &eye, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetEye(eye);
    }
}

void CameraManager::SetLook(const Vector3 &look, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetLook(look);
    }
}

void CameraManager::SetPoints(const Vector3 &eye, const Vector3 &look, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetPoints(eye, look);
    }
}

void CameraManager::SetRoll(float roll, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetRoll(roll);
    }
}

void CameraManager::SetAngles(const Angle3 &angles, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetAngles(angles);
    }
}

void CameraManager::SetViewAngle(float angle, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetViewAngle(angle);
    }
}

void CameraManager::SetViewAngles(const ViewAngles &angles, int index) {
    boost::shared_ptr<CameraMode> mode = GetUnit(index)->GetMode();
    if (mode) {
        mode->SetViewAngles(angles);
    }
}

/* Matching workaround: the factory in CameraShake.h emits the shake deleter byte.
 * Including it at the top puts that byte at .sbss+0 and the singleton guard at +1.
 * The original has the guard first and the byte at +4. Recheck when the singleton
 * definition or the factory's original header is known. */
#include "Game/Camera/CameraShake.h"

using SonicteamUSA::System::Camera::CameraShake;

void CameraManager::StartShake(float duration, CameraShakeType type, int index) {
    GetUnit(index)->m_shake = CameraShake::Create(duration, type);
}

void CameraManager::StartShake(float duration, float amplitude, float frequency, int index) {
    GetUnit(index)->m_shake = CameraShake::Create(duration, amplitude, frequency);
}

void CameraManager::StopShake(int index) {
    CameraShake::Destroy(GetUnit(index)->m_shake);
}

void CameraManager::Initialize(CameraFactory *factory) {
    if (!m_factory) {
        m_factory = factory;
        for (u32 i = 0; i < 2; i++) {
            m_units.push_back(boost::shared_ptr<CameraManagerUnit>(new CameraManagerUnit(i)));
        }
        EnableUnit(0);
    }
}

void CameraManager::Update(float dt) {
    for (std::vector<boost::shared_ptr<CameraManagerUnit> >::iterator it = m_units.begin();
         it != m_units.end(); it++) {
        if ((*it)->m_enabled) {
            (*it)->Update(dt);
        }
    }
}

boost::shared_ptr<CameraManagerUnit> CameraManager::GetUnit(int index) {
    return m_units.at(index);
}

/* Matching workaround: stands in for a function that the linker removed. The file starts with the
 * copies of the vector's end() and begin() (USA (GUPE8P) 0x8000D094-0x8000D0F0), ahead of GetUnit,
 * which does not call them. The compiler puts an inline function's copy behind the first function
 * that calls it, and it generates a file's last function first, so the file ended in a function
 * that called begin() and then end(). The PS2 release (SLUS-21261) has the functions of a loop at
 * the same place, among them the iterator's increment (0x2B4C80-0x2B4D68). What the loop did is not
 * known. Revisit if a build that keeps the function turns up. */
void UnkDeadStripped_8000D094(CameraManager *manager) {
    std::vector<boost::shared_ptr<CameraManagerUnit> >::iterator it;
    for (it = manager->m_units.begin(); it != manager->m_units.end(); it++) {
    }
}
