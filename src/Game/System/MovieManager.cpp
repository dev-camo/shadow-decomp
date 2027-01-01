/* TMovieManager, the task that plays a Sofdec movie, and the functions that set up the library,
 * start, pause, resume and draw a movie (USA (GUPE8P) 0x800361D8-0x80037358; Japan (GUPJ8P) and PAL
 * (GUPP8P) 0x800361D8-0x80037380, where the constructor and destructor also save and restore the
 * frame-wait flag). File name inferred from the class, without its T (see VehicleCar.cpp).
 * Definitions are in reverse address order (-inline deferred). */
#include "Game/System/MovieManager.h"
#include "CRI/crimwsfd.h"
/* Matching workaround: nothing here uses these two headers; they are included for the three axes
 * and the zero templates that the original has at the start of this file's .rodata (USA (GUPE8P)
 * 0x804AB0F8 and 0x804AB11C). The header the original file got them from is not known. Revisit
 * when it is found. */
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Math/ToRwV3d.h"
#include "Game/Advertise/AdvRealStaffRoll.h"
#include "Game/System/Task.h"
#include "Game/System/Memory.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Advertise/PalSel.h"
#include "rw/rwcore.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"
#include <cstdint>

using SonicteamUSA::System::Camera::CameraScreenManager;

/* The player and the parameters it was created with (name inferred; one static instance). */
struct MovieWork {
    /* 0x000 */ MWPLY ply;
    /* 0x004 */ MwsfdInitPrm initParam;
    /* 0x024 */ MwsfdCrePrm createParam;
    /* 0x054 */ MwsfdStat stat;    /* the player state the task saw last, while playing */
    /* 0x058 */ MwsfdFrmObj frame; /* a copy of the last frame, like TMovieManager::m_frame */
    /* 0x0E8 */ void *work;        /* the player's work area, allocated with AllocateMemory */
    /* 0x0EC */ char path[0x20];
    /* 0x10C */ s32 field_0x10C; /* cleared by InitializeMovieSystem, otherwise unused here */
    /* 0x110 */ s32 field_0x110; /* set to 1 by InitializeMovieSystem, otherwise unused here */
    /* The work area for Dolby Digital sound, always null here. The PS2 release (SLUS-21261)
     * allocates it when s_usesDolbyDigital is set and hands it to the player (0x2AF408-0x2AF454).
     * An unstripped PS2 binary of Sonic Heroes has the names of the functions that it calls:
     * mwPlyGetDolbyDigitalWorkSize, mwPlyAttachDolbyDigital and mwPlySetDolbyDigitalCh. */
    /* 0x114 */ void *dolbyDigitalWork;
    /* 0x118 */ u8 field_0x118[0x120 - 0x118];
};
CHECK_SIZEOF(MovieWork, 0x120);

/* What each MovieSize asks of the player (names inferred). The first seven words are copied into
 * the player's creation parameters. */
struct MovieSizeMode {
    /* 0x00 */ Sint32 compoMode;
    /* 0x04 */ Sint32 ftype;
    /* 0x08 */ Sint32 maxBps;
    /* 0x0C */ Sint32 maxWidth;
    /* 0x10 */ Sint32 maxHeight;
    /* 0x14 */ Sint32 nfrmPoolWk;
    /* 0x18 */ Sint32 maxStm;
    /* 0x1C */ Sint32 rasterCount; /* how many textures of TMovieManager::m_rasters are used */
};
CHECK_SIZEOF(MovieSizeMode, 0x20);

static const MovieSizeMode s_sizeModes[MOVIE_SIZE_COUNT] = {
    {MWSFD_COMPO_OPAQ, MWSFD_FTYPE_SFD, 3500000, 640, 480, 2, 2, 1},
    {MWSFD_COMPO_OPAQ, MWSFD_FTYPE_SFD, 3000000, 256, 256, 2, 1, 1},
    {MWSFD_COMPO_OPAQ, MWSFD_FTYPE_SFD, 2000000, 128, 128, 2, 1, 1},
};

static const char *s_name = "TMovieManager";

static MovieWork s_work;
static RwRaster *s_currentRaster; /* the texture with the newest frame, null before the first */
static Task *s_parentTask;
TMovieManager *g_movieManager;
static MovieSize s_sizeMode;
static bool s_initialized;
static int s_refreshMode;
static float s_savedVolume; /* the volume PauseMovie saved, -1.0f if the movie had ended */
/* Set by PlayMovie while the sound mode is surround, but not for the movies of the staff roll. */
static bool s_usesDolbyDigital;

inline TMovieManager::TMovieManager(Task *parent, TMovieManagerCallback callback, void *callbackArg)
    : Task(parent), m_finishAtEnd(true) {
    m_name = s_name;
    g_movieManager = this;
    s_currentRaster = NULL;
    memset(m_rasters, 0, sizeof(m_rasters));
    m_rasterIndex = 0;
    m_callback = callback;
    m_callbackArg = callbackArg;
    memset(&m_frame, 0, sizeof(m_frame));
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    m_savedNoFrameWait = g_gameState.frameTime.noFrameWait;
    g_gameState.frameTime.noFrameWait = true;
#endif
}

bool InitializeMovieSystem(Task *parent, int refreshMode) {
    memset(&s_work, 0, sizeof(s_work));
    s_work.ply = NULL;
    s_work.field_0x110 = 1;
    s_work.field_0x10C = 0;
    s_work.path[0] = '\0';
    MwsfdInitPrm *initParam = &s_work.initParam;
    memset(initParam, 0, sizeof(*initParam));
    switch (refreshMode) {
    case 1:
        initParam->vhz = 50.0f;
        break;
    default:
        initParam->vhz = 59.94f;
        break;
    }
    s_refreshMode = refreshMode;
    initParam->disp_cycle = 1;
    initParam->disp_latency = 1;
    initParam->dec_svr = MWSFD_DEC_SVR_IDLE;
    mwPlyInitSfdFx(initParam);
    s_parentTask = parent;
    g_movieManager = NULL;
    s_work.dolbyDigitalWork = NULL;
    s_initialized = true;
    return true;
}

void FinalizeMovieSystem(void) {
    if (g_movieManager) {
        g_movieManager->Finish();
    }
    mwPlyFinishSfdFx();
    s_initialized = false;
}

bool PlayMovie(const char *path, MovieSize size, TMovieManagerCallback callback,
               void *callbackArg) {
    FileManager *fileManager = FileManager::Instance();
    if (!fileManager->m_exists(path)) {
        return false;
    }
    /* Task::Finish only marks a running movie task, so its destructor runs later, after the new
     * player is in s_work: it then destroys the new player and clears g_movieManager. Callers must
     * not start a movie while one plays (unchecked; AdvRealMovie checks g_movieManager first). */
    if (s_initialized == true) {
        FinalizeMovieSystem();
        if (IsPal50Hz()) {
            InitializeMovieSystem(s_parentTask, 1);
        } else {
            InitializeMovieSystem(s_parentTask, 0);
        }
    }
    if (AdvReal::StaffRoll::StaffRollTask::IsFinished() == 0) {
        s_usesDolbyDigital = false;
    } else if (g_gameState.soundMode.mode == SOUND_MODE_SURROUND) {
        s_usesDolbyDigital = true;
    } else {
        s_usesDolbyDigital = false;
    }

    s_sizeMode = size;
    MwsfdCrePrm *createParam = &s_work.createParam;
    memset(createParam, 0, sizeof(*createParam));
    createParam->compo_mode = s_sizeModes[s_sizeMode].compoMode;
    createParam->ftype = s_sizeModes[s_sizeMode].ftype;
    createParam->max_bps = s_sizeModes[s_sizeMode].maxBps;
    createParam->max_width = s_sizeModes[s_sizeMode].maxWidth;
    createParam->max_height = s_sizeModes[s_sizeMode].maxHeight;
    createParam->nfrm_pool_wk = s_sizeModes[s_sizeMode].nfrmPoolWk;
    createParam->max_stm = s_sizeModes[s_sizeMode].maxStm;
    createParam->wksize = mwPlyCalcWorkCprmSfd(createParam);
    createParam->work = (Sint8 *)AllocateMemory(createParam->wksize, HEAP_EVENT);
    if (!createParam->work) {
        return false;
    }
    s_work.work = createParam->work;

    MWPLY ply = mwPlyCreateSofdec(createParam);
    if (!ply) {
        FreeMemory(s_work.work);
        return false;
    }
    s_work.ply = ply;
    strcpy(s_work.path, path);
    if (!s_usesDolbyDigital) {
        s_work.dolbyDigitalWork = NULL;
    }
    mwPlyStartFname(ply, s_work.path);
    new TMovieManager(s_parentTask, callback, callbackArg);
    return true;
}

TMovieManager::~TMovieManager() {
    if (m_callback) {
        m_callback(m_callbackArg);
    }
    mwPlyDestroy(s_work.ply);
    s_work.ply = NULL;
    FreeMemory(s_work.work);
    for (int i = 0; i < s_sizeModes[s_sizeMode].rasterCount; i++) {
        if (m_rasters[i]) {
            RwRasterDestroy(m_rasters[i]);
        }
    }
    s_currentRaster = NULL;
    if (s_work.dolbyDigitalWork) {
        FreeMemory(s_work.dolbyDigitalWork);
        s_work.dolbyDigitalWork = NULL;
    }
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    g_gameState.frameTime.noFrameWait = m_savedNoFrameWait;
#endif
    g_movieManager = NULL;
}

void TMovieManager::Update(float dt) {
    MwsfdFrmObj frame;
    mwPlyGetCurFrm(s_work.ply, &frame);
    if (frame.bufadr) {
        UploadFrame(&frame);
        s_work.frame = frame;
        mwPlyRelCurFrm(s_work.ply);
        m_frame = frame;
    }
    MwsfdStat stat = mwPlyGetStat(s_work.ply);
    if ((stat == MWSFD_STAT_PLAYEND || stat == MWSFD_STAT_ERROR) && m_finishAtEnd) {
        Finish();
        return;
    }

    s_work.stat = stat;
}

/* The smallest power of two that is at least value, or 0 when value is not positive (name
 * inferred). */
static inline int RoundUpToPowerOfTwo(int value) {
    if (value <= 0) {
        return 0;
    }
    int shift = 0;
    while (value > (1 << shift)) {
        shift++;
    }
    return 1 << shift;
}

/* The first frame creates the texture ring. When RwRasterCreate fails for the first texture,
 * s_currentRaster is null and the stride read below dereferences it (unchecked, as in the
 * original). The frame's width and height must be positive: otherwise the texture size is 0 and the
 * texture coordinates divide by zero. The rasterCount of each size mode is 1, so the modulo below
 * never divides by zero. */
void TMovieManager::UploadFrame(MwsfdFrmObj *frame) {
    if (!s_currentRaster) {
        int textureWidth = RoundUpToPowerOfTwo(frame->width);
        int textureHeight = RoundUpToPowerOfTwo(frame->height);
        for (int i = 0; i != s_sizeModes[s_sizeMode].rasterCount; i++) {
            m_rasters[i] = RwRasterCreate(textureWidth, textureHeight, 32, rwRASTERTYPETEXTURE);
            if (m_rasters[i]) {
                RwUInt8 *pixels =
                    RwRasterLock(m_rasters[i], 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);
                if (pixels) {
                    memset(pixels, 0, m_rasters[i]->stride * m_rasters[i]->height);
                    RwRasterUnlock(m_rasters[i]);
                }
            }
        }
        m_rasterIndex = 0;
        s_currentRaster = m_rasters[m_rasterIndex];

        /* The frame fills the top left of its texture. */
        float u = (float)frame->width / textureWidth;
        float v = (float)frame->height / textureHeight;
        RwV2d texCoords[4] = {{0.0f, 0.0f}, {u, 0.0f}, {0.0f, v}, {u, v}};
        RwRaster *screen =
            CameraScreenManager::Instance()->m_displayFrameBuffer; /* must be set (unchecked) */
        float screenWidth = screen->width;
        float screenHeight = screen->height;
        RwV2d positions[4] = {
            {0.0f, 0.0f}, {screenWidth, 0.0f}, {0.0f, screenHeight}, {screenWidth, screenHeight}};
        float nearZ = RwIm2DGetNearScreenZ();
        float recipZ = 1.0f / nearZ;
        for (u32 i = 0; i < 4; i++) {
            m_vertices[i].x = positions[i].x;
            m_vertices[i].y = positions[i].y;
            m_vertices[i].z = nearZ;
            m_vertices[i].u = texCoords[i].x;
            m_vertices[i].v = texCoords[i].y;
            RwIm2DVertexSetIntRGBA(&m_vertices[i], 255, 255, 255, 255);
            RwIm2DVertexSetRecipCameraZ(&m_vertices[i], recipZ);
        }
        mwPlyFxSetOutBufSize(s_work.ply, s_currentRaster->stride, s_currentRaster->height);
    }
    if (s_currentRaster) {
        m_rasterIndex = (m_rasterIndex + 1) % s_sizeModes[s_sizeMode].rasterCount;
        s_currentRaster = m_rasters[m_rasterIndex];
        RwUInt8 *pixels = RwRasterLock(s_currentRaster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);
        if (pixels) {
            mwPlyFxCnvFrmARGB8888(s_work.ply, frame, pixels);
            RwRasterUnlock(s_currentRaster);
        }
    }
}

bool DrawMovie(int x, int y, float scaleX, float scaleY) {
    if (g_movieManager) {
        RwRaster *const raster = s_currentRaster;
        /* The current camera must be set (unchecked). */
        RwRaster *frameBuffer = RwEngineInstance->curCamera->frameBuffer;
        if (raster) {
            float width = frameBuffer->width;
            float height = frameBuffer->height;
            RwIm2DVertex vertices[4];
            memcpy(vertices, g_movieManager->m_vertices, sizeof(vertices));
            width *= scaleX;
            height *= scaleY;
            vertices[0].x = x;
            vertices[0].y = y;
            vertices[1].x = x + width;
            vertices[1].y = y;
            vertices[2].x = x;
            vertices[2].y = y + height;
            vertices[3].x = x + width;
            vertices[3].y = y + height;
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                             reinterpret_cast<void *>(std::uintptr_t(rwFILTERLINEAR)));
            RwRenderStateSet(rwRENDERSTATECULLMODE,
                             reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
            return true;
        }
    }
    return false;
}

/* The player's output volume runs from -960 (silent) to 0 (full) in steps of 0.1 dB. */
float SetMovieVolume(float volume) {
    MwsfdStat stat = mwPlyGetStat(s_work.ply);
    if (stat != MWSFD_STAT_PLAYEND && stat != MWSFD_STAT_ERROR) {
        Sint32 previous = mwPlyGetOutVol(s_work.ply);
        if (volume == 0.0f) {
            mwPlySetOutVol(s_work.ply, -960);
        } else if (volume == 1.0f) {
            mwPlySetOutVol(s_work.ply, 0);
        } else {
            /* volume is expected in 0.0f to 1.0f; far outside it the conversion overflows
             * (unchecked). */
            mwPlySetOutVol(s_work.ply, (Sint32)(960.0f * volume + -960.0f));
        }
        return (previous + 960) / 960.0f;
    }
    return -1.0f;
}

void PauseMovie(void) {
    if (g_movieManager) {
        MwsfdStat stat = mwPlyGetStat(s_work.ply);
        if (stat != MWSFD_STAT_PLAYEND && stat != MWSFD_STAT_ERROR &&
            mwPlyIsPause(s_work.ply) == FALSE) {
            mwPlyPause(s_work.ply, 1);
            s_savedVolume = SetMovieVolume(0.0f);
        }
    }
}

void ResumeMovie(void) {
    if (g_movieManager) {
        MwsfdStat stat = mwPlyGetStat(s_work.ply);
        if (stat != MWSFD_STAT_PLAYEND && stat != MWSFD_STAT_ERROR &&
            mwPlyIsPause(s_work.ply) != FALSE) {
            mwPlyPause(s_work.ply, 0);
            SetMovieVolume(s_savedVolume);
        }
    }
}

BOOL IsMoviePaused(void) {
    if (g_movieManager) {
        MwsfdStat stat = mwPlyGetStat(s_work.ply);
        if (stat != MWSFD_STAT_PLAYEND && stat != MWSFD_STAT_ERROR &&
            mwPlyIsPause(s_work.ply) != FALSE) {
            return TRUE;
        }
    }
    return FALSE;
}
