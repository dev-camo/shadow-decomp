/* The disc error screen and the reset button handling, USA (GUPE8P) 0x8032BAE0-0x8032CD30. When
 * the drive reports a state that needs the player, ShowDiscErrorScreen stops the game's sound and
 * movies, loads the IPL font into a borrowed buffer, draws the state's message in the console's
 * language until the disc can be read again, and then restores the buffer and resumes the game.
 * File, function and global names are inferred from bodies and callers (described in
 * DiscError.h); definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). Japan (GUPJ8P) has the same 18 functions; PAL (GUPP8P) has no separate
 * ShutdownDiscErrorDisplay, PresentDiscErrorFrame or InvalidateDiscErrorCache and picks the
 * message language from the console settings. */

#include "Game/System/DiscError.h"
#include "Game/Advertise/AdvRealStaffRoll.h"
#include "Game/System/TMovieManager.h"
#include "Game/Common/TPauseManager.h"
#include "Game/Event/EventControl.h"
#include "Game/System/Task.h"
#include "Game/System/Thread.h"
#include "Game/GameState/GameState.h"
#include "Game/Common/GameSystem.h"
#include "Game/Sound/AudioManager.h"
#include "Game/System/RsFramework.h"
#include "Game/Common/TaskManager.h"
#include "Game/Peripheral/Vibration.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstring>
#include <dolphin/ar.h>
#include <dolphin/card.h>
#include <dolphin/dvd.h>
#include <dolphin/gx.h>
#include <dolphin/mtx.h>
#include <dolphin/os.h>
#include <dolphin/pad.h>
#include <dolphin/vi.h>

void *g_effectPoolBuffer;
/* The ARAM block that keeps the borrowed buffer's contents while the error screen uses it. */
u32 g_discErrorAramBlock;
/* The font buffer's size: the IPL font's size for the console's encoding, rounded up to 32. */
u32 g_discErrorFontBufferSize;
/* Set while the font buffer comes from RwMalloc; clear when it borrows other memory. */
u8 g_discErrorFontAllocated;
/* The font buffer. */
void *g_discErrorFontBuffer;
/* The IPL font, loaded into the font buffer. */
OSFontHeader *g_discErrorFontHeader;
/* The two external frame buffers and the one drawn next. */
void *g_discErrorXfb0;
void *g_discErrorXfb1;
void *g_discErrorCurrentXfb;
/* Set while an ARAM transfer of the font buffer runs. The transfer's completion callback clears
 * it, so the loops that wait for it reread it on every pass. */
volatile u8 g_discErrorAramBusy;
/* Set while the error screen is shown. */
BOOL g_discErrorActive;
/* Set when a drive state needs the player: CheckDiscError and ShowDiscErrorScreen set it for no
 * disc, cover open, wrong disc or retry, and DiscErrorFileSystemCallback sets it for no disc,
 * cover open, wrong disc or cover closed. HandleResetButton clears it when the reset button is
 * released, no drive state needs the player and more than 8 seconds (8,000,000 microseconds) have
 * passed since g_discErrorLastTime. */
BOOL g_discErrorOccurred;
/* Set while the current drive state needs the player. */
BOOL g_discErrorPending;
/* Woken when the error screen ends: threads waiting for GetDiscErrorThreadQueue's queue, and
 * threads that met a disc error while the file system's thread shows the screen. */
OSThreadQueue g_discErrorWaitQueue;
OSThreadQueue g_discErrorFileThreadQueue;
/* The thread that set up the file system; disc errors on it show the screen. */
OSThread *g_discErrorMainThread;
/* Set once the reset button has been pressed. */
u8 g_resetButtonPressed;
/* The pre-retrace callback that InstallResetPreRetraceCallback replaced. */
VIRetraceCallback g_prevPreRetraceCallback;
/* Refreshed by HandleResetButton whenever the reset button is released and g_discErrorOccurred is
 * clear or a drive state needs the player. */
u64 g_discErrorLastTime;
/* The video mode the messages are centred in. */
RwVideoMode g_discErrorVideoMode;

/* One array per language, in OSGetLanguage's order, each holding the messages for cover open, no
 * disc, wrong disc, unreadable disc and fatal error. They are six separate arrays:
 * DrawDiscErrorMessage addresses each one from the start of .data plus the array's own offset.
 * The text is in the IPL font's Windows-1252 encoding, with octal escapes for the characters
 * outside ASCII. The Japanese messages in DrawDiscErrorMessage are Shift-JIS byte escapes, shown
 * in UTF-8 comments. */
static const char *s_englishMessages[5] = {
    "The Disc Cover is open.\n"
    "If you want to continue the game,\n"
    "please close the Disc Cover.",
    "Please insert the SHADOW THE\n"
    "HEDGEHOG\231 Game Disc.",
    "This is not the SHADOW\n"
    "THE HEDGEHOG\231 Game Disc.\n"
    "Please insert the SHADOW THE\n"
    "HEDGEHOG\231 Game Disc.",
    "The Game Disc could not be read.\n"
    "Please read the\n"
    "Nintendo GameCube Instruction Booklet\n"
    "for more information.",
    "An error has occurred.\n"
    "Turn the power off and refer to the\n"
    "Nintendo GameCube Instruction Booklet\n"
    "for further instructions.",
};
static const char *s_germanMessages[5] = {
    "Der Disc-Deckel ist ge\366ffnet.\n"
    "Bitte den Disc-Deckel schlie\337en,\n"
    "um mit dem Spiel fortzufahren.",
    "Bitte legen Sie die SHADOW\n"
    "THE HEDGEHOG\231-Disc ein.",
    "Dies ist nicht die SHADOW\n"
    "THE HEDGEHOG\231-Disc.\n"
    "Bitte legen Sie die SHADOW\n"
    "THE HEDGEHOG\231-Disc ein.",
    "Diese Game Disc kann nicht gelesen\n"
    "werden. Bitte lesen Sie die\n"
    "Bedienungsanleitung des\n"
    "Nintendo GameCube, um weitere\n"
    "Informationen zu erhalten.",
    "Ein Fehler ist aufgetreten.\n"
    "Bitte schalten Sie den\n"
    "Nintendo GameCube aus und lesen Sie die\n"
    "Bedienungsanleitung, um weitere\n"
    "Informationen zu erhalten.",
};
static const char *s_frenchMessages[5] = {
    "Le couvercle est ouvert.\n"
    "Pour continuer \340 jouer,\n"
    "veuillez fermer le couvercle.",
    "Veuillez ins\351rer le disque\n"
    "SHADOW THE HEDGEHOG\231.",
    "Ce n'est pas le disque\n"
    "SHADOW THE HEDGEHOG\231.\n"
    "Veuillez ins\351rer le disque\n"
    "SHADOW THE HEDGEHOG\231.",
    "La lecture du disque a \351chou\351.\n"
    "Veuillez vous r\351f\351rer au manuel d'instructions\n"
    "Nintendo GameCube pour de plus\n"
    "amples informations.",
    "Une erreur est survenue.\n"
    "Eteignez la console et r\351f\351rez-vous\n"
    "au manuel d'instructions\n"
    "Nintendo GameCube pour de plus\n"
    "amples informations.",
};
static const char *s_spanishMessages[5] = {
    "La tapa est\341 abierta.\n"
    "Si quieres seguir jugando,\n"
    "debes cerrar la tapa.",
    "Coloca el disco de\n"
    "SHADOW THE HEDGEHOG\231.",
    "Este disco no es el original\n"
    "SHADOW THE HEDGEHOG\231.\n"
    "Coloca el disco de\n"
    "SHADOW THE HEDGEHOG\231.",
    "No se puede leer el disco.\n"
    "Consulta el manual de instrucciones de\n"
    "Nintendo GameCube  para obtener\n"
    "m\341s informaci\363n.",
    "Se ha producido un error.\n"
    "Apaga la consola y consulta el manual\n"
    "de instrucciones de\n"
    "Nintendo GameCube para obtener\n"
    "m\341s informaci\363n.",
};
static const char *s_italianMessages[5] = {
    "Il coperchio del disco \350 aperto.\n"
    "Se vuoi proseguire nel gioco,\n"
    "chiudi il coperchio del disco.",
    "Inserisci il disco di gioco\n"
    "SHADOW THE HEDGEHOG\231.",
    "Questo non \350 il disco di gioco\n"
    "SHADOW THE HEDGEHOG\231.\n"
    "Inserisci il disco di gioco\n"
    "SHADOW THE HEDGEHOG\231.",
    "Impossibile leggere il disco di gioco.\n"
    "Per ulteriori indicazioni consulta il\n"
    "manuale di istruzioni del\n"
    "Nintendo GameCube.",
    "Si \350 verificato un errore.\n"
    "Spegni e consulta il manuale di\n"
    "istruzioni del\n"
    "Nintendo GameCube per ulteriori\n"
    "indicazioni.",
};
static const char *s_dutchMessages[5] = {
    "De disc-deksel is open.\n"
    "Sluit de disc-deksel als je verder\n"
    "wilt spelen.",
    "Plaats de spel-disc met\n"
    "SHADOW THE HEDGEHOG\231.",
    "Plaats de spel-disc met\n"
    "SHADOW THE HEDGEHOG\231.",
    "De spel-disc kon niet worden\n"
    "gelezen. Lees de handleiding van\n"
    "de Nintendo GameCube voor meer\n"
    "informatie.",
    "Er is een fout opgetreden.\n"
    "Zet de Nintendo GameCube uit en\n"
    "raadpleeg de handleiding van de\n"
    "Nintendo GameCube voor nadere\n"
    "instructies.",
};

/* Sent to every controller to stop its rumble at once. */
const u32 s_stopAllMotors[PAD_MAX_CONTROLLERS] = {
    PAD_MOTOR_STOP_HARD,
    PAD_MOTOR_STOP_HARD,
    PAD_MOTOR_STOP_HARD,
    PAD_MOTOR_STOP_HARD,
};

/* The IPL font's size for the console's encoding, rounded up to 32 bytes. */
static inline void SetFontBufferSize(void) {
    g_discErrorFontBufferSize =
        OSGetFontEncode() == OS_FONT_ENCODE_SJIS ? OS_FONT_SIZE_SJIS : OS_FONT_SIZE_ANSI;
    g_discErrorFontBufferSize = OSRoundUp32B(g_discErrorFontBufferSize);
}

void InitDiscErrorThreads(void) {
    g_discErrorMainThread = OSGetCurrentThread();
    OSInitThreadQueue(&g_discErrorWaitQueue);
    OSInitThreadQueue(&g_discErrorFileThreadQueue);
}

void AllocDiscErrorAramBuffer(void) {
    SetFontBufferSize();
    g_discErrorAramBlock = ARAlloc(g_discErrorFontBufferSize);
}

void InvalidateDiscErrorCache(void) {
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
}

void PresentDiscErrorFrame(void) {
    GXCopyDisp(g_discErrorCurrentXfb, GX_TRUE);
    GXDrawDone();
    VISetNextFrameBuffer(g_discErrorCurrentXfb);
    VIFlush();
    VIWaitForRetrace();
    g_discErrorCurrentXfb =
        g_discErrorCurrentXfb == g_discErrorXfb0 ? g_discErrorXfb1 : g_discErrorXfb0;
}

void LoadDiscErrorFontTexture(void *image) {
    GXTexObj texture;
    Mtx scale;

    GXInitTexObj(&texture, image, g_discErrorFontHeader->sheetWidth,
                 g_discErrorFontHeader->sheetHeight, (GXTexFmt)g_discErrorFontHeader->sheetFormat,
                 GX_CLAMP, GX_CLAMP, GX_FALSE);
    GXInitTexObjLOD(&texture, GX_LINEAR, GX_LINEAR, 0.0f, 0.0f, 0.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);
    GXLoadTexObj(&texture, GX_TEXMAP0);
    PSMTXScale(scale, 1.0f / g_discErrorFontHeader->sheetWidth,
               1.0f / g_discErrorFontHeader->sheetHeight, 1.0f);
    GXLoadTexMtxImm(scale, GX_TEXMTX0, GX_MTX2x4);
    GXSetNumTexGens(1);
    GXSetTexCoordGen(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX0);
}

void DrawDiscErrorGlyph(s32 x, s32 y, s32 s, s32 t, u32 color) {
    const s32 width = g_discErrorFontHeader->cellWidth;
    const s32 height = g_discErrorFontHeader->cellHeight;
    const s16 left = x;
    const s16 right = left + width;
    const s16 top = y;
    const s16 bottom = top + height;
    /* Matching workaround: the texture endpoints are mutable while the edges are const. Making
     * the edges mutable shrinks the function by 8 bytes and making these const grows it by 8
     * (USA build). Revisit if a variant of this helper shows another form. */
    s16 texRight = s + width;
    s16 texBottom = t + height;

    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3s16(left, top, 0);
    GXColor1u32(color);
    GXTexCoord2s16(s, t);
    GXPosition3s16(right, top, 0);
    GXColor1u32(color);
    GXTexCoord2s16(texRight, t);
    GXPosition3s16(right, bottom, 0);
    GXColor1u32(color);
    GXTexCoord2s16(texRight, texBottom);
    GXPosition3s16(left, bottom, 0);
    GXColor1u32(color);
    GXTexCoord2s16(s, texBottom);
    GXEnd();
}

void DrawDiscErrorText(const char *text, u32 color, s32 x, s32 y) {
    const char *p = text;
    s32 widest = 0;
    s32 lineWidth = 0;
    s32 height = 0;
    s32 left;
    s32 penX;
    s32 penY;

    /* Measure the widest line and the height of the text. */
    while (*p != '\0') {
        if (*p == ' ') {
            p++;
            lineWidth += g_discErrorFontHeader->width >> 1;
        } else if (*p != '\n') {
            s32 s;
            s32 t;
            s32 width;
            void *image;

            p = OSGetFontTexture(p, &image, &s, &t, &width);
            lineWidth += width;
        } else {
            if (widest < lineWidth) {
                widest = lineWidth;
            }
            lineWidth = 0;
            p++;
            height += g_discErrorFontHeader->leading;
        }
    }
    if (widest < lineWidth) {
        widest = lineWidth;
    }
    height += g_discErrorFontHeader->leading;

    /* Draw it centred in the video mode. */
    const s32 centerY = (g_discErrorVideoMode.height - height) >> 1;
    penY = centerY + y;
    const s32 centerX = (g_discErrorVideoMode.width - widest) >> 1;
    left = centerX + x;
    penX = left;
    p = text;
    while (*p != '\0') {
        if (*p == ' ') {
            p++;
            penX += g_discErrorFontHeader->width >> 1;
        } else if (*p != '\n') {
            s32 s;
            s32 t;
            s32 width;
            void *image;

            p = OSGetFontTexture(p, &image, &s, &t, &width);
            LoadDiscErrorFontTexture(image);
            DrawDiscErrorGlyph(penX, penY, s, t, color);
            penX += width;
        } else {
            penX = left;
            p++;
            penY += g_discErrorFontHeader->leading;
        }
    }
}

void DrawDiscErrorMessage(s32 status, s32 language) {
    const char *message;

    switch (status) {
    case DVD_STATE_COVER_OPEN: {
        const char *messages[] = {
            /* ディスクカバーが開いています。 / ゲームを続ける場合は、 / ディスクカバーを閉めてください。 */
            "\x83\x66\x83\x42\x83\x58\x83\x4E\x83\x4A\x83\x6F\x81\x5B\x82\xAA\x8A\x4A\x82\xA2"
            "\x82\xC4\x82\xA2\x82\xDC\x82\xB7\x81\x42\n"
            "\x83\x51\x81\x5B\x83\x80\x82\xF0\x91\xB1\x82\xAF\x82\xE9\x8F\xEA\x8D\x87\x82\xCD"
            "\x81\x41\n"
            "\x83\x66\x83\x42\x83\x58\x83\x4E\x83\x4A\x83\x6F\x81\x5B\x82\xF0\x95\xC2\x82\xDF"
            "\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42",
            s_englishMessages[0],
            s_germanMessages[0],
            s_frenchMessages[0],
            s_spanishMessages[0],
            s_italianMessages[0],
            s_dutchMessages[0],
        };
        message = messages[language];
        break;
    }
    case DVD_STATE_NO_DISK: {
        const char *messages[] = {
            /* シャドウ・ザ・ヘッジホッグ / のディスクをセットしてください。 */
            "\x83\x56\x83\x83\x83\x68\x83\x45\x81\x45\x83\x55\x81\x45\x83\x77\x83\x62\x83\x57"
            "\x83\x7A\x83\x62\x83\x4F\n"
            "\x82\xCC\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xF0\x83\x5A\x83\x62\x83\x67\x82\xB5"
            "\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42",
            s_englishMessages[1],
            s_germanMessages[1],
            s_frenchMessages[1],
            s_spanishMessages[1],
            s_italianMessages[1],
            s_dutchMessages[1],
        };
        message = messages[language];
        break;
    }
    case DVD_STATE_WRONG_DISK: {
        const char *messages[] = {
            /* シャドウ・ザ・ヘッジホッグ / のディスクをセットしてください。 */
            "\x83\x56\x83\x83\x83\x68\x83\x45\x81\x45\x83\x55\x81\x45\x83\x77\x83\x62\x83\x57"
            "\x83\x7A\x83\x62\x83\x4F\n"
            "\x82\xCC\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xF0\x83\x5A\x83\x62\x83\x67\x82\xB5"
            "\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42",
            s_englishMessages[2],
            s_germanMessages[2],
            s_frenchMessages[2],
            s_spanishMessages[2],
            s_italianMessages[2],
            s_dutchMessages[2],
        };
        message = messages[language];
        break;
    }
    case DVD_STATE_RETRY: {
        const char *messages[] = {
            /* ディスクを読めませんでした。 / くわしくは、本体の取扱説明書をお読みください。 */
            "\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xF0\x93\xC7\x82\xDF\x82\xDC\x82\xB9\x82\xF1"
            "\x82\xC5\x82\xB5\x82\xBD\x81\x42\n"
            "\x82\xAD\x82\xED\x82\xB5\x82\xAD\x82\xCD\x81\x41\x96\x7B\x91\xCC\x82\xCC\x8E\xE6"
            "\x88\xB5\x90\xE0\x96\xBE\x8F\x91\x82\xF0\x82\xA8\x93\xC7\x82\xDD\x82\xAD\x82\xBE"
            "\x82\xB3\x82\xA2\x81\x42",
            s_englishMessages[3],
            s_germanMessages[3],
            s_frenchMessages[3],
            s_spanishMessages[3],
            s_italianMessages[3],
            s_dutchMessages[3],
        };
        message = messages[language];
        break;
    }
    case DVD_STATE_FATAL_ERROR: {
        const char *messages[] = {
            /* エラーが発生しました。 / 本体のパワーボタンを押して電源をOFFにし、 / 本体の取扱説明書の指示に従ってください。 */
            "\x83\x47\x83\x89\x81\x5B\x82\xAA\x94\xAD\x90\xB6\x82\xB5\x82\xDC\x82\xB5\x82\xBD"
            "\x81\x42\n"
            "\x96\x7B\x91\xCC\x82\xCC\x83\x70\x83\x8F\x81\x5B\x83\x7B\x83\x5E\x83\x93\x82\xF0"
            "\x89\x9F\x82\xB5\x82\xC4\x93\x64\x8C\xB9\x82\xF0OFF\x82\xC9\x82\xB5\x81\x41\n"
            "\x96\x7B\x91\xCC\x82\xCC\x8E\xE6\x88\xB5\x90\xE0\x96\xBE\x8F\x91\x82\xCC\x8E\x77"
            "\x8E\xA6\x82\xC9\x8F\x5D\x82\xC1\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42",
            s_englishMessages[4],
            s_germanMessages[4],
            s_frenchMessages[4],
            s_spanishMessages[4],
            s_italianMessages[4],
            s_dutchMessages[4],
        };
        message = messages[language];
        break;
    }
    default:
        message = "";
        break;
    }

    InvalidateDiscErrorCache();
    DrawDiscErrorText(message, 0xFFFFFFFF, 0, 0);
    PresentDiscErrorFrame();
}

void DiscErrorAramCallback(u32 request) {
    g_discErrorAramBusy = 0;
}

s32 InitDiscErrorDisplay(void) {
    ARQRequest request;
    Mtx44 projection;
    Mtx identity;
    GXLightObj light;
    u32 i;

    VISetBlack(GX_FALSE);

    /* Get the font buffer: from RwMalloc, or else the effect pool's buffer or the top of the
     * arena, whose contents are saved to ARAM first. */
    SetFontBufferSize();
    g_discErrorFontAllocated = 1;
    g_discErrorFontBuffer = 0;
    g_discErrorFontBuffer = RwMalloc(g_discErrorFontBufferSize, 0);
    if (!g_discErrorFontBuffer) {
        g_discErrorFontAllocated = 0;
        if (g_effectPoolBuffer) {
            DCStoreRange(g_effectPoolBuffer, g_discErrorFontBufferSize);
            g_discErrorFontBuffer = g_effectPoolBuffer;
        } else {
            g_discErrorFontBuffer = reinterpret_cast<void *>(
                (reinterpret_cast<std::uintptr_t>(OSGetArenaHi()) - g_discErrorFontBufferSize - 1) &
                ~0x1F);
        }
        g_discErrorAramBusy = 1;
        ARQPostRequest(&request, 0, ARQ_TYPE_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH,
                       reinterpret_cast<std::uintptr_t>(g_discErrorFontBuffer),
                       g_discErrorAramBlock, g_discErrorFontBufferSize, DiscErrorAramCallback);
        while (g_discErrorAramBusy != 0) {
        }
        DCInvalidateRange(g_discErrorFontBuffer, g_discErrorFontBufferSize);
    }
    g_discErrorFontHeader = static_cast<OSFontHeader *>(g_discErrorFontBuffer);
    OSInitFont(g_discErrorFontHeader);

    RwGameCubeGetXFBs(&g_discErrorXfb0, &g_discErrorXfb1);
    g_discErrorCurrentXfb = g_discErrorXfb1;
    RwEngineGetVideoModeInfo(&g_discErrorVideoMode, RwEngineGetCurrentVideoMode());

    GXColor black = {0, 0, 0, 255};
    static const GXColor white = {255, 255, 255, 255};

    /* Draw lit, textured quads in screen coordinates. */
    C_MTXOrtho(projection, 0.0f, g_discErrorVideoMode.height, 0.0f, g_discErrorVideoMode.width,
               0.0f, -100.0f);
    GXSetProjection(projection, GX_ORTHOGRAPHIC);
    PSMTXIdentity(identity);
    GXLoadPosMtxImm(identity, GX_PNMTX0);
    GXSetCurrentMtx(GX_PNMTX0);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_ENABLE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_NONE,
                  GX_AF_NONE);
    GXSetChanAmbColor(GX_COLOR0, black);
    GXInitLightColor(&light, white);
    GXInitLightPos(&light, 0.0f, 0.0f, 1000.0f);
    GXInitLightDir(&light, 0.0f, 0.0f, -1.0f);
    GXInitLightSpot(&light, 90.0f, GX_SP_OFF);
    GXInitLightDistAttn(&light, 1000.0f, 1.0f, GX_DA_OFF);
    GXLoadLightObjImm(&light, GX_LIGHT0);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_S16, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_S16, 0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetViewport(0.0f, 0.0f, g_discErrorVideoMode.width, g_discErrorVideoMode.height, 0.0f, 1.0f);

    /* Clear both frame buffers to black. */
    for (i = 0; i < 2; i++) {
        InvalidateDiscErrorCache();
        GXSetCopyClear(black, GX_MAX_Z24);
        GXSetColorUpdate(GX_TRUE);
        PresentDiscErrorFrame();
    }
    return 1;
}

void ShutdownDiscErrorDisplay(void) {
    ARQRequest request;

    if (g_discErrorFontAllocated == 0) {
        DCInvalidateRange(g_discErrorFontBuffer, g_discErrorFontBufferSize);
        g_discErrorAramBusy = 1;
        ARQPostRequest(&request, 0, ARQ_TYPE_ARAM_TO_MRAM, ARQ_PRIORITY_HIGH, g_discErrorAramBlock,
                       reinterpret_cast<std::uintptr_t>(g_discErrorFontBuffer),
                       g_discErrorFontBufferSize, DiscErrorAramCallback);
        while (g_discErrorAramBusy != 0) {
        }
        DCFlushRange(g_discErrorFontBuffer, g_discErrorFontBufferSize);
    } else {
        RwFree(g_discErrorFontBuffer);
    }
    g_discErrorFontAllocated = 0;
}

s32 ShowDiscErrorScreen(s32 arg0, s32 arg1) {
    bool waiting = true;
    bool moviePaused = false;
    bool eventSkipped = false;
    s32 language;
    s32 shownStatus;
    s32 status;
    char music[0x100];

    g_discErrorActive = TRUE;
    /* Message set 0 is Japanese; PAL picks the other sets by the console language. */
    if (OSGetFontEncode() == OS_FONT_ENCODE_SJIS) {
        language = 0;
    } else {
#ifdef VERSION_GUPP8P
        language = OSGetLanguage() + 1;
#else
        language = 1;
#endif
    }

    /* Stop the rumble, the sound and whatever movie or event is playing. */
    Vibration::Manager::Instance()->StopAll();
    PADControlAllMotors(s_stopAllMotors);
    if (AudioManager::Instance()->m_audio) {
        const char *name = AudioManager::Instance()->GetBGMFileName();
        if (name) {
            strcpy(music, name);
        } else {
            music[0] = '\0';
        }
        AudioManager::Instance()->StopAllSerif();
        AudioManager::Instance()->StopBGM();
        AudioManager::Instance()->StopAll();
        if (g_movieManager && !IsMoviePaused()) {
            PauseMovie();
            moviePaused = true;
        } else if (EventControl::Instance()->m_manager != 0) {
            EventControl::Instance()->RequestSkip();
            eventSkipped = true;
        }
        AdvReal::StaffRoll::StaffRollTask::RequestSkip();
    }

    /* Show the message until the disc can be read. */
    InitDiscErrorDisplay();
    shownStatus = DVDGetDriveStatus();
    do {
        status = DVDGetDriveStatus();
        g_discErrorPending = FALSE;
        switch (status) {
        default:
            if (DVDCheckDisk()) {
                waiting = false;
            }
            HandleResetButton(false);
            break;
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            g_discErrorOccurred = TRUE;
            g_discErrorPending = TRUE;
            HandleResetButton(false);
            /* fall through */
        case DVD_STATE_FATAL_ERROR:
            shownStatus = status;
            break;
        }
        DrawDiscErrorMessage(shownStatus, language);
    } while (waiting);

    ShutdownDiscErrorDisplay();
    OSWakeupThread(&g_discErrorWaitQueue);
    OSWakeupThread(&g_discErrorFileThreadQueue);
    if (AudioManager::Instance()->m_audio) {
        if (moviePaused) {
            ResumeMovie();
        } else if (!eventSkipped && music[0] != '\0') {
            AudioManager::Instance()->PlayBGM(music);
        }
    }
    g_discErrorActive = FALSE;
    UpdateFrameTime();
    if (!g_gameState.isPaused) {
        TPauseManager::Instance()->RequestPause(0);
    }
    return 1;
}

void CheckDiscError(void) {
    s32 status;

    if (g_discErrorAramBlock == 0) {
        AllocDiscErrorAramBuffer();
    }
    for (;;) {
        status = DVDGetDriveStatus();
        g_discErrorPending = FALSE;
        switch (status) {
        case DVD_STATE_NO_DISK:
        case DVD_STATE_COVER_OPEN:
        case DVD_STATE_WRONG_DISK:
        case DVD_STATE_RETRY:
            g_discErrorOccurred = TRUE;
            g_discErrorPending = TRUE;
        case DVD_STATE_FATAL_ERROR:
            ShowDiscErrorScreen(4, 0);
            break;
        default:
            return;
        }
    }
}

int DiscErrorFileSystemCallback(int error, void *data) {
    g_discErrorPending = FALSE;
    switch (error) {
    case DVD_STATE_NO_DISK:
    case DVD_STATE_COVER_OPEN:
    case DVD_STATE_WRONG_DISK:
    case DVD_STATE_COVER_CLOSED:
        g_discErrorOccurred = TRUE;
        g_discErrorPending = TRUE;
    case DVD_STATE_WAITING:
        if (g_discErrorMainThread == OSGetCurrentThread()) {
            ShowDiscErrorScreen(4, 0);
        } else {
            OSSleepThread(&g_discErrorFileThreadQueue);
        }
        break;
    }
    return TRUE;
}

void HandleResetButton(bool deferReset) {
    bool buttonHeld = OSGetResetButtonState();
    bool hotReset = false;

    if (!buttonHeld) {
        if (g_discErrorOccurred && !g_discErrorPending) {
            if (RsMicroTimer() - g_discErrorLastTime <= 8000000) {
                hotReset = true;
            } else {
                g_discErrorOccurred = FALSE;
            }
        } else {
            g_discErrorLastTime = RsMicroTimer();
        }

        if (g_resetButtonPressed != 0) {
            static u8 blackedOut = 0;

            if (blackedOut == 0) {
                VISetBlack(GX_TRUE);
                VIFlush();
                VISetNextFrameBuffer(VIGetNextFrameBuffer());
                VIFlush();
                VIWaitForRetrace();
                Vibration::Manager::Instance()->StopAll();
                PADControlAllMotors(s_stopAllMotors);
                if (AudioManager::Instance()->m_audio) {
                    AudioManager::Instance()->StopAllSerif();
                }
                blackedOut = 1;
                g_gameState.frameTime.frameInterval = 0;
            }
            if (!deferReset && CARDGetResultCode(0) != CARD_RESULT_BUSY) {
                if (AudioManager::Instance()->m_audio) {
                    FinalizeMovieSystem();
                    AudioManager::Instance()->DestroyADXTask();
                    AudioManager::Instance()->ReleaseCommonSE();
                    AudioManager::Instance()->Finalize();
                    OSYieldThread();
                    if (GetDiscErrorThreadQueue()) {
                        OSResetSystem(OS_RESET_HOTRESET, 0, FALSE);
                    }
                    if (TaskManager::Instance()->GetTaskRoot(TaskRoot::System)) {
                        TaskManager::Instance()->ResetScene();
                    }
                }
                if (!hotReset) {
                    OSResetSystem(OS_RESET_RESTART, 0, FALSE);
                } else {
                    OSResetSystem(OS_RESET_HOTRESET, 0, FALSE);
                }
            }
        }
    } else {
        g_resetButtonPressed = 1;
    }
}

void ResetPreRetraceCallback(u32 retraceCount) {
    if (OSGetResetButtonState()) {
        g_resetButtonPressed = 1;
    }
    if (g_prevPreRetraceCallback) {
        g_prevPreRetraceCallback(retraceCount);
    }
}

void InstallResetPreRetraceCallback(void) {
    g_prevPreRetraceCallback = VISetPreRetraceCallback(ResetPreRetraceCallback);
}

OSThreadQueue *GetDiscErrorThreadQueue(void) {
    OSThreadQueue *queue = 0;

    if (g_discErrorActive != FALSE) {
        queue = &g_discErrorWaitQueue;
    }
    return queue;
}
