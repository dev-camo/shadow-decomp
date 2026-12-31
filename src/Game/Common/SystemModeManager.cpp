/* SystemModeManager, which creates the next GameSystem, the start-up function CreateSingletons that
 * calls the game's singleton accessors, and the out-of-line copies of the accessors, destructors
 * and container functions that CreateSingletons is the first in the link to use.
 *
 * The file name is inferred from the class and from the place of the file: here the files are
 * linked in alphabetical order, and USA (GUPE8P, 0x801E5840) and the PS2 release (SLUS-21261,
 * 0x2D1FE0) have this one between SaveData and Target. SaveData.cpp is another file: the North
 * American Xbox release links ScoreData.cpp (0x5C400) between SaveData.cpp (0x5BC20) and the
 * members of SystemModeManager (0x5C5D0).
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. The out-of-line copies come after CreateSingletons in the reverse order of
 * their first call, each followed by the destructor it registers. */
/* Include vector first. Otherwise the tree cleanups precede the vector destructor and its
 * three accessors instead of following them. */
#include <vector>
#include "Game/Advertise/Advertise.h"
#include "Game/Weapon/Bullet/BulletManagerTask.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Common/UnkObject_801DDE9C.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Event/PjsEventActionEffect.h"
#include "Game/Camera/PJSCameraSystem.h"
#include "Game/Gadget/Common/LightColli.h"
/* Matching workaround: ElecPanelManagerTask.h follows LightColli.h because the compiler emits the
 * container functions in the order the container types are first declared, and the original places
 * the light-collision containers' copies before the ElecPanel manager's (0x801E6948-0x801E6EE0).
 * Revisit if the original header layout becomes known. */
#include "Game/Gadget/Cyber/ElecPanelManagerTask.h"
#include "Game/Common/NowLoading.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Collision/RangeTriangle.h"
#include "Game/System/Singleton.h"
#include "Game/Event/StageAction.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/GameInfo/StageTitleTask.h"
#include "Game/System/TBGReadManager.h"
#include "Game/Stage/FogData.h"
#include "Game/Common/TGameDefaultParam.h"
#include "Game/System/TPjsCsd.h"
#include "Game/Event/EventControl.h"
#include "Game/Common/TargetManageTask.h"
#include "Game/Common/Target.h"
#include "Game/System/Task.h"
#include "Game/Common/CharCommandManager.h"
#include "Game/System/FilePathIndex.h"
#include "Game/System/FileManager.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/System/HandleTable.h"
#include "Game/GameInfo/ItemIcon.h"
#include "Game/Motion/MotionSystem.h"
#include "Game/System/WeakListPool.h"
#include "Game/System/TextureManager.h"
#include "Game/Event/EventPackList.h"
#include "Game/Common/PlayTime.h"
#include "Game/System/Render.h"
#include "Game/System/UnkLock_800379E4.h"
#include "Game/Camera/CameraManager.h"
#include "Game/System/TTextureChangeManager.h"
#include "Game/System/InitManager.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/GameInfo/ResultManager.h"
#include "Game/Event/PjsEventScript.h"
#include "Game/Event/EventMovieManager.h"
#include "Game/System/TMessageDisp.h"
#include "Game/System/TCsdSystem.h"
#include "Game/System/TOneFileAsyncManager.h"
#include "Game/Path/UnkObject_8001C5C8.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "Game/Collision/UnkObject_800C18AC.h"
#include "Game/Common/UnkObject_801E29CC.h"
#include "Game/Common/SystemModeManager.h"
#include "Game/Common/UnkObject_801E68A4.h"
#include "Game/Advertise/CsdProjectCache.h"
#include "Game/Advertise/AdvModeManager.h"
#include "Game/Advertise/LoadingCsdProject.h"
#include "Game/Advertise/AdvMessageManager.h"
#include "Game/SaveCycle/SaveCycleCardTaskOwner.h"
#include "Game/Set/SetManager.h"
#include "Game/System/SharedList.h"
#include "Game/System/RasterCache.h"
#include "Game/Common/TextureUVAnimManager.h"
#include "Game/Common/DeltaMorphAnimManager.h"
#include "Game/System/CLIGHT.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Sound/AudioLoopManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetMultiTrigerManager.h"
#include "Game/System/VertexFormats.h"
#include "Game/Collision/CollisionResultPool.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionManager.h"
#include "Game/System/WaitInitialize.h"
#include "Game/System/LandManager.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/Vehicle/CarDriverMotions.h"
#include "Game/Advertise/fn_802C8308.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/MessageManager.h"
#include "Game/Stage/StageTriggerEvent.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include <map>
#include <set>
#include <string>
#include "layout_check.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraScreenManager;

/* The class of a static object that only CreateSingletons reaches, through its accessor (USA
 * 0x801E5C8C). It has no constructor, and the object is zero-filled storage of which nothing but
 * the size is known (placeholder name after the accessor). */
class UnkObject_801E5C8C {
  public:
    /* 0x0 */ u8 field_0x0[0x8];
};
CHECK_SIZEOF(UnkObject_801E5C8C, 0x8);

extern "C" void CreateSingletons(void) {
    PlayerManager::Instance();
    NpcManager::Instance();
    BulletManagerSingleton::Instance();
    MissionManager::Instance();
    SetManager::Instance();
    ResourceManager::Instance();
    SharedListPoolSingleton::Instance();
    WeakListPoolSingleton::Instance();
    CollisionDetailPoolSingleton::Instance();
    CollisionResultPoolSingleton::Instance();
    CollisionResultListPoolSingleton::Instance();
    RangeTrianglePoolSingleton::Instance();
    MessageManager::Instance();
    Singleton<ResultManager, CreateStatic<ResultManager> >::Instance();
    UnkObject_801E68A4::Instance();
    StageTitleManager::Instance();
    PjsEventScriptSingleton::Instance();
    FogData::Instance();
    Vehicle::CarDriverMotionsSingleton::Instance();
    CLIGHT::Instance();
    LightColliManager::Instance();
    TTextureChangeManagerSingleton::Instance();
    RasterCacheGetCount();
    CollisionManagerSingleton::Instance();
    CollisionDetailPoolSingleton::Instance();
    CollisionResultPoolSingleton::Instance();
    CollisionResultListPoolSingleton::Instance();
    UnkObject_8001C5C8::Instance();
    PathManager::Instance();
    RangeTrianglePoolSingleton::Instance();
    UnkLockSingleton::Instance();
    TextureManagerSingleton::Instance();
    FadeManagerSingleton::Instance();
    FileManager::Instance();
    HandleListPoolSingleton::Instance();
    HandleTableSingleton::Instance();
    InitManagerSingleton::Instance();
    LandManager::Instance();
    TOneFileAsyncManagerSingleton::Instance();
    UnkObject_801E6488::Instance();
    CameraManager::Instance();
    CameraScreenManager::Instance();
    VertexFormatsSingleton::Instance();
    MotionSystem::Instance();
    TCsdSystem::Instance();
    EventPackListSingleton::Instance();
    Singleton<ElecPanelManager, CreateStatic<ElecPanelManager> >::Instance();
    Singleton<CharCommandManager, CreateStatic<CharCommandManager> >::Instance();
    GadgetMultiTrigerManagerSingleton::Instance();
    Singleton<CharCommandManager, CreateStatic<CharCommandManager> >::Instance();
    CharInfoTableSingleton::Instance();
    UnkObject_801E68A4::Instance();
    UnkObject_801DDE9C::Instance();
    DeltaMorphAnimManagerSingleton::Instance();
    Singleton<FilePathIndex, CreateStatic<FilePathIndex> >::Instance();
    TGameDefaultParam::Instance();
    GamePeripheralSingleton::Instance();
    Singleton<UnkObject_801E29CC, CreateStatic<UnkObject_801E29CC> >::Instance();
    MessageManager::Instance();
    Singleton<BuildDate, CreateStatic<BuildDate> >::Instance();
    RenderLevelManager::Instance();
    SaveData::Instance();
    SystemModeManager::Instance();
    TargetManager::Instance();
    TaskManager::Instance();
    TextureUVAnimManager::Instance();
    Singleton<CsdProjectCache, CreateStatic<CsdProjectCache> >::Instance();
    Singleton<AdvModeManager, CreateStatic<AdvModeManager> >::Instance();
    Singleton<AdvMessageManager, CreateStatic<AdvMessageManager> >::Instance();
    Singleton<AdvStoryCheckHolder, CreateStatic<AdvStoryCheckHolder> >::Instance();
    Singleton<AdvBgmSelector, CreateStatic<AdvBgmSelector> >::Instance();
    Singleton<UnkObject_801E5C8C, CreateStatic<UnkObject_801E5C8C> >::Instance();
    Singleton<AudioLoopManager, CreateStatic<AudioLoopManager> >::Instance();
    AudioManager::Instance();
    PJSCamera::PJSCameraSystem::Instance();
    PJSCamera::StageCameraSystem::Instance();
    UnkObject_800C18AC::Instance();
    CharaColliManagerSingleton::Instance();
    Singleton<Effect::PJS::EffectManagerPJS,
              CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance();
    EnemyManager::Instance();
    Singleton<ResultManager, CreateStatic<ResultManager> >::Instance();
    StageTitleManager::Instance();
    UnkObject_800A26E0::Instance();
    SaveCycle::CardTaskOwner::Instance();
    Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance();
    SetManager::Instance();
    StageActionManager::Instance();
    StageInfoTable::Instance();
    StageStatus::Instance();
    StageTriggerEvent::Instance();
    EventControl::Instance();
    EventMovieManager::Instance();
    EventPackListSingleton::Instance();
    PjsEventActionEffectSingleton::Instance();
    PjsEventScriptSingleton::Instance();
    ItemIcon::ManagerSingleton::Instance();
    FogData::Instance();
    GadgetMultiTrigerManagerSingleton::Instance();
    LightColliManager::Instance();
    Singleton<ElecPanelManager, CreateStatic<ElecPanelManager> >::Instance();
    MissionManager::Instance();
    Singleton<LoadingCsdProject, CreateStatic<LoadingCsdProject> >::Instance();
    Vehicle::CarDriverMotionsSingleton::Instance();
    BulletManagerSingleton::Instance();
}

SystemModeManager::SystemModeManager() {
    m_nextMode = MODE_NONE;
}

void SystemModeManager::ChangeMode(Mode mode) {
    NowLoading::Hide();

    switch (mode) {
    case MODE_WAITINIT:
        new WaitInitialize;
        break;
    case MODE_ADVERTISE:
        new Advertise;
        break;
    case MODE_STAGESEQUENCE:
        new StageSequence::Manager;
        break;
    case 13:
        break;
    }

    m_nextMode = MODE_NONE;
}

void SystemModeManager::ChangeToNextMode() {
    ChangeMode(m_nextMode);
}

void SystemModeManager::SetNextMode(Mode mode) {
    m_nextMode = mode;
}

SystemModeManager::Mode SystemModeManager::GetStartMode(int arg) {
    return MODE_ADVERTISE;
}

SystemModeManager::Mode SystemModeManager::SelectStartMode() {
    m_nextMode = MODE_ADVERTISE;
    return m_nextMode;
}
