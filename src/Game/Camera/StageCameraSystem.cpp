/* PJSCamera::StageCameraSystem and the functions that make and release external camera requests,
 * USA (GUPE8P) 0x801CE644-0x801CF36C. File name inferred: the North American Xbox release links
 * this part of the folder in alphabetical order, and this one (0x164940) stands behind
 * StageCameraPostProcess.cpp there. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */

/* Matching workaround: <vector> before Boost places __vector_imp::at after the counter's
 * dispose/get_deleter pair, with the range error string after the deleter name. The reverse
 * order swaps both. Recheck when the container or shared pointer headers change. */
#include <vector>

#include "Game/Camera/ExternalCameraRequest.h"

#include "Game/Camera/CameraMode.h"
#include "Game/Camera/PJSCameraSystem.h"
#include "Game/Camera/SetCameraDataManager.h"
#include "Game/Camera/StageCameraManager.h"
#include "Game/System/Task.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Stage/StageInfoTable.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <algorithm>

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;

namespace PJSCamera {

StageCameraSystem::StageCameraSystem() : m_count(-1), m_setData(0) {
    m_managers.clear();
}

StageCameraSystem::~StageCameraSystem() {}

void StageCameraSystem::ResetCamera(u32 unitIndex) {
    StageCameraManager *manager = GetStageCameraManager(unitIndex);
    if (manager) {
        manager->ResetCamera();
    }
}

boost::weak_ptr<ExternalCameraRequest>
CreateExternalCameraRequest(boost::shared_ptr<CameraMode> mode, int flags, int adjustId,
                            const CameraAdjustParam *adjustParams, int returnAdjustId,
                            const CameraAdjustParam *returnAdjustParams, int returnFlags) {
    boost::shared_ptr<ExternalCameraRequest> request(new ExternalCameraRequest(
        mode, flags, adjustId, adjustParams, returnAdjustId, returnAdjustParams, returnFlags));
    StageCameraManager *manager =
        StageCameraSystem::Instance()->GetStageCameraManager(mode->GetUnitIndex());
    if (manager) {
        manager->AddRequest(request);
        return boost::weak_ptr<ExternalCameraRequest>(request);
    }
    request.reset();
    return boost::weak_ptr<ExternalCameraRequest>(request);
}

void ReleaseExternalCameraRequest(boost::weak_ptr<ExternalCameraRequest> &request) {
    boost::shared_ptr<ExternalCameraRequest> locked(request.lock());
    if (locked) {
        StageCameraManager *manager =
            StageCameraSystem::Instance()->GetStageCameraManager(locked->GetMode()->GetUnitIndex());
        if (manager) {
            manager->RemoveRequest(locked);
        }
    }
    request.reset();
}

void StageCameraSystem::SetExternalBaseCamera(boost::shared_ptr<CameraMode> mode, int adjustId,
                                              const CameraAdjustParam *adjustParams,
                                              u32 requestFlags, int flags) {
    StageCameraManager *manager = GetStageCameraManager(mode->m_unitIndex);
    if (manager) {
        manager->SetExternalBaseCamera(mode, adjustId, adjustParams, requestFlags, flags);
    }
}

void StageCameraSystem::ClearExternalBaseCamera(boost::shared_ptr<CameraMode> mode) {
    StageCameraManager *manager = GetStageCameraManager(mode->m_unitIndex);
    if (manager) {
        manager->ClearExternalBaseCamera(mode);
    }
}

void StageCameraSystem::InitStage(int stageNumber) {
    Task *parent = PJSCameraSystem::Instance()->m_preTask;
    if (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_TWO_PLAYER) {
        m_count = 2;
        CameraManager::Instance()->EnableUnit(1);
    } else {
        m_count = 1;
    }
    if (!m_setData) {
        m_setData = new SetCameraDataManager(stageNumber);
        m_setData->RequestFileLoad();
    }
    for (int i = 0; i < m_count; ++i) {
        m_managers.push_back(new StageCameraManager(parent, i));
    }
}

void StageCameraSystem::RemoveStageCameraManager(StageCameraManager *manager) {
    if (!m_managers.empty()) {
        std::vector<StageCameraManager *>::iterator it =
            std::find(m_managers.begin(), m_managers.end(), manager);
        if (it != m_managers.end()) {
            m_managers.erase(it);
            if (m_managers.empty()) {
                if (m_setData) {
                    delete m_setData;
                }
                m_setData = 0;
                if (m_count == 2) {
                    CameraManager::Instance()->DisableUnit(1);
                }
                m_count = -1;
            }
        }
    }
}

/* Matching workaround: stands in for a function that the linker removed. The vector's end() and
 * begin() (USA (GUPE8P) 0x801CE6E0 and 0x801CE720) stand before RemoveStageCameraManager, the only
 * remaining function that calls them. The compiler puts an inline function's copy behind the first
 * function that calls it, and it generates a file's last function first, so there was a function
 * here that called begin() and then end(). The PS2 release (SLUS-21261) has end() (0x432150) and
 * the iterator's increment (0x4321A0) and dereference (0x4321E0) at the same place, so the function
 * had a loop over the vector. What the loop did is not known. Revisit if a build that keeps the
 * function turns up. */
void UnkDeadStripped_801CE6E0(StageCameraSystem *system) {
    std::vector<StageCameraManager *>::iterator it;
    for (it = system->m_managers.begin(); it != system->m_managers.end(); it++) {
    }
}

StageCameraManager *StageCameraSystem::GetStageCameraManager(u32 unitIndex) {
    if (m_managers.size() > unitIndex) {
        return m_managers.at(unitIndex);
    }
    return 0;
}

} // namespace PJSCamera
