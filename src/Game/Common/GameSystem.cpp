/* GameSystem (class name from RTTI; file name inferred from it): the base of the game's modes, the
 * set-up and shutdown of the game's systems (InitializeGame and FinalizeGame) and the frame step
 * with its frame timing (UpdateGame and UpdateFrameTime). */
#include "Game/Common/GameSystem.h"
#include <cstring>
#include "Game/Sound/AudioLoopManagerTask.h"
#include "Game/Sound/AudioManagerTask.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Common/DeltaMorphAnimManagerTask.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Effect/EffectSystemUSA.h"
#include "Game/Peripheral/GamePeripheralTask.h"
#include "Game/Common/NowLoading.h"
#include "Game/Effect/PJSLauncher.h"
#include "Game/Player/PlayerShadow.h"
#include "Game/Resource/ResourceManagerTask.h"
#include "Game/System/Singleton.h"
#include "Game/System/TDestroyManager.h"
#include "Game/Common/TGameDefaultParam.h"
#include "Game/System/TMovieManager.h"
#include "Game/Common/TPauseManager.h"
#include "Game/System/TPerfomance.h"
#include "Game/System/Task.h"
#include "Game/Common/TextureUVAnimManagerTask.h"
#include "Game/System/FilePathIndex.h"
#include "Game/System/FileManager.h"
#include "Game/System/TOneFile.h"
#include "Game/GameState/GameState.h"
#include "Game/System/HandleTable.h"
#include "Game/System/Render.h"
#include "Game/System/Fade.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Motion/MotionSystem.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/System/TCsdSystem.h"
#include "Game/Common/SystemModeManager.h"
#include "Game/Advertise/LoadingCsdProject.h"
#include "Game/System/ThreadBank.h"
#include "Game/Common/TextureUVAnimManager.h"
#include "Game/Common/DeltaMorphAnimManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Camera/PJSCameraSystem.h"
#include "Game/System/LandManager.h"
#include "Game/System/RsFramework.h"
#include "Game/Peripheral/Vibration.h"
#include "Game/System/DiscError.h"
#include "Game/Advertise/PalSel.h"
#include "Game/Peripheral/PadButtonSet.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Common/TaskManager.h"
#include "CRI/crimwsfd.h"
#include "layout_check.h"
#include "rw/rpuvanim.h"
#include "rw/rt2d.h"
#include "rw/rwcore.h"
#include <dolphin/card.h>

using SonicteamUSA::System::Camera::CameraScreenManager;

GameSystem *g_gameSystem;
/* Whether the current GameSystem's Initialize has returned true (name inferred). */
static u8 l_started;
/* The time of the last frame in seconds: a whole number of frame periods, or l_fixedFrameTime
 * when that is above 0, limited to the range from one period to maxFrameCount periods (name
 * inferred). */
static float l_frameTime;
/* The time between the last two frames in seconds, as measured (name inferred). */
static float l_measuredFrameTime;
/* A frame time in seconds that replaces the measured ones while it is above 0; the constructor
 * of GameSystem stores 0 (name inferred). */
static float l_fixedFrameTime;

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

GameSystem::GameSystem() {
    g_gameSystem = this;
    l_started = false;
    l_fixedFrameTime = 0.0f;
}

GameSystem::~GameSystem() {
    g_gameSystem = 0;
    l_started = false;
}

/* Tests files and directories against the disc path list. The copy converts lower-case letters to
 * upper case and backslashes to slashes. A path of 0x80 characters or more leaves no room for the
 * terminator. A first character below 'A' selects the 'A' range. The upper bound 'Z' is unchecked.
 * InitializeGame makes this the file manager's m_exists. */
inline bool FileExists(const char *path) {
    char name[0x80];
    for (int i = 0; i < sizeof(name); i++) {
        if (path[i] >= 'a' && path[i] <= 'z') {
            name[i] = path[i] - 0x20;
        } else if (path[i] == '\\') {
            name[i] = '/';
        } else {
            name[i] = path[i];
        }

        if (name[i] == '\0') {
            break;
        }
    }

    int first;
    int last;

    if (name[0] < 'A') {
        first = 0;
        last = g_firstPathByLetter[1];
    } else {
        first = g_firstPathByLetter[name[0] - 'A'];
        last = g_firstPathByLetter[name[0] - 'A' + 1];
    }

    if (first == -1) {
        return false;
    }

    for (int i = first; i < last; i++) {
        if (strcmp(g_filePaths[i], name) == 0) {
            return true;
        }
    }

    return false;
}

/* Stores the current video mode's size, depth, refresh rate and flag bits in g_gameState (see the
 * members' comments); does nothing when there is no current mode. The helper and its name are
 * inferred: InitializeGame and UpdateGame both contain this code, and writing it out in each gives
 * the same bytes. */
static inline void UpdateVideoMode() {
    GameState *global = &g_gameState;
    int mode = RwEngineGetCurrentVideoMode();

    if (mode >= 0) {
        RwVideoMode info;

        RwEngineGetVideoModeInfo(&info, mode);
        global->screenWidth = info.width;
        global->screenHeight = info.height;
        global->screenDepth = info.depth;
        global->refreshRate = info.refRate;

        if (info.refRate == 0) {
            if (IsPal50Hz()) {
                global->refreshRate = 50;
            } else {
                global->refreshRate = 60;
            }
        }

        global->isExclusive = (info.flags & rwVIDEOMODEEXCLUSIVE) != 0;
        global->isAntialiased =
            (info.flags & (rwVIDEOMODE_PS2_FSAASHRINKBLIT | rwVIDEOMODE_PS2_FSAAREADCIRCUIT)) != 0;
        global->isFullFrameInterlaced = (info.flags & rwVIDEOMODEFFINTERLACE) != 0;
    }
}

/* Sets up the game's systems, tasks and singletons once at start-up and returns true. */
bool InitializeGame() {
    UpdateVideoMode();
    Sonicteam::System::Singleton<ThreadBank,
                                 Sonicteam::System::CreateStatic<ThreadBank> >::Instance();

    int size = 0x70000;

    InitializeTaskSystem(&size);
    HandleTableSingleton::Instance();
    TaskManager::Instance();
    RenderLevelManager::Instance();
    Sonicteam::System::Singleton<SaveMessageManager,
                                 Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
        ->CreateDrawTask();
    FileManager::Instance()->Init(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    TGameDefaultParam::Instance()->Reset();
    TGameDefaultParam::Instance()->LoadFile("nukkoro.inf");
    TGameDefaultParam::Instance()->LoadFile("nukkoro2.inf");
    Sonicteam::System::Singleton<FilePathIndex,
                                 Sonicteam::System::CreateStatic<FilePathIndex> >::Instance();

    FileManager *file_manager = FileManager::Instance();

    file_manager->m_exists = FileExists;
    g_gameState.Init();
    g_oneFileTaskParent = TaskManager::Instance()->GetTaskRoot(TaskRoot::System);
    GamePeripheralSingleton::Instance()->Initialize();
    new GamePeripheralTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    InitButtonSets();
    Vibration::Manager::Instance()->Init();
    PJSCamera::Initialize();
    AudioManager::Instance()->Initialize();
    new AudioManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Audio));
    new AudioLoopManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Audio));
    new TDestroyManager(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    AudioManager::Instance()->LoadCommonSE();
    AudioManager::Instance()->CreateADXTask();

    if (g_gameState.refreshRate == 50) {
        InitializeMovieSystem(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene), 1);
    } else {
        InitializeMovieSystem(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene), 0);
    }

    SystemModeManager::Instance()->ChangeMode(SystemModeManager::MODE_WAITINIT);
    TCsdSystem::Instance();
    Sonicteam::System::Singleton<LoadingCsdProject,
                                 Sonicteam::System::CreateStatic<LoadingCsdProject> >::Instance()
        ->Load();
    new NowLoading(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    NowLoading::Show(-1);
    TPauseManager::Create();
    MotionSystem::Instance();

    ResourceManager *resourceManager = ResourceManager::Instance();

    resourceManager->m_firstFreeKey = RESOURCE_KEY_COUNT;
    new ResourceManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    new SonicteamUSA::System::DebugDisp;
    LandManager::Instance();
    InitializeFade(TaskManager::Instance()->GetTaskRoot(TaskRoot::System),
                   RenderLevelManager::Instance()->GetLevel(RenderLevel_OnFade));
    TextureUVAnimManager::Instance();
    new TextureUVAnimManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    DeltaMorphAnimManagerSingleton::Instance();
    CreateDeltaMorphAnimManagerTask();
    Player::Shadow::AddRefResources(CHARACTER_SHADOW);
    LoadEffectLauncher(EFFECT_LAUNCHER_COMMON);
    Effect::System::EffectSystem::SetInstance(new Effect::PJS::EffectSystemPJS);
    Sonicteam::System::Singleton<
        Effect::PJS::EffectManagerPJS,
        Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance();
    Rt2dOpen(CameraScreenManager::Instance()->m_camera);
    CreateSingletons();
    CARDInit();
#if !defined(VERSION_GUPE8P)
    /* Japan (GUPJ8P) and PAL (GUPP8P) only: adds 0x100 new entries to the list of UV animation
     * dictionaries. */
    _rwSListGetNewEntries(lbl_8056D748.dictionaries, 0x100,
                          rwMEMHINTDUR_EVENT | lbl_8056D748.dictChunkType);
#endif
    return true;
}

/* Shuts the game's systems down and returns true. */
bool FinalizeGame() {
    Rt2dClose();
    FinalizeMovieSystem();
    FinalizeFade();
    AudioManager::Instance()->DestroyADXTask();
    AudioManager::Instance()->ReleaseCommonSE();
    AudioManager::Instance()->Finalize();
    GamePeripheralSingleton::Instance()->Finalize();
    FinalizeTaskSystem();
    return true;
}

/* Runs one frame and returns true, or false while the current GameSystem's Initialize still returns
 * false. Until Initialize has returned true, a call only tries it again and, on success, updates
 * the tasks. Afterwards each call measures the frame time, updates the tasks and the pause manager
 * and asks Update whether the GameSystem has ended; when it has, the GameSystem is deleted, the
 * tasks are updated three more times and ChangeToNextMode creates the next one.
 *
 * g_gameSystem is used without a null test, so a live current GameSystem must exist before the
 * first call (InitializeGame has ChangeMode create it).
 *
 * Original behaviour: when Finalize returns false, the function loops forever. */
bool UpdateGame() {
    HandleResetButton(!g_gameState.canReset);
    g_gameState.canReset = true;

    if (!l_started) {
        if (!g_gameSystem->Initialize()) {
            return false;
        }

        TaskManager::Instance()->Update(l_frameTime);
        l_started = true;
        return true;
    }

    UpdateVideoMode();
    Sonicteam::System::Singleton<ThreadBank,
                                 Sonicteam::System::CreateStatic<ThreadBank> >::Instance()
        ->DeleteFinished();
    UpdateFrameTime();
    g_unclampedFrameTime = l_measuredFrameTime;
    Chao::CSD::SetDefaultStep(l_frameTime);

    int frames = g_gameState.frameTime.frameCount;

    if (frames > g_gameState.frameTime.maxFrameCount) {
        frames = g_gameState.frameTime.maxFrameCount;
    }

    stMtnSetSpeedFactor(60.0f / static_cast<float>(g_gameState.refreshRate) *
                        static_cast<float>(frames));
    TaskManager::Instance()->Update(l_frameTime);
    TPauseManager::Instance()->ApplyRequest();

    if (g_gameSystem->Update()) {
        if (!g_gameSystem->Finalize()) {
            for (;;) {
            }
        }

        delete g_gameSystem;
        g_gameSystem = 0;
        TaskManager::Instance()->Update(l_frameTime);
        TaskManager::Instance()->Update(l_frameTime);
        TaskManager::Instance()->Update(l_frameTime);
        TDestroyManager::DestroyAll();
        SystemModeManager::Instance()->ChangeToNextMode();

        TPauseManager::Instance()->Disable();
        return true;
    }

    return true;
}

/* Returns time rounded up to a whole number of periods. The helper and its name are inferred:
 * UpdateFrameTime contains this code three times, and writing it out gives the same bytes. */
static inline u64 RoundUpToPeriod(u64 time, int period) {
    return (time + period - 1) / period * period;
}

/* Measures the frame time. The frame period in microseconds is 1000000 divided by the refresh
 * rate (g_gameState.refreshRate), truncated. Unless frameTime.noFrameWait is set, the function
 * first waits until frameTime.frameInterval periods separate the current time, rounded up to a
 * period, from the previous frame's time rounded up the same way. It stores that difference in
 * l_frameTime and the time since the previous call in l_measuredFrameTime, both in seconds, and
 * replaces both with l_fixedFrameTime when that is above 0. l_frameTime is then limited to the
 * range from one period to maxFrameCount periods and passed to FrameTime::Update with the number of
 * periods of the difference. The first call takes the current time as the previous frame's time.
 * refreshRate must hold a valid rate before the first call (above 0 and small enough to give a
 * period of at least 1): the period is computed from 1 / refreshRate and then used as an integer
 * divisor, and UpdateVideoMode leaves refreshRate as it is when there is no current video mode. */
void UpdateFrameTime() {
    /* Set until the first call has taken the current time as the previous frame's. */
    static bool first = true;
    static u64 last_time;
    u64 now;

    int period =
        static_cast<int>(1000000.0f * (1.0f / static_cast<float>(g_gameState.refreshRate)));
    float max_time = 0.000001f * static_cast<float>(period) *
                     static_cast<float>(g_gameState.frameTime.maxFrameCount);

    if (first) {
        last_time = RsMicroTimer();
        first = false;
    }

    u64 start = RoundUpToPeriod(last_time, period);
    now = RsMicroTimer();
    u64 elapsed = RoundUpToPeriod(now, period) - start;

    if (g_movieManager) {
        mwPlySwitchToIdle();
    }

    if (!g_gameState.frameTime.noFrameWait) {
        while (elapsed < g_gameState.frameTime.frameInterval * period) {
            now = RsMicroTimer();
            elapsed = RoundUpToPeriod(now, period) - start;
        }
    }

    l_frameTime = 0.000001f * static_cast<float>(elapsed);
    l_measuredFrameTime = 0.000001f * static_cast<float>(now - last_time);
    last_time = now;

    if (l_fixedFrameTime > 0.0f) {
        l_frameTime = l_fixedFrameTime;
        l_measuredFrameTime = l_fixedFrameTime;
    }

    if (l_frameTime > max_time) {
        l_frameTime = max_time;
    } else if (l_frameTime < 0.000001f * static_cast<float>(period)) {
        l_frameTime = 0.000001f * static_cast<float>(period);
    }

    g_gameState.frameTime.Update(elapsed / period, l_frameTime);
    g_gameState.clock.Update(g_tasksPaused);
}
