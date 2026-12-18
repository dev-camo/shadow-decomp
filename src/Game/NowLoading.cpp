/* NowLoading and CNowLoadingThread (class names from RTTI; file name inferred from them). */
#include "Game/NowLoading.h"
#include "Game/CameraRender.h"
#include "Game/Singleton.h"
#include "Game/StageTitleTask.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_802BE4C0.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/gcn.h"
#include "rw/rwcore.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

static NowLoading *s_instance;
/* The colour that CNowLoadingThread clears the raster with (name inferred). */
static RwRGBA s_clearColour = {0, 0, 0, 0};

void fn_802BEBE0(int stage) {
    if (lbl_8057D6A0.field_0xA8.field_0x9 || lbl_8057D6A0.field_0xA8.field_0xA) {
        stage = -1;
    }
    if (s_instance == NULL) {
        return;
    }
    s_instance->m_stage = stage;
    if (s_instance->m_thread == NULL) {
        s_instance->m_requests |= NowLoading::REQUEST_SHOW;
        s_instance->m_flags &= ~4;
    } else if (s_instance->m_requests & NowLoading::REQUEST_HIDE) {
        s_instance->m_requests &= ~NowLoading::REQUEST_HIDE;
    }
}

void fn_802BEB90(void) {
    NowLoading *nowLoading = s_instance;
    if (nowLoading == NULL) {
        return;
    }
    if (nowLoading->m_thread != NULL) {
        nowLoading->m_requests |= NowLoading::REQUEST_HIDE;
    } else if (nowLoading->m_requests & NowLoading::REQUEST_SHOW) {
        nowLoading->m_requests &= ~NowLoading::REQUEST_SHOW;
        s_instance->m_flags |= 4;
    }
}

int fn_802BEB68(void) {
    if (s_instance != NULL && s_instance->m_thread != NULL) {
        return 1;
    }
    return 0;
}

NowLoading::NowLoading(Task *parent) : Task(parent), m_thread(NULL), m_requests(0) {
    m_name = "NowLoadingTask";
    SetUpdateWhilePaused();
    s_instance = this;
    m_flags |= 4;
}

NowLoading::~NowLoading() {
    if (m_thread != NULL) {
        m_thread->fn_802BEA60();
        m_thread = NULL;
    }
    s_instance = NULL;
    m_requests &= ~REQUEST_HIDE;
}

void CNowLoadingThread::fn_802BEA60() {
    Finish();
}

void NowLoading::Update(float dt) {
    if (m_requests & REQUEST_HIDE) {
        if (m_thread != NULL) {
            m_thread->fn_802BEA60();
            m_thread = NULL;
        }
        m_requests &= ~REQUEST_HIDE;
        fn_801EB304(fn_8001C4F8(), 5)->m_flags &= ~4;
        lbl_805EF948 = 0;
        lbl_8057D6A0.field_0xC.field_0x8 = 0;
        fn_801D51EC(UnkSoundManagerSingleton_80053164::Instance());
        m_flags |= 4;
    } else if (m_requests & REQUEST_SHOW) {
        RwRaster *raster = fn_8000DCC0()->field_0x10;
        m_requests &= ~REQUEST_SHOW;
        m_shownStage = m_stage;
        fn_802E582C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance());
        fn_801EB304(fn_8001C4F8(), 5)->m_flags |= 4;
        lbl_805EF948 = 1;
        lbl_8057D6A0.field_0xC.field_0x8 = 1;
        if (!lbl_8057D6A0.field_0xCC.field_0x58) {
            fn_801D520C(UnkSoundManagerSingleton_80053164::Instance());
            fn_801D515C(UnkSoundManagerSingleton_80053164::Instance());
        }
        m_thread = new CNowLoadingThread(raster, m_stage);
    } else if (m_stage != m_shownStage && m_stage >= 0) {
        if (m_thread != NULL) {
            if (m_shownStage >= 0) {
                Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance()
                    ->Reset();
            }
            if (m_stage >= 0) {
                /* Matching workaround: the stage title singleton is held in a local, so that
                 * m_stage is read again after the Instance() call as in the original (USA
                 * (GUPE8P) 0x802BEA2C); passed in the same expression, the compiler reuses the
                 * value it compared. Revisit if the original accessor is identified. */
                UnkObject_80208D4C *title =
                    Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance();
                title->Load(m_stage);
            }
            m_thread->m_stage = m_stage;
        }
        m_shownStage = m_stage;
    }
}

CNowLoadingThread::CNowLoadingThread(RwRaster *raster, int stage)
    : Task(fn_801EB304(fn_8001C4F8(), 0)), m_stage(stage), field_0x34(0) {
    m_name = "NowLoadingThread";
    SetUpdateWhilePaused();
    m_camera = fn_80485A58();
    fn_8048D7C0(m_camera, fn_80486D00());
    m_camera->frameBuffer = raster;
    m_lastDrawTime = fn_80051328();
    if (stage >= 0) {
        Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance()->Load(m_stage);
    }
    field_0x30 = 1;
}

CNowLoadingThread::~CNowLoadingThread() {
    if (s_instance != NULL) {
        s_instance->m_thread = NULL;
    }
    if (m_stage >= 0) {
        if (field_0x34 == 0) {
            Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance()->Start();
        } else {
            Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance()->Reset();
        }
    }
    if (m_camera != NULL) {
        RwFrame *frame = static_cast<RwFrame *>(m_camera->object.parent);
        if (frame != NULL) {
            fn_8048D7C0(m_camera, NULL);
            fn_80486E2C(frame);
        }
        m_camera->frameBuffer = NULL;
        fn_804859F8(m_camera);
        m_camera = NULL;
    }
}

bool CNowLoadingThread::fn_802BE528() {
    u64 now = fn_80051328();
    /* 16683 microseconds: one frame at 59.94 Hz. */
    if (now - m_lastDrawTime >= 16683) {
        fn_804857BC(m_camera, &s_clearColour, rwCAMERACLEARIMAGE);
        if (fn_804854DC(m_camera) != NULL) {
            void *vertexAlpha;
            void *zTest;
            void *zWrite;
            void *cullMode;
            RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
            RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
            RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
            RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            if (m_stage < 0) {
                Singleton<UnkObject_802BE4C0, CreateStatic<UnkObject_802BE4C0> >::Instance()
                    ->fn_802BE374();
            } else {
                Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance()
                    ->Update();
            }
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, vertexAlpha);
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, zTest);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, zWrite);
            RwRenderStateSet(rwRENDERSTATECULLMODE, cullMode);
            fn_804854B4(m_camera);
            fn_80485808(m_camera, NULL, 0);
            m_lastDrawTime = now;
        }
    }
    return true;
}

void CNowLoadingThread::Update(float dt) {
    fn_802BE528();
}
