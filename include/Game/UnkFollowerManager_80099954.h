#ifndef GAME_UNKFOLLOWERMANAGER_80099954_H
#define GAME_UNKFOLLOWERMANAGER_80099954_H

#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "Game/Singleton.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <vector>

class SetCameraDataManager;

namespace PJSCamera {
class StageCameraManager;
} // namespace PJSCamera

/* The object that fn_80099954 returns (placeholder name): a function-local static that the
 * function constructs (USA 0x801CF160) and registers for destruction on the first call. Holds the
 * active stage camera count (1 or 2, -1 when uninitialized), the stage's SetCameraDataManager, and
 * the vector of PJSCamera::StageCameraManager tasks (member and method names inferred). */
class UnkFollowerManager_80099954 {
  public:
    UnkFollowerManager_80099954();
    ~UnkFollowerManager_80099954();

    PJSCamera::StageCameraManager *GetStageCameraManager(u32 index);
    /* Erases manager from m_managers; when empty, deletes m_setData, clears entry 1's active byte
     * in the camera manager when m_count == 2 (requires a live entry 1), and sets m_count to
     * -1. */
    void RemoveStageCameraManager(PJSCamera::StageCameraManager *manager);
    /* Initializes m_count (2 when bit 2 of field_0x8 of the current stage's record is set, else 1;
     * see UnkObject_800B74B4::FindRecord), creates and loads SetCameraDataManager when m_setData is
     * null (assumes allocation succeeds; no null check before RequestFileLoad), and spawns m_count
     * StageCameraManager tasks under UnkTaskGroup_801D0A78::Instance()->field_0x0 (assumes non-null
     * task group and stage record). */
    void InitStage(int stageId);
    /* Forwards mode to ClearExternal on the manager for mode->field_0xA0 (requires live mode). */
    void fn_801CE9F4(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode);
    /* Forwards mode and the values to SetExternal on the manager for mode->field_0xA0 (requires
     * live mode). The parameter types follow UnkCameraSources_801C9200::SetExternal
     * (Game/fn_801C88A8.h), which receives them unchanged; the Coaster gadget passes 2, a camera
     * parameter block, 0 and 1 (USA (GUPE8P) 0x801313F8). */
    void fn_801CEA54(boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode, int arg1,
                     const UnkCameraParams_8000B31C *params, u32 flags, int arg4);
    void fn_801CF04C(u32 index);

    /* 0x00 */ int m_count;
    /* 0x04 */ SetCameraDataManager *m_setData;
    /* 0x08 */ std::vector<PJSCamera::StageCameraManager *> m_managers;
};
CHECK_SIZEOF(UnkFollowerManager_80099954, 0x14);
CHECK_OFFSETOF(UnkFollowerManager_80099954, m_setData, 0x04);
CHECK_OFFSETOF(UnkFollowerManager_80099954, m_managers, 0x08);

typedef Sonicteam::System::Singleton<UnkFollowerManager_80099954,
                                     Sonicteam::System::CreateStatic<UnkFollowerManager_80099954> >
    UnkFollowerManagerSingleton_80099954;

#endif
