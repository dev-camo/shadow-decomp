#include "Game/ExternalCameraRequest.h"

#include "Game/GetTaskGroup.h"
#include "Game/SetCameraDataManager.h"
#include "Game/Task.h"
#include "Game/UnkFollowerManager_80099954.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkTaskGroup_801D0A78.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <algorithm>
#include <vector>

namespace PJSCamera {

class StageCameraManager : public Task {
  public:
    StageCameraManager(Task *parent, int index);

    /* 0x28 */ u8 field_0x28[0x8];
};
CHECK_SIZEOF(StageCameraManager, 0x30);

} // namespace PJSCamera

extern "C" {
void fn_801C9304(PJSCamera::StageCameraManager *manager,
                 boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode);
void fn_801C934C(PJSCamera::StageCameraManager *manager,
                 boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1,
                 const UnkCameraParams_8000B31C *params, u32 flags, int arg4);
void fn_801C93B4(PJSCamera::StageCameraManager *manager,
                 boost::shared_ptr<PJSCamera::ExternalCameraRequest> request);
void fn_801C948C(PJSCamera::StageCameraManager *manager,
                 boost::shared_ptr<PJSCamera::ExternalCameraRequest> request);
void fn_801C94E0(PJSCamera::StageCameraManager *manager);
}

namespace {

inline void DisableManagerEntry(UnkManager_80009548 *manager, int index) {
    fn_8000D0F0(manager, index)->field_0x0[0] = 0;
}

} // namespace

UnkFollowerManager_80099954::UnkFollowerManager_80099954() : m_count(-1), m_setData(0) {
    m_managers.clear();
}

UnkFollowerManager_80099954::~UnkFollowerManager_80099954() {}

void UnkFollowerManager_80099954::fn_801CF04C(u32 index) {
    PJSCamera::StageCameraManager *manager = GetStageCameraManager(index);
    if (manager != 0) {
        fn_801C94E0(manager);
    }
}

extern "C" boost::weak_ptr<PJSCamera::ExternalCameraRequest>
fn_801CED24(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1, int arg2,
            const UnkCameraParams_8000B31C *arg3, int arg4, const UnkCameraParams_8000B31C *arg5,
            int arg6) {
    boost::shared_ptr<PJSCamera::ExternalCameraRequest> request(
        new PJSCamera::ExternalCameraRequest(mode, arg1, arg2, arg3, arg4, arg5, arg6));
    PJSCamera::StageCameraManager *manager = fn_80099954()->GetStageCameraManager(mode->field_0xA0);
    if (manager != 0) {
        fn_801C948C(manager, request);
        return boost::weak_ptr<PJSCamera::ExternalCameraRequest>(request);
    }
    request.reset();
    return boost::weak_ptr<PJSCamera::ExternalCameraRequest>(request);
}

extern "C" void fn_801CEAD4(boost::weak_ptr<PJSCamera::ExternalCameraRequest> &request) {
    boost::shared_ptr<PJSCamera::ExternalCameraRequest> locked(request.lock());
    if (locked.get() != 0) {
        PJSCamera::StageCameraManager *manager =
            fn_80099954()->GetStageCameraManager(locked->GetCameraMode()->GetFieldA0());
        if (manager != 0) {
            fn_801C93B4(manager, locked);
        }
    }
    request.reset();
}

void UnkFollowerManager_80099954::fn_801CEA54(
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1,
    const UnkCameraParams_8000B31C *params, u32 flags, int arg4) {
    PJSCamera::StageCameraManager *manager = GetStageCameraManager(mode->field_0xA0);
    if (manager != 0) {
        fn_801C934C(manager, mode, arg1, params, flags, arg4);
    }
}

void UnkFollowerManager_80099954::fn_801CE9F4(
    boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode) {
    PJSCamera::StageCameraManager *manager = GetStageCameraManager(mode->field_0xA0);
    if (manager != 0) {
        fn_801C9304(manager, mode);
    }
}

void UnkFollowerManager_80099954::InitStage(int stageId) {
    Task *parent = GetTaskGroup()->field_0x0;
    if (fn_80176C3C(fn_800B74B4(), -1)->field_0x8 & 4) {
        m_count = 2;
        fn_8000D270(fn_80009548(), 1);
    } else {
        m_count = 1;
    }
    if (m_setData == 0) {
        m_setData = new SetCameraDataManager(stageId);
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
                    DisableManagerEntry(fn_80009548(), 1);
                }
                m_count = -1;
            }
        }
    }
}

PJSCamera::StageCameraManager *UnkFollowerManager_80099954::GetStageCameraManager(u32 index) {
    if (m_managers.size() > index) {
        return m_managers.at(index);
    }
    return 0;
}
