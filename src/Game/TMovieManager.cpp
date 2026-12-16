/* TMovieManager, the task that plays a Sofdec movie, and the functions that set up the library,
 * start, pause, resume and draw a movie (USA (GUPE8P) 0x800361D8-0x80037358; Japan (GUPJ8P) and
 * PAL (GUPP8P) 0x800361D8-0x80037380, where the constructor and destructor also save and restore
 * the frame-wait flag). Definitions are in reverse address order (-inline deferred). */
#include "Game/TMovieManager.h"
#include "CRI/mwsfd.h"
/* Matching workaround: nothing here uses this header; it is included for its three axes, which
 * the original has at the start of this file's .rodata (USA (GUPE8P) 0x804AB0F8). The header the
 * original file got them from is not known. Revisit when it is found. */
#include "Game/FrameRotationAxes.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/Task.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_80305BE8.h"
#include "rw/rwcore.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* The player and the parameters it was created with (placeholder name; one static instance). */
struct UnkMovieWork_80571188 {
    /* 0x000 */ MWPLY ply;
    /* 0x004 */ MWSFD_INIT_PRM initParam;
    /* 0x024 */ MWSFD_CRPRM createParam;
    /* 0x054 */ Sint32 stat;   /* the player state the task saw last, while playing */
    /* 0x058 */ MWS_FRM frame; /* a copy of the last frame, like TMovieManager::m_frame */
    /* 0x0E8 */ void *work;    /* the player's work area, allocated with fn_80049B90 */
    /* 0x0EC */ char path[0x20];
    /* 0x10C */ s32 field_0x10C;   /* cleared by fn_8003727C, otherwise unused here */
    /* 0x110 */ s32 field_0x110;   /* set to 1 by fn_8003727C, otherwise unused here */
    /* 0x114 */ void *field_0x114; /* released with fn_80049B34 by the task's destructor */
    /* 0x118 */ u8 field_0x118[0x120 - 0x118];
};
CHECK_SIZEOF(UnkMovieWork_80571188, 0x120);

/* What each size mode asks of the player (placeholder name; member names inferred). The first
 * seven words are copied into the player's creation parameters. */
struct UnkMovieSizeMode_804AB138 {
    /* 0x00 */ Sint32 compo;
    /* 0x04 */ Sint32 ftype;
    /* 0x08 */ Sint32 maxBps;
    /* 0x0C */ Sint32 maxWidth;
    /* 0x10 */ Sint32 maxHeight;
    /* 0x14 */ Sint32 nfrmPoolWk;
    /* 0x18 */ Sint32 nsec;
    /* 0x1C */ Sint32 rasterCount; /* how many textures of TMovieManager::m_rasters are used */
};
CHECK_SIZEOF(UnkMovieSizeMode_804AB138, 0x20);

static const UnkMovieSizeMode_804AB138 s_sizeModes[3] = {
    {0x11, MWSFD_FTYPE_SFD, 3500000, 640, 480, 2, 2, 1},
    {0x11, MWSFD_FTYPE_SFD, 3000000, 256, 256, 2, 1, 1},
    {0x11, MWSFD_FTYPE_SFD, 2000000, 128, 128, 2, 1, 1},
};

static const char *s_name = "TMovieManager";

static RwRaster *s_currentRaster; /* the texture with the newest frame, null before the first */
static Task *s_parentTask;
TMovieManager *lbl_805EE0B0;
static int s_sizeMode;
static bool s_initialized;
static int s_refreshMode;
static float s_savedVolume; /* the volume fn_8003636C saved, -1.0f if the movie had ended */
static bool lbl_805EE0C4;   /* fn_80036E78 clears field_0x114 of the work when this is false */
static UnkMovieWork_80571188 s_work;

inline TMovieManager::TMovieManager(Task *parent, TMovieManagerCallback callback, void *callbackArg)
    : Task(parent), m_finishAtEnd(true) {
    m_name = s_name;
    lbl_805EE0B0 = this;
    s_currentRaster = NULL;
    memset(m_rasters, 0, sizeof(m_rasters));
    m_rasterIndex = 0;
    m_callback = callback;
    m_callbackArg = callbackArg;
    memset(&m_frame, 0, sizeof(m_frame));
#if !defined(VERSION_GUPE8P)
    m_savedNoFrameWait = lbl_8057D6A0.field_0xC.field_0x8;
    lbl_8057D6A0.field_0xC.field_0x8 = 1;
#endif
}

bool fn_8003727C(Task *parent, int refreshMode) {
    memset(&s_work, 0, sizeof(s_work));
    s_work.ply = NULL;
    s_work.field_0x110 = 1;
    s_work.field_0x10C = 0;
    s_work.path[0] = '\0';
    MWSFD_INIT_PRM *initParam = &s_work.initParam;
    memset(initParam, 0, sizeof(*initParam));
    switch (refreshMode) {
    case 1:
        initParam->vfreq = 50.0f;
        break;
    default:
        initParam->vfreq = 59.94f;
        break;
    }
    s_refreshMode = refreshMode;
    initParam->x04 = 1;
    initParam->nfrm_pool = 1;
    initParam->x0c = 0;
    mwPlyInitSfdFx(initParam);
    s_parentTask = parent;
    lbl_805EE0B0 = NULL;
    s_work.field_0x114 = NULL;
    s_initialized = true;
    return true;
}

void fn_8003723C(void) {
    if (lbl_805EE0B0 != NULL) {
        lbl_805EE0B0->Finish();
    }
    mwPlyFinishSfdFx();
    s_initialized = false;
}

/* The object is made by CreateStatic<UnkFileManager_800371D8>::Create (Game/Singleton.h). Its
 * guard and object are this file's last .sbss objects (USA 0x805EE0C5 and 0x805EE0C8), and the
 * inline call keeps this function a call in fn_80036E78, as in the original: a plain
 * function-local static here would be expanded there under -inline auto. The accessor itself has
 * Singleton<T, CreateStatic<T> >::Instance's code, but its cached pointer is in an earlier file's
 * .sbss, where that template's static member would be emitted only if the earlier file used it
 * too; it stays a plain function until that file is recovered. */
UnkFileManager_800371D8 *fn_800371D8(void) {
    if (lbl_805EDFC4 == NULL) {
        lbl_805EDFC4 = Sonicteam::System::CreateStatic<UnkFileManager_800371D8>::Create();
    }
    return lbl_805EDFC4;
}

bool fn_80036E78(const char *path, int sizeMode, TMovieManagerCallback callback,
                 void *callbackArg) {
    UnkFileManager_800371D8 *fileManager = fn_800371D8();
    if (!fileManager->m_exists(path)) {
        return false;
    }
    /* Task::Finish only marks a running movie task, so its destructor runs later, after the new
     * player is in s_work: it then destroys the new player and clears lbl_805EE0B0. Callers must
     * not start a movie while one plays (unchecked; AdvRealMovie checks lbl_805EE0B0 first). */
    if (s_initialized == true) {
        fn_8003723C();
        if (fn_80305BE8()) {
            fn_8003727C(s_parentTask, 1);
        } else {
            fn_8003727C(s_parentTask, 0);
        }
    }
    if (fn_80342388() == 0) {
        lbl_805EE0C4 = false;
    } else if (lbl_8057D6A0.field_0x78.mode == 2) {
        lbl_805EE0C4 = true;
    } else {
        lbl_805EE0C4 = false;
    }

    s_sizeMode = sizeMode;
    MWSFD_CRPRM *createParam = &s_work.createParam;
    memset(createParam, 0, sizeof(*createParam));
    createParam->compo = s_sizeModes[s_sizeMode].compo;
    createParam->mode = s_sizeModes[s_sizeMode].ftype;
    createParam->max_bps = s_sizeModes[s_sizeMode].maxBps;
    createParam->max_width = s_sizeModes[s_sizeMode].maxWidth;
    createParam->max_height = s_sizeModes[s_sizeMode].maxHeight;
    createParam->nfrm_pool_wk = s_sizeModes[s_sizeMode].nfrmPoolWk;
    createParam->nsec = s_sizeModes[s_sizeMode].nsec;
    createParam->wksize = mwPlyCalcWorkCprmSfd(createParam);
    createParam->work = fn_80049B90(createParam->wksize, 1);
    if (createParam->work == NULL) {
        return false;
    }
    s_work.work = createParam->work;

    MWPLY ply = mwPlyCreateSofdec(createParam);
    if (ply == NULL) {
        fn_80049B34(s_work.work);
        return false;
    }
    s_work.ply = ply;
    strcpy(s_work.path, path);
    if (!lbl_805EE0C4) {
        s_work.field_0x114 = NULL;
    }
    mwPlyStartFname(ply, s_work.path);
    new TMovieManager(s_parentTask, callback, callbackArg);
    return true;
}

TMovieManager::~TMovieManager() {
    if (m_callback != NULL) {
        m_callback(m_callbackArg);
    }
    mwSfdDestroy(s_work.ply);
    s_work.ply = NULL;
    fn_80049B34(s_work.work);
    for (int i = 0; i < s_sizeModes[s_sizeMode].rasterCount; i++) {
        if (m_rasters[i] != NULL) {
            fn_80489BDC(m_rasters[i]);
        }
    }
    s_currentRaster = NULL;
    if (s_work.field_0x114 != NULL) {
        fn_80049B34(s_work.field_0x114);
        s_work.field_0x114 = NULL;
    }
#if !defined(VERSION_GUPE8P)
    lbl_8057D6A0.field_0xC.field_0x8 = m_savedNoFrameWait;
#endif
    lbl_805EE0B0 = NULL;
}

void TMovieManager::Update(float dt) {
    MWS_FRM frame;
    mwPlyGetCurFrm(s_work.ply, &frame);
    if (frame.bufadr != NULL) {
        UploadFrame(&frame);
        s_work.frame = frame;
        mwPlyRelCurFrm(s_work.ply);
        m_frame = frame;
    }
    Sint32 stat = mwPlyGetStat(s_work.ply);
    if ((stat == MWSFD_STAT_PLAYEND || stat == MWSFD_STAT_ERROR) && m_finishAtEnd) {
        Finish();
    } else {
        s_work.stat = stat;
    }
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

/* The first frame creates the texture ring. When fn_80489E74 fails for the first texture,
 * s_currentRaster is null and the stride read below dereferences it (unchecked, as in the
 * original). The frame's width and height must be positive: otherwise the texture size is 0 and the
 * texture coordinates divide by zero. The rasterCount of each size mode is 1, so the modulo below
 * never divides by zero. */
void TMovieManager::UploadFrame(MWS_FRM *frame) {
    if (s_currentRaster == NULL) {
        int textureWidth = RoundUpToPowerOfTwo(frame->width);
        int textureHeight = RoundUpToPowerOfTwo(frame->height);
        for (int i = 0; i != s_sizeModes[s_sizeMode].rasterCount; i++) {
            m_rasters[i] = fn_80489E74(textureWidth, textureHeight, 32, rwRASTERTYPETEXTURE);
            if (m_rasters[i] != NULL) {
                RwUInt8 *pixels = fn_80489F70(m_rasters[i], 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);
                if (pixels != NULL) {
                    memset(pixels, 0, m_rasters[i]->stride * m_rasters[i]->height);
                    fn_80489B40(m_rasters[i]);
                }
            }
        }
        m_rasterIndex = 0;
        s_currentRaster = m_rasters[m_rasterIndex];

        /* The frame fills the top left of its texture. */
        float u = (float)frame->width / textureWidth;
        float v = (float)frame->height / textureHeight;
        RwV2d texCoords[4] = {{0.0f, 0.0f}, {u, 0.0f}, {0.0f, v}, {u, v}};
        RwRaster *screen = fn_8000DCC0()->field_0x10; /* must be set (unchecked) */
        float screenWidth = screen->width;
        float screenHeight = screen->height;
        RwV2d positions[4] = {
            {0.0f, 0.0f}, {screenWidth, 0.0f}, {0.0f, screenHeight}, {screenWidth, screenHeight}};
        float nearZ = RwIm2DGetNearScreenZ();
        for (int i = 0; i < 4; i++) {
            m_vertices[i].x = positions[i].x;
            m_vertices[i].y = positions[i].y;
            m_vertices[i].z = nearZ;
            m_vertices[i].u = texCoords[i].x;
            m_vertices[i].v = texCoords[i].y;
            m_vertices[i].emissiveColor.red = 255;
            m_vertices[i].emissiveColor.green = 255;
            m_vertices[i].emissiveColor.blue = 255;
            m_vertices[i].emissiveColor.alpha = 255;
        }
        MWSFSFX_SetOutBufSize(s_work.ply, s_currentRaster->stride, s_currentRaster->height);
    }
    if (s_currentRaster != NULL) {
        m_rasterIndex = (m_rasterIndex + 1) % s_sizeModes[s_sizeMode].rasterCount;
        s_currentRaster = m_rasters[m_rasterIndex];
        RwUInt8 *pixels = fn_80489F70(s_currentRaster, 0, rwRASTERLOCKWRITE | rwRASTERLOCKRAW);
        if (pixels != NULL) {
            fn_80408680(s_work.ply, frame, pixels);
            fn_80489B40(s_currentRaster);
        }
    }
}

bool fn_80036570(int x, int y, float scaleX, float scaleY) {
    if (lbl_805EE0B0 != NULL) {
        RwRaster *const raster = s_currentRaster;
        /* The current camera must be set (unchecked). */
        RwRaster *frameBuffer = lbl_805F15B4->curCamera->frameBuffer;
        if (raster != NULL) {
            float width = frameBuffer->width;
            float height = frameBuffer->height;
            RwIm2DVertex vertices[4];
            memcpy(vertices, lbl_805EE0B0->m_vertices, sizeof(vertices));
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
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)FALSE);
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERLINEAR);
            RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
            return true;
        }
    }
    return false;
}

/* The player's output volume runs from -960 (silent) to 0 (full) in steps of 0.1 dB. */
float fn_80036464(float volume) {
    Sint32 stat = mwPlyGetStat(s_work.ply);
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

void fn_8003636C(void) {
    if (lbl_805EE0B0 != NULL) {
        Sint32 stat = mwPlyGetStat(s_work.ply);
        if (stat != MWSFD_STAT_PLAYEND && stat != MWSFD_STAT_ERROR &&
            mwPlySfdGetPaStat(s_work.ply) == 0) {
            mwPlyPause(s_work.ply, 1);
            s_savedVolume = fn_80036464(0.0f);
        }
    }
}

void fn_80036244(void) {
    if (lbl_805EE0B0 != NULL) {
        Sint32 stat = mwPlyGetStat(s_work.ply);
        if (stat != MWSFD_STAT_PLAYEND && stat != MWSFD_STAT_ERROR &&
            mwPlySfdGetPaStat(s_work.ply) != 0) {
            mwPlyPause(s_work.ply, 0);
            fn_80036464(s_savedVolume);
        }
    }
}

BOOL fn_800361D8(void) {
    if (lbl_805EE0B0 != NULL) {
        Sint32 stat = mwPlyGetStat(s_work.ply);
        if (stat != MWSFD_STAT_PLAYEND && stat != MWSFD_STAT_ERROR &&
            mwPlySfdGetPaStat(s_work.ply) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}
