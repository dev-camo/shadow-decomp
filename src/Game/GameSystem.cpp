/* GameSystem (class name from RTTI; file name inferred from it): the base of the game's modes,
 * the set-up and shutdown of the game's systems (fn_801E2234 and fn_801E21E4) and the frame step
 * with its frame timing (fn_801E1EB8 and UpdateFrameTime). */
#include "Game/GameSystem.h"
#include <cstring>
#include "Game/AudioLoopManagerTask.h"
#include "Game/AudioManagerTask.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/DebugDisp.h"
#include "Game/DeltaMorphAnimManagerTask.h"
#include "Game/EffectLauncher.h"
#include "Game/EffectManagerPJS.h"
#include "Game/EffectSystemUSA.h"
#include "Game/GamePeripheralTask.h"
#include "Game/NowLoading.h"
#include "Game/PJSLauncher.h"
#include "Game/PlayerShadow.h"
#include "Game/ResourceManagerTask.h"
#include "Game/Singleton.h"
#include "Game/TDestroyManager.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TMovieManager.h"
#include "Game/TPauseManager.h"
#include "Game/TPerfomance.h"
#include "Game/Task.h"
#include "Game/TextureUVAnimManagerTask.h"
#include "Game/UnkFileIndex_801E2878.h"
#include "Game/FileManager.h"
#include "Game/TOneFile.h"
#include "Game/GameState.h"
#include "Game/UnkHandleTable_80045E58.h"
#include "Game/Render.h"
#include "Game/Fade.h"
#include "Game/SaveMessageManager.h"
#include "Game/MotionSystem.h"
#include "Game/GamePeripheral.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/LoadingCsdProject.h"
#include "Game/UnkObject_80359424.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/UnkRegistry_801DE414.h"
#include "Game/ResourceManager.h"
#include "Game/CameraScreenManager.h"
#include "Game/AudioManager.h"
#include "Game/PJSCameraSystem.h"
#include "Game/LandManager.h"
#include "Game/RsFramework.h"
#include "Game/Vibration.h"
#include "Game/DiscError.h"
#include "Game/PalSel.h"
#include "Game/PadButtonSet.h"
#include "Game/MotionControl.h"
#include "Game/TaskManager.h"
#include "CRI/crimwsfd.h"
#include "layout_check.h"
#include "rw/rpuvanim.h"
#include "rw/rt2d.h"
#include "rw/rwcore.h"
#include <dolphin/card.h>

using SonicteamUSA::System::Camera::CameraScreenManager;

GameSystem *g_unk805EF9A8;
/* Whether the current GameSystem's UnkSlot1 has returned true (name inferred). */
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
    g_unk805EF9A8 = this;
    l_started = false;
    l_fixedFrameTime = 0.0f;
}

GameSystem::~GameSystem() {
    g_unk805EF9A8 = 0;
    l_started = false;
}

/* Tests files and directories against the disc path list. The copy converts lower-case letters to
 * upper case and backslashes to slashes. A path of 0x80 characters or more leaves no room for the
 * terminator. A first character below 'A' selects the 'A' range. The upper bound 'Z' is unchecked.
 * fn_801E2234 makes this the file manager's m_exists. */
extern "C" inline bool fn_801E2718(const char *path) {
    char name[0x80];
    for (int i = 0; i < 0x80; i++) {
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

/* Stores the current video mode's size, depth, refresh rate and flag bits in g_gameState (see
 * the members' comments); does nothing when there is no current mode. The helper and its name are
 * inferred: fn_801E2234 and fn_801E1EB8 both contain this code, and writing it out in each gives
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
bool fn_801E2234(void) {
    UpdateVideoMode();
    Sonicteam::System::Singleton<UnkObject_80359424,
                                 Sonicteam::System::CreateStatic<UnkObject_80359424> >::Instance();

    int size = 0x70000;

    InitializeTaskSystem(&size);
    UnkHandleTableSingleton_80045A00::Instance();
    TaskManager::Instance();
    RenderLevelManager::Instance();
    Sonicteam::System::Singleton<SaveMessageManager,
                                 Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
        ->CreateDrawTask();
    FileManager::Instance()->Init(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    TGameDefaultParam::Instance()->Reset();
    TGameDefaultParam::Instance()->LoadFile("nukkoro.inf");
    TGameDefaultParam::Instance()->LoadFile("nukkoro2.inf");
    Sonicteam::System::Singleton<
        UnkFileIndex_801E2878, Sonicteam::System::CreateStatic<UnkFileIndex_801E2878> >::Instance();

    FileManager *file_manager = FileManager::Instance();

    file_manager->m_exists = fn_801E2718;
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

    UnkObject_801E59B8::Instance()->ChangeMode(UnkObject_801E59B8::MODE_WAITINIT);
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
    UnkRegistry_8010A458::Instance();
    new TextureUVAnimManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::System));
    UnkRegistry_801DE414Singleton::Instance();
    fn_801DDEF0();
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
bool fn_801E21E4(void) {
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

/* Runs one frame and returns true, or false while the current GameSystem's UnkSlot1 still returns
 * false. Until UnkSlot1 has returned true, a call only tries it again and, on success, updates
 * the tasks. Afterwards each call measures the frame time, updates the tasks and the pause
 * manager and asks UnkSlot2 whether the GameSystem has ended; when it has, the GameSystem is
 * deleted, the tasks are updated three more times and ChangeToNextMode creates the next one.
 *
 * g_unk805EF9A8 is used without a null test, so a live current GameSystem must exist before the
 * first call (fn_801E2234 has ChangeMode create it).
 *
 * Original behaviour: when UnkSlot3 returns false, the function loops forever. */
bool fn_801E1EB8(void) {
    HandleResetButton(!g_gameState.canReset);
    g_gameState.canReset = true;

    if (!l_started) {
        if (!g_unk805EF9A8->UnkSlot1()) {
            return false;
        }

        TaskManager::Instance()->Update(l_frameTime);
        l_started = true;
        return true;
    }

    UpdateVideoMode();
    Sonicteam::System::Singleton<UnkObject_80359424,
                                 Sonicteam::System::CreateStatic<UnkObject_80359424> >::Instance()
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

    if (g_unk805EF9A8->UnkSlot2()) {
        if (!g_unk805EF9A8->UnkSlot3()) {
            for (;;) {
            }
        }

        delete g_unk805EF9A8;
        g_unk805EF9A8 = 0;
        TaskManager::Instance()->Update(l_frameTime);
        TaskManager::Instance()->Update(l_frameTime);
        TaskManager::Instance()->Update(l_frameTime);
        TDestroyManager::DestroyAll();
        UnkObject_801E59B8::Instance()->ChangeToNextMode();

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
void UpdateFrameTime(void) {
    /* Set until the first call has taken the current time as the previous frame's. */
    static bool first = true;
    static u64 last_time;
    u64 now;

    int period =
        static_cast<int>(1000000.0f * (1.0f / static_cast<float>(g_gameState.refreshRate)));
    float min_time = 0.000001f * static_cast<float>(period);
    float max_time = min_time * static_cast<float>(g_gameState.frameTime.maxFrameCount);

    if (first) {
        last_time = RsMicroTimer();
        first = false;
    }

    u64 start = RoundUpToPeriod(last_time, period);
    now = RsMicroTimer();
    u64 elapsed = RoundUpToPeriod(now, period) - start;

    if (g_movieManager != 0) {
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
    } else if (l_frameTime < min_time) {
        l_frameTime = min_time;
    }

    g_gameState.frameTime.Update(elapsed / period, l_frameTime);
    g_gameState.clock.Update(g_tasksPaused);
}
