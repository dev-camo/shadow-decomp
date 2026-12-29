#include "Game/PalSel.h"

/* Whether the PAL (GUPP8P) selection screen ended with 50 Hz (name inferred): Execute stores Run's
 * result, or 50 Hz when the screen cannot be allocated. Only PAL writes it. */
static int s_is50Hz;

int IsPal50Hz(void) {
    return s_is50Hz;
}

#if defined(VERSION_GUPP8P)
#include "Game/DrawUtility.h"
#include "Game/RsFramework.h"
#include "Game/DiscError.h"
#include "Game/PadManager.h"
#include "rw/rtfsyst.h"
#include <cstdint>
#include <cstdio>
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <dolphin/si.h>

using Sonicteam::System::Peripheral::PadEntry;
using Sonicteam::System::Peripheral::PadState;
using Sonicteam::System::Peripheral::SAMPLE_STATUS_OK;

/* Sets rect's members (name inferred). */
static inline void SetRect(RwRect *rect, RwInt32 x, RwInt32 y, RwInt32 w, RwInt32 h) {
    rect->x = x;
    rect->y = y;
    rect->w = w;
    rect->h = h;
}

/* The vertices of the quad DrawQuad renders. */
static RwIm2DVertex s_quadVertices[4];

void PalSel::Execute(const PalSelParams *params) {
    int is50Hz = TRUE;
    PalSel *screen = new PalSel(params);

    /* When the allocation fails, the 50 Hz default is kept. */
    if (screen != NULL) {
        is50Hz = screen->Run();
        delete screen;
    }
    s_is50Hz = is50Hz ? TRUE : FALSE;
}

PalSel::PalSel(const PalSelParams *params) {
    m_params = *params;
    m_selection = SELECTION_50HZ;
    m_state = STATE_MENU;
    m_fade = FADE_IN;
    m_timer = 0;
    m_texture = NULL;
    m_camera = NULL;
    m_raster = NULL;
    RwEngineGetVideoModeInfo(&m_videoMode, RwEngineGetCurrentVideoMode());
    m_txd.start = NULL;
    m_txd.length = 0;
    m_white.red = 255;
    m_white.green = 255;
    m_white.blue = 255;
    m_white.alpha = 255;
    m_gray.red = 100;
    m_gray.green = 100;
    m_gray.blue = 100;
    m_gray.alpha = 255;
    if (OSGetEuRgb60Mode() == OS_EURGB60_ON) {
        m_selection = SELECTION_60HZ;
    }
}

/* Keeps the chosen mode for the next boot: EURGB60 only when 60 Hz was chosen. */
PalSel::~PalSel() {
    switch (m_selection) {
    case SELECTION_50HZ:
    default:
        OSSetEuRgb60Mode(OS_EURGB60_OFF);
        break;
    case SELECTION_60HZ:
        OSSetEuRgb60Mode(OS_EURGB60_ON);
        break;
    }
    Release();
}

/* Shows the screen until it has faded out after a choice. Returns whether 50 Hz is selected at the
 * end: when Load fails, that is the constructor's initial selection, without any input. */
BOOL PalSel::Run() {
    if (Load()) {
        while (Update()) {
            HandleResetButton(false);
            RwRGBA clearColor = {0, 0, 0, 0};
            RwCameraClear(m_camera, &clearColor, rwCAMERACLEARIMAGE);
            if (RwCameraBeginUpdate(m_camera)) {
                RwInt32 vertexAlpha;
                RwInt32 zTest;
                RwInt32 zWrite;
                RwInt32 cullMode;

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

                if (m_state == STATE_MENU) {
                    DrawMenu();
                } else if (m_state == STATE_TEST) {
                    DrawTest();
                } else if (m_state == STATE_RESULT) {
                    DrawResult();
                }
                if (m_fade == FADE_IN || m_fade == FADE_OUT) {
                    DrawFade();
                }

                RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                                 reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                                 reinterpret_cast<void *>(std::uintptr_t(zTest)));
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                                 reinterpret_cast<void *>(std::uintptr_t(zWrite)));
                RwRenderStateSet(rwRENDERSTATECULLMODE,
                                 reinterpret_cast<void *>(std::uintptr_t(cullMode)));
                RwCameraEndUpdate(m_camera);
            }
            RwCameraShowRaster(m_camera, NULL, 1);
        }
    }
    Release();
    if (m_selection == SELECTION_50HZ) {
        return TRUE;
    }
    return FALSE;
}

/* Reads the screen's texture dictionary and its textures, and creates the camera and its raster.
 * Returns FALSE when the textures could not be read. The camera returned by RwCameraCreate is not
 * checked for NULL. */
BOOL PalSel::Load() {
    ReadTextureFile();

    if (ReadTextures()) {
        m_camera = RwCameraCreate();
        _rwObjectHasFrameSetFrame(m_camera, RwFrameCreate());
        m_camera->frameBuffer = NULL;
        CreateRaster();
        return TRUE;
    }
    return FALSE;
}

/* Reads the texture dictionary file for m_params.language into m_txd, in a buffer of the file's
 * length rounded up to 32 bytes; only the low word of the length is used. m_params.language is not
 * checked against the six suffixes, the RwMalloc result is not checked for NULL, and the result of
 * the read is ignored. When the file is missing, m_txd stays empty. The function is inferred
 * (LoadLogo in Fade.cpp reads its file in the same way): the compiler expands it in Load, and the
 * linker drops the copy.
 *
 * Matching workaround: the locals are declared here, and in this order. The compiler numbers the
 * locals of an expanded function in the order of their declarations, and Load's registers need
 * checkedPath, file, asyncMode and fileSystem in that order. Revisit if a form with first-use
 * declarations gives the original's registers. */
void PalSel::ReadTextureFile() {
    RwUInt32 length;
    char *checkedPath;
    RtFile *file;
    RwBool asyncMode;
    RtFileSystem *fileSystem;
    const char *suffixes[6] = {"En", "En", "Fr", "Sp", "Ge", "It"};
    char path[64];

    fileSystem = RtFSManagerGetDefaultFileSystem();
    asyncMode = fn_804799C0(fileSystem);

    fn_804799B8(fileSystem, FALSE);
    sprintf(path, "palSel/PalSel%s.txd", suffixes[m_params.language]);
    checkedPath = RsPathnameCreate(path);
    file = static_cast<RtFile *>(RwFopen(checkedPath, "r"));
    if (file != NULL) {
        /* Only the low word of the file's length is used. */
        length = static_cast<RwUInt32>(file->length.supportValue);
        m_txd.start = static_cast<RwUInt8 *>(RwMalloc(OSRoundUp32B(length), 0));
        m_txd.length = OSRoundUp32B(length);
        RwFread(m_txd.start, OSRoundUp32B(length), 1, file);
        RwFclose(file);
    }
    RsPathnameDestroy(checkedPath);
    fn_804799B8(fileSystem, asyncMode);
}

/* Finds the texture for the current state ("Test" for the test pattern, "ScreenTest" otherwise)
 * in the dictionary read from m_txd, adding a reference. The stream is not checked for NULL.
 * Returns whether the dictionary was read.
 *
 * Matching workaround: an inferred function (name included), as CreateRaster is. The original has
 * the code of both twice, in Load and in SwitchVideoMode; written out there, each of the two gives
 * other registers in both functions. And stream is declared before loaded, which Load's registers
 * need. Revisit if a build with a copy turns up. */
BOOL PalSel::ReadTextures() {
    RwStream *stream;
    BOOL loaded = FALSE;
    if (m_txd.start != NULL) {
        stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &m_txd);
        if (RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
            RwTexDictionary *dictionary = RwTexDictionaryStreamRead(stream);
            if (dictionary != NULL) {
                if (m_state == STATE_TEST) {
                    m_texture = RwTexDictionaryFindNamedTexture(dictionary, "Test");
                    if (m_texture != NULL) {
                        m_texture->refCount++;
                    }
                } else {
                    m_texture = RwTexDictionaryFindNamedTexture(dictionary, "ScreenTest");
                    if (m_texture != NULL) {
                        m_texture->refCount++;
                    }
                }
                RwTexDictionaryDestroy(dictionary);
                loaded = TRUE;
            }
            RwStreamClose(stream, &m_txd);
        }
    }
    return loaded;
}

/* Replaces the camera's raster with one of the video mode's size. Matching workaround: an inferred
 * function, see ReadTextures. */
void PalSel::CreateRaster() {
    RwInt32 width = m_videoMode.width;
    RwInt32 height = m_videoMode.height;

    if (m_raster != NULL) {
        RwRasterDestroy(m_raster);
    }
    m_raster = RwRasterCreate(width, height, 0, 2);
    m_camera->frameBuffer = m_raster;
}

void PalSel::Release() {
    if (m_raster != NULL) {
        RwRasterDestroy(m_raster);
        m_raster = NULL;
    }
    if (m_camera != NULL) {
        RwFrame *frame = RwCameraGetFrame(m_camera);
        _rwObjectHasFrameSetFrame(m_camera, NULL);
        RwFrameDestroy(frame);
        RwCameraDestroy(m_camera);
        m_camera = NULL;
    }
    DestroyTexture();
    if (m_txd.start != NULL) {
        RwFree(m_txd.start);
        m_txd.start = NULL;
    }
}

/* Destroys the texture, if there is one.
 * Matching workaround: an inferred function (name included), which the original expands everywhere.
 * That there was one shows in the calls of Release (PAL 0x80306A9C), which stay calls because its
 * body calls this one. Revisit if a build with a copy turns up. */
void PalSel::DestroyTexture() {
    if (m_texture != NULL) {
        RwTextureDestroy(m_texture);
        m_texture = NULL;
    }
}

/* Reopens the engine in mode. For the 50 Hz mode, standard picks GXPal528IntDf; otherwise a local
 * copy of a 640x480 PAL mode is used, whose address stays in the display record after this
 * returns, and the copy's vertical scale is set. Then reloads the texture and the raster. */
void PalSel::SwitchVideoMode(int mode, BOOL standard) {
    GXRenderModeObj renderMode = {
        VI_TVMODE_PAL_INT,
        640,
        480,
        528,
        40,
        23,
        640,
        528,
        VI_XFBMODE_DF,
        GX_FALSE,
        GX_FALSE,
        {{6, 6},
         {6, 6},
         {6, 6},
         {6, 6},
         {6, 6},
         {6, 6},
         {6, 6},
         {6, 6},
         {6, 6},
         {6, 6},
         {6, 6},
         {6, 6}},
        {8, 8, 10, 12, 10, 8, 8},
    };

    DestroyTexture();
    RwEngineStop();
    RwEngineClose();
    RwGameCubeDeviceConfig *display =
        static_cast<RwGameCubeDeviceConfig *>(m_params.openParams->displayID);
    if (mode == m_params.mode50Hz) {
        if (standard) {
            display->renderMode = &GXPal528IntDf;
        } else {
            display->renderMode = &renderMode;
        }
    } else {
        display->renderMode = &GXEurgb60Hz480IntDf;
    }
    RsEventHandler(RS_EVENT_ATTACH_PLUGINS, NULL);
    RwEngineOpen(m_params.openParams);
    RwEngineStart();
    RwEngineGetVideoModeInfo(&m_videoMode, RwEngineGetCurrentVideoMode());
    ReadTextures();
    CreateRaster();
    if (mode == m_params.mode50Hz && !standard) {
        GXSetDispCopyYScale(GXGetYScaleFactor(renderMode.efbHeight, renderMode.xfbHeight));
    }
    InstallResetPreRetraceCallback();
    SISetSamplingRate(0);
}

/* Counts the fades and states and handles the menu's input. Returns false once the screen has
 * faded out. */
BOOL PalSel::Update() {
    if (m_fade == FADE_IN) {
        if (m_timer++ >= 25) {
            m_fade = FADE_HOLD;
        }
    } else if (m_fade == FADE_OUT) {
        if (m_timer++ >= 25) {
            if (m_selection == SELECTION_60HZ) {
                m_state = STATE_DONE;
            }
            return FALSE;
        }
    } else if (m_state == STATE_MENU) {
        PadState input;
        BOOL pressed = FALSE;
        input.pressed = 0;
        GetPadManager()->Update();
        for (unsigned int i = 0; i < GetPadManager()->GetCount(); i++) {
            PadEntry *entry = GetPadManager()->GetEntry(i);
            if (entry != NULL && entry->status == SAMPLE_STATUS_OK) {
                pressed = TRUE;
                input.pressed |= entry->state.pressed;
            }
        }
        if (pressed) {
            if (input.pressed & (PadState::BUTTON_START | PadState::BUTTON_A)) {
                switch (m_selection) {
                case SELECTION_50HZ:
                    m_state = STATE_RESULT;
                    SwitchVideoMode(m_params.mode50Hz, FALSE);
                    break;
                case SELECTION_60HZ:
                    m_state = STATE_RESULT;
                    SwitchVideoMode(m_params.mode60Hz, TRUE);
                    break;
                case SELECTION_TEST:
                    m_state = STATE_TEST;
                    SwitchVideoMode(m_params.mode60Hz, TRUE);
                    break;
                }
                m_timer = 0;
            } else if (input.pressed & PadState::BUTTON_RIGHT) {
                if (m_selection < SELECTION_TEST) {
                    m_selection++;
                }
                m_timer = 0;
            } else if (input.pressed & PadState::BUTTON_LEFT) {
                if (m_selection > SELECTION_60HZ) {
                    m_selection--;
                }
                m_timer = 0;
            }
        }
    } else if (m_state == STATE_TEST) {
        if (m_timer++ >= 180) {
            m_state = STATE_MENU;
            SwitchVideoMode(m_params.mode50Hz, TRUE);
        }
    } else if (m_state == STATE_RESULT) {
        if (m_timer++ >= 180) {
            m_fade = FADE_OUT;
            m_timer = 0;
        }
    }
    return TRUE;
}

/* Covers the screen with black whose opacity follows m_timer over 24 frames: falling while fading
 * in, rising while fading out. */
void PalSel::DrawFade() {
    float progress = m_timer / 24.0f;
    float opacity = 1.0f;
    if (progress <= 1.0f) {
        opacity = progress;
    }
    if (m_fade == FADE_IN) {
        opacity = 1.0f - opacity;
    }
    RwRGBA color;
    RwRect rect;
    SetRect(&rect, 0, 0, m_videoMode.width, m_videoMode.height);
    color.red = 0;
    color.green = 0;
    color.blue = 0;
    /* opacity is in [0, 1], so the converted value fits the byte. */
    color.alpha = static_cast<RwUInt8>(static_cast<RwInt32>(255.0f * opacity));
    Display2DSquare(&rect, &color, NULL);
}

/* Renders uv (in texels of a 512x512 raster) of raster at screen, tinted by color. */
void PalSel::DrawQuad(const RwRect *screen, const RwRGBA *color, const RwRect *uv,
                      RwRaster *raster) {
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    s_quadVertices[0].x = screen->x;
    s_quadVertices[0].y = screen->y;
    s_quadVertices[0].z = 0.1f;
    s_quadVertices[1].x = screen->x;
    s_quadVertices[1].y = screen->y + screen->h;
    s_quadVertices[1].z = 0.1f;
    s_quadVertices[2].x = screen->x + screen->w;
    s_quadVertices[2].y = screen->y;
    s_quadVertices[2].z = 0.1f;
    s_quadVertices[3].x = screen->x + screen->w;
    s_quadVertices[3].y = screen->y + screen->h;
    s_quadVertices[3].z = 0.1f;

    float u0 = uv->x / 512.0f;
    float u1 = (uv->x + uv->w) / 512.0f;
    float v0 = uv->y / 512.0f;
    float v1 = (uv->y + uv->h) / 512.0f;
    s_quadVertices[0].u = u0;
    s_quadVertices[0].v = v0;
    s_quadVertices[1].u = u0;
    s_quadVertices[1].v = v1;
    s_quadVertices[2].u = u1;
    s_quadVertices[2].v = v0;
    s_quadVertices[3].u = u1;
    s_quadVertices[3].v = v1;
    for (int i = 0; i < 4; i++) {
        s_quadVertices[i].r = color->red;
        s_quadVertices[i].g = color->green;
        s_quadVertices[i].b = color->blue;
        s_quadVertices[i].a = color->alpha;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, s_quadVertices, 4);
}

/* The menu's screen rectangles and their texels: the title, 60 Hz, 50 Hz and the 60 Hz test. */
static const RwRect s_menuScreenRects[4] = {
    {64, 170, 512, 81},
    {140, 290, 80, 32},
    {280, 290, 80, 32},
    {420, 290, 96, 32},
};
static const RwRect s_menuUvRects[4] = {
    {0, 0, 512, 81},
    {0, 88, 80, 32},
    {80, 88, 80, 32},
    {160, 88, 96, 32},
};

/* Draws an entry of the menu. Entry 0 is the title. Entries 1 through 3 correspond to selections 0
 * through 2. The selected entry reloads the raster, and the test entry also draws a note.
 * Matching workaround: an inferred function (name included), which the original expands three times
 * in DrawMenu. Written out there, the note's two rectangles change places on the stack. Revisit if
 * a build with a copy turns up. */
void PalSel::DrawMenuEntry(int index, RwRaster *raster) {
    if (m_selection != index - 1) {
        DrawQuad(&s_menuScreenRects[index], &m_gray, &s_menuUvRects[index], raster);
    } else if (index == 3) {
        RwRect noteScreen = {64, 360, 512, 68};
        RwRect noteUv = {0, 259, 512, 68};
        RwRaster *selectedRaster = m_texture->raster;
        DrawQuad(&s_menuScreenRects[index], &m_white, &s_menuUvRects[index], selectedRaster);
        DrawQuad(&noteScreen, &m_white, &noteUv, selectedRaster);
    } else {
        DrawQuad(&s_menuScreenRects[index], &m_white, &s_menuUvRects[index], m_texture->raster);
    }
}

/* Draws the menu with the selected entry white and the others gray; the test entry adds a note
 * while it is selected. m_texture must not be NULL (Load does not check that the texture was
 * found); the same holds for DrawTest and DrawResult. */
void PalSel::DrawMenu() {
    RwRaster *raster = m_texture->raster;

    DrawQuad(&s_menuScreenRects[0], &m_white, &s_menuUvRects[0], raster);
    DrawMenuEntry(2, raster);
    DrawMenuEntry(1, raster);
    DrawMenuEntry(3, raster);
}

/* Shows the test pattern over the whole screen. */
void PalSel::DrawTest() {
    RwRect rect;
    SetRect(&rect, 0, 0, m_videoMode.width, m_videoMode.height);
    Display2DSquare(&rect, &m_white, m_texture->raster);
}

/* Shows the message for the chosen mode (60 Hz or 50 Hz). m_selection indexes the two messages
 * unchecked; Update sets state 2 only for selection 0 or 1.
 * Matching workaround: an inferred function (name included), which the original expands in Run.
 * Written out there, the initial values of its rectangles stand in front of DrawMenu's. Revisit if
 * a build with a copy turns up. */
void PalSel::DrawResult() {
    RwRect screens[2] = {{64, 250, 512, 68}, {64, 250, 512, 68}};
    RwRect uvs[2] = {{0, 121, 512, 68}, {0, 190, 512, 68}};
    DrawQuad(&screens[m_selection], &m_white, &uvs[m_selection], m_texture->raster);
}

#endif
