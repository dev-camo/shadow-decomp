/* NowLoading and CNowLoadingThread (class names from RTTI; file name inferred from them). */
#include "Game/NowLoading.h"
#include "Game/CameraRender.h"
#include "Game/Singleton.h"
#include "Game/StageTitleTask.h"
#include "Game/GameState.h"
#include "Game/SaveMessageManager.h"
#include "Game/LoadingCsdProject.h"
#include "Game/CameraScreenManager.h"
#include "Game/AudioManager.h"
#include "Game/gcn.h"
#include "Game/TaskManager.h"
#include "rw/rwcore.h"
#include <cstdint>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using SonicteamUSA::System::Camera::CameraScreenManager;

static NowLoading *s_instance;
/* The colour that CNowLoadingThread clears the raster with (name inferred). */
static RwRGBA s_clearColour = {0, 0, 0, 0};

void NowLoading::Show(int stageNumber) {
    if (g_gameState.currentStage.isBoss || g_gameState.currentStage.isTwoPlayer) {
        stageNumber = -1;
    }
    if (s_instance == NULL) {
        return;
    }
    s_instance->m_stageNumber = stageNumber;
    if (s_instance->m_thread == NULL) {
        s_instance->m_requests |= NowLoading::REQUEST_SHOW;
        s_instance->m_flags &= ~FLAG_SUSPENDED;
    } else if (s_instance->m_requests & NowLoading::REQUEST_HIDE) {
        s_instance->m_requests &= ~NowLoading::REQUEST_HIDE;
    }
}

void NowLoading::Hide() {
    NowLoading *nowLoading = s_instance;
    if (nowLoading == NULL) {
        return;
    }
    if (nowLoading->m_thread != NULL) {
        nowLoading->m_requests |= NowLoading::REQUEST_HIDE;
    } else if (nowLoading->m_requests & NowLoading::REQUEST_SHOW) {
        nowLoading->m_requests &= ~NowLoading::REQUEST_SHOW;
        s_instance->m_flags |= FLAG_SUSPENDED;
    }
}

int NowLoading::IsShown() {
    if (s_instance != NULL && s_instance->m_thread != NULL) {
        return 1;
    }
    return 0;
}

NowLoading::NowLoading(Task *parent) : Task(parent), m_thread(NULL), m_requests(0) {
    m_name = "NowLoadingTask";
    SetUpdateWhilePaused();
    s_instance = this;
    m_flags |= FLAG_SUSPENDED;
}

NowLoading::~NowLoading() {
    if (m_thread != NULL) {
        m_thread->Stop();
        m_thread = NULL;
    }
    s_instance = NULL;
    m_requests &= ~REQUEST_HIDE;
}

void CNowLoadingThread::Stop() {
    Finish();
}

void NowLoading::Update(float dt) {
    if (m_requests & REQUEST_HIDE) {
        if (m_thread != NULL) {
            m_thread->Stop();
            m_thread = NULL;
        }
        m_requests &= ~REQUEST_HIDE;
        TaskManager::Instance()->GetTaskRoot(TaskRoot::Render)->m_flags &= ~FLAG_SUSPENDED;
        g_yieldOnFrameUpdate = false;
        g_gameState.frameTime.noFrameWait = false;
        AudioManager::Instance()->ReleaseADX();
        m_flags |= FLAG_SUSPENDED;
    } else if (m_requests & REQUEST_SHOW) {
        RwRaster *raster = CameraScreenManager::Instance()->m_displayFrameBuffer;
        m_requests &= ~REQUEST_SHOW;
        m_shownStageNumber = m_stageNumber;
        Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
            ->HideImmediate();
        TaskManager::Instance()->GetTaskRoot(TaskRoot::Render)->m_flags |= FLAG_SUSPENDED;
        g_yieldOnFrameUpdate = true;
        g_gameState.frameTime.noFrameWait = true;
        if (!g_gameState.sequence.keepBgm) {
            AudioManager::Instance()->PauseADX();
            AudioManager::Instance()->StopAllSerif();
        }
        m_thread = new CNowLoadingThread(raster, m_stageNumber);
    } else if (m_stageNumber != m_shownStageNumber && m_stageNumber >= 0) {
        if (m_thread != NULL) {
            if (m_shownStageNumber >= 0) {
                StageTitleManager::Instance()->Destroy();
            }
            if (m_stageNumber >= 0) {
                StageTitleManager::Instance()->Open(m_stageNumber);
            }
            m_thread->m_stageNumber = m_stageNumber;
        }
        m_shownStageNumber = m_stageNumber;
    }
}

CNowLoadingThread::CNowLoadingThread(RwRaster *raster, int stageNumber)
    : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::System)), m_stageNumber(stageNumber),
      m_destroyTitle(0) {
    m_name = "NowLoadingThread";
    SetUpdateWhilePaused();
    m_camera = RwCameraCreate();
    _rwObjectHasFrameSetFrame(m_camera, RwFrameCreate());
    m_camera->frameBuffer = raster;
    m_lastDrawTime = psMicroTimer();
    if (stageNumber >= 0) {
        StageTitleManager::Instance()->Open(m_stageNumber);
    }
    field_0x30 = 1;
}

CNowLoadingThread::~CNowLoadingThread() {
    if (s_instance != NULL) {
        s_instance->m_thread = NULL;
    }
    if (m_stageNumber >= 0) {
        if (m_destroyTitle == 0) {
            StageTitleManager::Instance()->Close();
        } else {
            StageTitleManager::Instance()->Destroy();
        }
    }
    if (m_camera != NULL) {
        RwFrame *frame = RwCameraGetFrame(m_camera);
        if (frame != NULL) {
            _rwObjectHasFrameSetFrame(m_camera, NULL);
            RwFrameDestroy(frame);
        }
        m_camera->frameBuffer = NULL;
        RwCameraDestroy(m_camera);
        m_camera = NULL;
    }
}

bool CNowLoadingThread::Draw() {
    u64 now = psMicroTimer();
    /* 16683 microseconds: one frame at 59.94 Hz. */
    if (now - m_lastDrawTime >= 16683) {
        RwCameraClear(m_camera, &s_clearColour, rwCAMERACLEARIMAGE);
        if (RwCameraBeginUpdate(m_camera) != NULL) {
            void *vertexAlpha;
            void *zTest;
            void *zWrite;
            void *cullMode;
            RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
            RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
            RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
            RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATECULLMODE,
                             reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            if (m_stageNumber < 0) {
                Singleton<LoadingCsdProject, CreateStatic<LoadingCsdProject> >::Instance()
                    ->UpdateAndDraw();
            } else {
                StageTitleManager::Instance()->Update();
            }
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, vertexAlpha);
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, zTest);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, zWrite);
            RwRenderStateSet(rwRENDERSTATECULLMODE, cullMode);
            RwCameraEndUpdate(m_camera);
            RwCameraShowRaster(m_camera, NULL, 0);
            m_lastDrawTime = now;
        }
    }
    return true;
}

void CNowLoadingThread::Update(float dt) {
    Draw();
}
