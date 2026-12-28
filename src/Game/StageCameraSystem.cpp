/* The object that keeps the stage camera managers, and the functions that add and remove external
 * camera requests, USA (GUPE8P) 0x801CE644-0x801CF36C. File name inferred: the North American Xbox
 * release links the files of a folder in alphabetical order, and this one (0x164940) stands behind
 * StageCameraPostProcess.cpp there. */

/* Matching workaround: <vector> before Boost places __vector_imp::at after the counter's
 * dispose/get_deleter pair, with the range error string after the deleter name. The reverse
 * order swaps both. Recheck when the container or shared pointer headers change. */
#include <vector>

#include "Game/ExternalCameraRequest.h"

#include "Game/CameraMode.h"
#include "Game/PJSCameraSystem.h"
#include "Game/SetCameraDataManager.h"
#include "Game/StageCameraManager.h"
#include "Game/Task.h"
#include "Game/StageCameraSystem.h"
#include "Game/CameraManager.h"
#include "Game/StageInfoTable.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <algorithm>

using PJSCamera::SetCameraDataManager;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;

UnkFollowerManager_80099954::UnkFollowerManager_80099954() : m_count(-1), m_setData(0) {
    m_managers.clear();
}

UnkFollowerManager_80099954::~UnkFollowerManager_80099954() {}

void UnkFollowerManager_80099954::fn_801CF04C(u32 index) {
    PJSCamera::StageCameraManager *manager = GetStageCameraManager(index);
    if (manager != 0) {
        manager->ResetCamera();
    }
}

namespace PJSCamera {

boost::weak_ptr<ExternalCameraRequest>
CreateExternalCameraRequest(boost::shared_ptr<CameraMode> mode, int flags, int adjustId,
                            const CameraAdjustParam *adjustParams, int returnAdjustId,
                            const CameraAdjustParam *returnAdjustParams, int returnFlags) {
    boost::shared_ptr<ExternalCameraRequest> request(new ExternalCameraRequest(
        mode, flags, adjustId, adjustParams, returnAdjustId, returnAdjustParams, returnFlags));
    StageCameraManager *manager =
        UnkFollowerManagerSingleton_80099954::Instance()->GetStageCameraManager(mode->m_unitIndex);
    if (manager != 0) {
        manager->AddRequest(request);
        return boost::weak_ptr<ExternalCameraRequest>(request);
    }
    request.reset();
    return boost::weak_ptr<ExternalCameraRequest>(request);
}

void ReleaseExternalCameraRequest(boost::weak_ptr<ExternalCameraRequest> &request) {
    boost::shared_ptr<ExternalCameraRequest> locked(request.lock());
    if (locked.get() != 0) {
        StageCameraManager *manager =
            UnkFollowerManagerSingleton_80099954::Instance()->GetStageCameraManager(
                locked->GetMode()->GetUnitIndex());
        if (manager != 0) {
            manager->RemoveRequest(locked);
        }
    }
    request.reset();
}

} // namespace PJSCamera

void UnkFollowerManager_80099954::fn_801CEA54(
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1,
    const CameraAdjustParam *params, u32 flags, int arg4) {
    PJSCamera::StageCameraManager *manager = GetStageCameraManager(mode->m_unitIndex);
    if (manager != 0) {
        manager->SetExternalBaseCamera(mode, arg1, params, flags, arg4);
    }
}

void UnkFollowerManager_80099954::fn_801CE9F4(
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode) {
    PJSCamera::StageCameraManager *manager = GetStageCameraManager(mode->m_unitIndex);
    if (manager != 0) {
        manager->ClearExternalBaseCamera(mode);
    }
}

void UnkFollowerManager_80099954::InitStage(int stageNumber) {
    Task *parent = UnkTaskGroup_801D0A78::Instance()->field_0x0;
    if (StageInfoTable::Instance()->FindRecord(-1)->flags & StageInfo::FLAG_TWO_PLAYER) {
        m_count = 2;
        CameraManager::Instance()->EnableUnit(1);
    } else {
        m_count = 1;
    }
    if (m_setData == 0) {
        m_setData = new SetCameraDataManager(stageNumber);
        m_setData->RequestFileLoad();
    }
    for (int i = 0; i < m_count; ++i) {
        m_managers.push_back(new PJSCamera::StageCameraManager(parent, i));
    }
}

void UnkFollowerManager_80099954::RemoveStageCameraManager(PJSCamera::StageCameraManager *manager) {
    if (!m_managers.empty()) {
        std::vector<PJSCamera::StageCameraManager *>::iterator it =
            std::find(m_managers.begin(), m_managers.end(), manager);
        if (it != m_managers.end()) {
            m_managers.erase(it);
            if (m_managers.empty()) {
                if (m_setData != 0) {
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
void UnkDeadStripped_801CE6E0(UnkFollowerManager_80099954 *managers) {
    std::vector<PJSCamera::StageCameraManager *>::iterator it;
    for (it = managers->m_managers.begin(); it != managers->m_managers.end(); it++) {
    }
}

PJSCamera::StageCameraManager *UnkFollowerManager_80099954::GetStageCameraManager(u32 index) {
    if (m_managers.size() > index) {
        return m_managers.at(index);
    }
    return 0;
}
