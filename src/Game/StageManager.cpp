/* Matching workaround: CharaColliBaseCharInfo.h and TNumEdit.h come first because the original's
 * .rodata starts with the RTTI names of CharaColliBase, CharaColliBaseCharInfo and the TNumEdit
 * classes, which these headers emit (as in BulletCannon and CircusPole). Their RTTI records are
 * unreferenced and the linker drops them, as in the original. The zero bytes in front of those
 * names and behind them (USA (GUPE8P) 0x804C5CD0 and 0x804C5D90) are the templates of ToRwV3d.h,
 * which CharaColliBaseCharInfo.h includes through RangeBase.h, and of EffectLauncher.h. Revisit
 * when the original inline functions or their real callers are recovered.
 *
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/TNumEdit.h"
#include "Game/StageManager.h"
#include "Game/PathCtrl.h"
#include "Game/TBlockManage.h"
#include "Game/Task.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/BulletManagerTask.h"
#include "Game/CharCommandManagerTask.h"
#include "Game/CharaColliManageTask.h"
#include "Game/EffectTask.h"
#include "Game/MissionManagerTask.h"
#include "Game/PlayerPostManager.h"
#include "Game/Render.h"
#include "Game/SetManagerTask.h"
#include "Game/TFogSet.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TStageInitalizeTask.h"
#include "Game/TStageKeyNoInput.h"
#include "Game/TargetManageTask.h"
#include "Game/UnkFollowerManager_80099954.h"
#include "Game/MissionManager.h"
#include "Game/StageStatus.h"
#include "Game/TPauseManager.h"
#include "Game/TBGReadManager.h"
#include "Game/UnkManager_80044254.h"
#include "Game/NowLoading.h"
#include "Game/EventMovieManager.h"
#include "Game/UnkTaskGroup_801D0A78.h"
#include "Game/ActStageController.h"
#include "Game/Gadget.h"
#include "Game/IAudio.h"
#include "Game/EffectLauncher.h"
#include "Game/TGameInfomation.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/CharCommandManager.h"
#include "Game/CharInfoTable.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/AudioManager.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionEffect.h"
#include "Game/EnemyManager.h"
#include "Game/ScoreData.h"
#include "Game/LandManager.h"
#include "Game/fn_8040D608.h"
#include "Game/fn_80411714_resource_groups.h"
/* Matching workaround: nothing in this file uses the next header. The file's .sbss has the first
 * copy of its class's instance pointer (USA (GUPE8P) 0x805EF338), behind that of Vibration::Manager
 * (0x805EF334); the compiler lays them out in the reverse of the order in which the headers bring
 * them. Revisit if a header that brings it is found. */
#include "Game/UnkObject_801E59B8.h"
#include "Game/Vibration.h"
#include "Game/Singleton.h"
#include "Game/UnkManager_80117578.h"
#include "Game/TTextureChangeManager.h"
#include "Game/StageActionManager.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/SaveMessageManager.h"
#include "Game/TMessageDisp.h"
#include "boost/weak_ptr.hpp"
#include "Game/TOneFile.h"
#include "Game/AllocateMemory.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80178678.h"
#include "Game/SetManager.h"
#include "Game/UnkTable_8040E61C.h"
#include "Game/CLIGHT.h"
#include "Game/TaskManager.h"

#include <cstdio>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The stage's archive, the data read from its PATH.PTP and the table over that data
 * (ReleasePathData frees both), and the running stage. The names are inferred. */
static TOneFile *s_stageArchive;
static void *s_pathData;
static StageManager *s_currentStage;
static UnkTable_8040E61C *s_pathTable;

StageManager::StageManager(s32 stageId, bool isEventOnly)
    : StageBase::Base(StageBase::Kind::Stage), m_state(STATE_INITIALIZE), m_loadsPathData(true),
      m_isEventOnly(isEventOnly) {
    TBGReadManager::SetPaused(true);
    m_exitRequested = false;
    g_gameState.currentStage.SetStage(stageId);
    m_isInitialized = false;
    s_currentStage = this;
    UnkManager_80178678::Instance()->field_0x0 = isEventOnly;
    if (g_gameState.sequence.isFlashback || isEventOnly) {
        NowLoading::Show(-1);
    } else {
        NowLoading::Show(g_gameState.currentStage.GetStageId());
    }
    StageActionManager::Instance()->Reset();
    allInitialize();
    Singleton<UnkManager_80044254, CreateStatic<UnkManager_80044254> >::Instance()->SetAlpha(1.0f);
}

StageManager::~StageManager() {
    allFinalize();
    g_gameState.currentStage.Reset();
    s_currentStage = 0;
    AudioManager::Instance()->StopAll();
    NowLoading::Show(-1);
}

void StageManager::allInitialize() {
    m_state = STATE_INITIALIZE;
    TBlockManage::ClearHandles();
}

void StageManager::allFinalize() {
    /* only the two messages in the North American Xbox release */
}

void StageManager::RequestExit() {
    StageActionManager *actionManager = StageActionManager::Instance();
    actionManager->m_endMode = StageBase::EndMode::Exit;
    TPauseManager::Instance()->Disable();
    m_exitRequested = true;
}

void StageManager::RequestFinalize() {
    m_state = STATE_FINALIZE;
}

/* Starts the stage, runs it and ends it. Returns EndMode::Running until the stage has ended, and
 * then the end mode that the action manager holds. */
StageBase::EndMode::Id StageManager::Update() {
    switch (m_state) {
    case STATE_INITIALIZE:
        if (stageInitialize()) {
            m_state = STATE_RUN;
            TPauseManager::Instance()->Enable();
            StageActionManager::Instance()->ChangeEntry(StageAction::Init, false);
        } else {
            m_state = STATE_START_LOADING;
        }
        break;
    case STATE_START_LOADING:
        if (StartLoading()) {
            m_state = STATE_RUN;
            TPauseManager::Instance()->Enable();
            StageActionManager::Instance()->ChangeEntry(StageAction::Init, false);
        }
        break;
    case STATE_RUN:
        UpdateStage();
        break;
    case STATE_FINALIZE:
        stageFinalize();
        return StageActionManager::Instance()->m_endMode;
    }
    return StageBase::EndMode::Running;
}

/* Creates the stage's tasks, sets up its systems, its messages and its fog, runs the stage's own
 * start function and starts to load the stage's data. Returns whether the loading has started. */
bool StageManager::stageInitialize() {
    StageStatus::Instance()->Reset(true);

    Task *setParent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Manager);
    new SetManagerTask(setParent);
    new TStageInitalizeTask(setParent, 1);
    LoadEffectLauncher(EFFECT_LAUNCHER_COMMON);
    LoadEffectLauncher(EFFECT_LAUNCHER_BOSS);
    if (UnkManager_80178678::Instance()->HasPreStageEvent()) {
        g_gameState.currentStage.isStartEventPending = true;
    }
    if (!m_isEventOnly && !g_gameState.sequence.isFlashback &&
        !(UnkObject_800B74B4::Instance()->FindRecord(-1)->field_0x8 & 4)) {
        fn_801D3980(setParent, g_gameState.currentStage.GetStageId());
    }

    Task *commandParent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Command);
    Singleton<CharCommandManager, CreateStatic<CharCommandManager> >::Instance()->fn_801D9E4C();
    new CharCommandManagerTask(commandParent);

    Task *collisionParent = TaskManager::Instance()->GetTaskRoot(TaskRoot::CharaColli);
    new SonicteamUSA::System::CharaColli::CharaColliManageTask(collisionParent);

    Task *effectParent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Particle);
    new Effect::PJS::EffectTask(effectParent, 0x100000);

    if (g_gameState.buildSettings.rom == ROM_E3_TITLE || g_gameState.buildSettings.rom == ROM_TGS) {
        new TStageKeyNoInput(setParent, 60.0f);
    }
    LoadScoreData();
    TaskManager::Instance()->GetTaskRoot(TaskRoot::Landscape);
    LandDispManager::CreateAll();

    float mipmapK = TGameDefaultParam::Instance()
                        ->field_0x10[g_gameState.currentStage.GetStageIndex()]
                        .field_0xA4;
    g_gameState.splitScreen.mipmapK = mipmapK;
    LandManager::Instance()->m_mipmapK = mipmapK;
    fn_801D1E64(LandManager::Instance()->s_worldTable[0].disp);

    Task *stageParent = TaskManager::Instance()->GetTaskRoot(TaskRoot::PostManager);
    fn_801E769C(stageParent);
    Weapon::Bullet::CreateBulletManagerTask(stageParent);
    MissionManager::Instance()->Initialize(stageParent, g_gameState.currentStage.GetStageIndex());
    CreatePlayerPostManager(stageParent);
    TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene);
    m_isInitialized = false;

    AudioManager::Instance()->SetStageSE(g_gameState.currentStage.GetStageIndex(),
                                         g_gameState.currentStage.GetStageId(),
                                         g_gameState.sequence.keepBgm);
    if (m_isEventOnly || g_gameState.sequence.isFlashback) {
        AudioManager::Instance()->SetMute();
    }

    char stageName[32];
    sprintf(stageName, "stg%04d", g_gameState.currentStage.GetStageId());
    m_messageDisp = boost::shared_ptr<TMessageDisp>(new TMessageDisp(stageName, true));
    UnkManager_80109D64::Instance()->Open(boost::weak_ptr<TMessageDisp>(m_messageDisp));
    Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->SetMessageDisp(
        boost::weak_ptr<TMessageDisp>(m_messageDisp));

    SetManager::Instance()->Load(g_gameState.currentStage.GetStageId(),
                                 g_gameState.currentStage.GetStageIndex());
    EnemyManager::Instance()->Initialize();
    UnkTaskGroup_801D0A78::Instance()->fn_801D0940();
    Singleton<UnkFollowerManager_80099954, CreateStatic<UnkFollowerManager_80099954> >::Instance()
        ->InitStage(g_gameState.currentStage.GetStageId());
    UnkObject_801723E0::Instance();
    LoadLights();
    Vibration::Manager::Instance()->Start();
    UnkObject_801723E0::Instance()->Initialize();
    fn_800C03AC();

    const UnkRecord_80176C3C *record =
        UnkObject_800B74B4::Instance()->FindRecord(g_gameState.currentStage.GetStageId());
    if (record != 0 && record->m_initialize != 0) {
        record->m_initialize();
    }
    SetStageCollisionEffect();
    m_fogSet = boost::shared_ptr<TFogSet>(
        new TFogSet(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq), 0));
    /* The body of StartLoading, written out here in the original too: with a call of the function
     * the compiler does not expand it. */
    if (LoadStageData(true)) {
        g_gameState.frameTime.ResetTimeScales();
        g_gameState.clock.ResetStageTime();
        return true;
    }
    return false;
}

/* Starts to load the stage's data in the background and, when that has started, resets the time
 * scales and the stage's clock. Returns whether it has started; Update tries it again in the next
 * frame until it has. */
bool StageManager::StartLoading() {
    if (LoadStageData(true)) {
        g_gameState.frameTime.ResetTimeScales();
        g_gameState.clock.ResetStageTime();
        return true;
    }
    return false;
}

/* Runs the stage's own end function, shuts down the stage's systems, releases its data and its
 * archive and removes the running action. Always returns true. */
bool StageManager::stageFinalize() {
    const UnkRecord_80176C3C *record =
        UnkObject_800B74B4::Instance()->FindRecord(g_gameState.currentStage.GetStageId());

    if (record != 0 && record->m_finish != 0) {
        record->m_finish();
    }
    ResetStageCollisionEffect();
    Singleton<UnkManager_80117578, CreateStatic<UnkManager_80117578> >::Instance()->Close();
    Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
        ->ClearMessageDisp();
    UnkManager_80109D64::Instance()->Close();
    Singleton<TTextureChangeManager, CreateStatic<TTextureChangeManager> >::Instance()
        ->fn_8004FF84();
    fn_800C0388();
    UnkObject_801723E0::Instance()->fn_801743B8();
    AudioManager::Instance()->EndStageSE(g_gameState.sequence.keepBgm);
    UnloadScoreData();
    Singleton<CharCommandManager, CreateStatic<CharCommandManager> >::Instance()->fn_801D9E00();
    LandDispManager::FinishAll();
    TaskManager::Instance()->ResetScene();
    Singleton<CharInfoTable, CreateStatic<CharInfoTable> >::Instance()->ClearFound();
    ReleaseEffectLauncher(EFFECT_LAUNCHER_COMMON);
    ReleaseEffectLauncher(EFFECT_LAUNCHER_BOSS);
    EnemyManager::Instance()->Finalize();
    SetManager::Instance()->Unload();
    CharaColliManagerSingleton::Instance()->Finalize();
    ReleaseStageData();
    ReleaseLights();
    Vibration::Manager::Instance()->Reset();
    MotionResourceReleaseAllInstances();
    m_isInitialized = false;
    if (s_stageArchive != 0) {
        delete s_stageArchive;
        s_stageArchive = 0;
    }
    StageActionManager::Instance()->Clear();
    return true;
}

/* Updates the running action. When an early exit is requested, it also requests StageAction::End as
 * soon as one of the actions below runs. Always returns true. */
bool StageManager::UpdateStage() {
    StageActionManager::Instance()->Update();
    if (m_exitRequested) {
        switch (StageActionManager::Instance()->m_actionId) {
        case StageAction::Play:
        case StageAction::Event:
        case StageAction::Pause:
        case StageAction::Goal:
        case StageAction::TryAgain:
        case StageAction::Show:
        case StageAction::Flashback:
        case StageAction::Result2P:
            StageActionManager::Instance()->ChangeEntry(StageAction::End, false);
            break;
        }
    }
    return true;
}

/* Matching workaround: stands in for a function that the linker removed. The file has the first
 * copy of the keyboard manager's accessor (USA (GUPE8P) 0x80177D1C, between GetStageManager and
 * UpdateStage) and of the object that it creates (0x80580290), but nothing in the file calls the
 * accessor: its callers are in later files. The PS2 release has neither the function nor the
 * accessor there. Revisit if a build that keeps the function turns up. */
Fn8040D608Object *UnkDeadStripped_80177D1C() {
    return fn_80177D1C()->GetEntry(0);
}

StageManager *GetStageManager() {
    return s_currentStage;
}

bool IsStageInitialized() {
    if (s_currentStage != 0) {
        return s_currentStage->m_isInitialized;
    }
    return false;
}

bool IsStageDataLoaded() {
    if (s_currentStage != 0 && s_stageArchive != 0) {
        return s_stageArchive->Exist();
    }
    return false;
}

boost::shared_ptr<TMessageDisp> GetStageMessageDisp() {
    if (s_currentStage != 0) {
        return s_currentStage->m_messageDisp;
    }
    return boost::shared_ptr<TMessageDisp>();
}

boost::shared_ptr<TMessageDisp> LoadStageMessageDisp(const char *name) {
    if (s_currentStage != 0) {
        UnkManager_80109D64::Instance()->Close();
        s_currentStage->m_messageDisp.reset();
        if (name != 0) {
            s_currentStage->m_messageDisp =
                boost::shared_ptr<TMessageDisp>(new TMessageDisp(name, true));
        } else {
            char stageName[32];

            sprintf(stageName, "stg%04d", g_gameState.currentStage.GetStageId());
            s_currentStage->m_messageDisp =
                boost::shared_ptr<TMessageDisp>(new TMessageDisp(stageName, true));
        }
        UnkManager_80109D64::Instance()->Open(
            boost::weak_ptr<TMessageDisp>(s_currentStage->m_messageDisp));
        Sonicteam::System::Singleton<
            SaveMessageManager, Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
            ->SetMessageDisp(boost::weak_ptr<TMessageDisp>(s_currentStage->m_messageDisp));
        return s_currentStage->m_messageDisp;
    }
    //! @bug Without a running stage this still resets and returns the m_messageDisp of the null
    //! pointer.
    s_currentStage->m_messageDisp.reset();
    Sonicteam::System::Singleton<SaveMessageManager,
                                 Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
        ->ClearMessageDisp();
    return s_currentStage->m_messageDisp;
}

void ReleaseStageMessageDisp() {
    StageManager *manager = s_currentStage;

    UnkManager_80109D64::Instance()->Close();
    if (manager->m_messageDisp) {
        manager->m_messageDisp.reset();
    }
}

/* Whether the path is one of those that stage 403 has a second time, mirrored: flag 0x400000 of the
 * path (name inferred from this use). */
static bool IsMirroredPath(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 >> 22) & 1;
}

/* Called when the stage's PATH.PTP has been read: makes the table over the data and gives the paths
 * to the path manager. Stage 403 gets the paths that IsMirroredPath accepts a second time, mirrored
 * in the plane x = 0 (name inferred). */
static void PathDataCallback(int size, void *arg) {
    SonicteamUSA::System::UnkPathPoints_80016AAC **paths;

    s_pathTable = new UnkTable_8040E61C(s_pathData);
    paths = static_cast<SonicteamUSA::System::UnkPathPoints_80016AAC **>(s_pathTable->field_0x14);
    UnkPathManager_8001B494::Instance()->LoadPaths(paths);
    if (g_gameState.currentStage.GetStageId() == 403) {
        Plane mirror(g_zeroVector, Vector3(1.0f, 0.0f, 0.0f));

        UnkPathManager_8001B494::Instance()->LoadTransformedPaths(
            paths, &g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ, 0, mirror, IsMirroredPath, 0);
    }
}

/* Called when the stage's archive has been read; the name is the text that it prints first ("stage
 * data callback"). Loads the paths (PATH.PTP) in the background when m_loadsPathData is set,
 * creates the block manager from each .BDT entry and registers each .ADB entry (texture changes)
 * with TTextureChangeManager. */
static void StageDataCallback(void *manager) {
    OneFileHeader *header;

    printf("ステージデータコールバック\n");
    header = s_stageArchive->GetHeader();
    for (int index = 2; index < header->entryCount + 2; index++) {
        /* Matching workaround: a pointer to the entries for the next line alone. The original adds
         * the offset of entries last (USA (GUPE8P) 0x801775F4), as for an index into a pointer.
         * For &header->entries[index] and header->entries + index the compiler adds it to the
         * index's offset first, as in TOneFile::GetEntry (0x8004CA8C), and 2 of 115 words differ;
         * with the pointer set in front of the loop 43 differ. Revisit if a plain form gives this
         * order. */
        OneFileEntry *entries = header->entries;
        OneFileEntry *entry = &entries[index];

        if (strcmp(entry->name, "PATH.PTP") == 0) {
            if (static_cast<StageManager *>(manager)->m_loadsPathData) {
                printf("パスPATH.PTPの読み込み\n");
                s_pathData = AllocateMemory(entry->size, HEAP_ETC);
                if (s_pathData != 0) {
                    s_stageArchive->OpenData(index, s_pathData, PathDataCallback, 0);
                }
                printf("パスPATH.PTPの読み込み完了\n");
            }
        } else if (strstr(entry->name, "BDT") != 0) {
            printf("ブロックデータ%sの読み込み\n", entry->name);
            BlockFile *data =
                static_cast<BlockFile *>(s_stageArchive->OneFileLoadData(index, 0, 0));
            TBlockManage *blockManager = new TBlockManage(
                TaskManager::Instance()->GetTaskRoot(TaskRoot::Landscape), 0, 0, 0);
            blockManager->SetBlockFile(data);
            printf("ブロックデータ%sの読み込み完了\n", entry->name);
        } else if (strstr(entry->name, "ADB") != 0) {
            printf("テクスチャデータチェンジデータ%sの読み込み\n", entry->name);
            void *data = s_stageArchive->OneFileLoadData(index, 0, 0);
            TTextureChangeManagerSingleton::Instance()->EntryAdsFile(data);
            printf("テクスチャデータチェンジデータ%sの読み込み完了\n", entry->name);
        }
    }
}

/* Opens the stage's archive, stgNNNN/stgNNNN_dat.one. With background set the read is queued and
 * StageDataCallback runs when it has finished; the result is whether it was queued. Otherwise the
 * archive is read at once, StageDataCallback runs and the result is true. It is false when the
 * archive object cannot be allocated. */
bool StageManager::LoadStageData(bool background) {
    char path[24];

    s_pathData = 0;
    s_pathTable = 0;
    s_stageArchive = 0;
    sprintf(path, "stg%04d/stg%04d_dat.one", g_gameState.currentStage.GetStageId(),
            g_gameState.currentStage.GetStageId());
    s_stageArchive = new TOneFile(0, 0);
    if (s_stageArchive == 0) {
        return false;
    }
    if (background) {
        printf("%s を裏読み開始\n", path);
        return s_stageArchive->LoadOneFileAsync(path, StageDataCallback, this, 0, 0);
    }
    printf("%s を完了読み開始\n", path);
    s_stageArchive->LoadOneFile(path);
    StageDataCallback(this);
    return true;
}

void StageManager::ReleaseStageData() {
    ReleasePathData();
}

/* Removes the stage's paths from the path manager and frees their data. */
void StageManager::ReleasePathData() {
    UnkPathManager_8001B494::Instance()->Clear();
    if (s_pathTable != 0) {
        delete s_pathTable;
        s_pathTable = 0;
    }
    if (s_pathData != 0) {
        FreeMemory(s_pathData);
        s_pathData = 0;
    }
}

void StageManager::LoadLights() {
    CLIGHT::Instance()->m_appliedNum = -1;
    CLIGHT::Instance()->InitRegTable();
    CLIGHT::Instance()->LoadStageLights(g_gameState.currentStage.GetStageId());
    CLIGHT::Instance()->CreateRegularLight();
}

void StageManager::ReleaseLights() {
    CLIGHT::Instance()->DestroyAllLight();
}
