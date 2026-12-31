/* The application: its handler for the events of the framework, the functions that start and end
 * RenderWare and the game, and the out-of-line copies of the debug listener's functions (USA
 * (GUPE8P) 0x80048E90..0x8004924C).
 *
 * The names of the functions and variables, and the functions' order, are from an unstripped PS2
 * binary of Sonic Heroes, which has the same five functions. The file name is from there, too: the
 * variable next to charSet_Debug is in the unnamed namespace of main.cpp.
 *
 * The compiler expands the static functions into AppEventHandler except Initialize, which stays out
 * of line because it calls the inline GetDefaultDebugListener (at level 1 a function that calls an
 * inline function is not expanded). The link drops the copies of the others. The E3 2005 prototype
 * (G9SJ8P) has the handler at 0x8005F93C with Initialize, GetDefaultDebugListener and the
 * listener's construction expanded into it. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/System/main.h"
#include "Game/Debug/DefaultDebugListener.h"
#include "Game/Common/GameSystem.h"
#include "Game/System/RpAtomicMCC.h"
#include "Game/System/RsFramework.h"
#include "rw/rpcollis.h"
#include "rw/rpdmorph.h"
#include "rw/rphanim.h"
#include "rw/rpmatfx.h"
#include "rw/rpptank.h"
#include "rw/rpskin.h"
#include "rw/rpusrdat.h"
#include "rw/rpuvanim.h"
#include "rw/rpworld.h"
#include "rw/rtcharset.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>

RtCharset *charSet_Debug;

/* The colours of charSet_Debug's characters and of their background. */
static const RwRGBA ForegroundColor = {200, 200, 200, 255};
static const RwRGBA BackgroundColor = {64, 64, 64, 0};

/* Runs RsInitialize, sets the size of the screen to 640 x 480 where RsInitialize has left it at 0,
 * names the application and creates the debug listener. Returns FALSE when RsInitialize fails. */
static RwBool Initialize(void) {
    if (RsInitialize()) {
        if (RsGlobal.width == 0) {
            RsGlobal.width = 640;
        }
        if (RsGlobal.height == 0) {
            RsGlobal.height = 480;
        }
        RsGlobal.appName = "RW3 Static Geometry Construction Example";
        GetDefaultDebugListener();
        return TRUE;
    }
    return FALSE;
}

/* Starts RenderWare on displayID (see RsRwInitialize), creates the debug charset and sets the game
 * up. Returns FALSE when one of the steps fails. */
static RwBool Initialize3D(void *displayID) {
    if (!RsRwInitialize(displayID)) {
        RsErrorMessage("Error initializing RenderWare.");
        return FALSE;
    }

    charSet_Debug = RtCharsetCreate(&ForegroundColor, &BackgroundColor);
    if (!charSet_Debug) {
        RsErrorMessage("Cannot create raster charset.");
        return FALSE;
    }

    if (!InitializeGame()) {
        return FALSE;
    }

    return TRUE;
}

/* Shuts the game's systems down, destroys the debug charset and closes RenderWare. */
static void Terminate3D(void) {
    if (FinalizeGame()) {
        if (charSet_Debug) {
            RwRasterDestroy(charSet_Debug);
        }
        RsRwTerminate();
    }
}

/* Attaches the plugins of RenderWare and the game's own one (RpAtomicMCC). Returns FALSE at the
 * first that fails. */
static RwBool AttachPlugins(void) {
    if (!RpWorldPluginAttach()) {
        return FALSE;
    }
    if (!RpCollisionPluginAttach()) {
        return FALSE;
    }
    if (!RpHAnimPluginAttach()) {
        return FALSE;
    }
    if (!RpSkinPluginAttach()) {
        return FALSE;
    }
    if (!RpAtomicMCCPluginAttach()) {
        return FALSE;
    }
    if (!RpMatFXPluginAttach()) {
        return FALSE;
    }
    if (!RpUVAnimPluginAttach()) {
        return FALSE;
    }
    if (!RpDMorphPluginAttach()) {
        return FALSE;
    }
    if (!RpUserDataPluginAttach()) {
        return FALSE;
    }
    if (!RpPTankPluginAttach()) {
        return FALSE;
    }
    return TRUE;
}

/* The cases are in the order of their code. */
RsEventResult AppEventHandler(RsEvent event, void *param) {
    switch (event) {
    case RS_EVENT_INITIALIZE:
        return Initialize() ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
    case RS_EVENT_SCREEN_RECT:
        return RS_EVENT_HANDLED;
    case RS_EVENT_RW_INITIALIZE:
        return Initialize3D(param) ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
    case RS_EVENT_RW_TERMINATE:
        Terminate3D();
        return RS_EVENT_HANDLED;
    case RS_EVENT_ATTACH_PLUGINS:
        return AttachPlugins() ? RS_EVENT_HANDLED : RS_EVENT_FAILED;
    case RS_EVENT_BEFORE_ENGINE_OPEN:
        return RS_EVENT_HANDLED;
    case RS_EVENT_FRAME:
        if (!UpdateGame()) {
            RsGlobal.quit = TRUE;
        }
        return RS_EVENT_HANDLED;
    }
    return RS_EVENT_NOT_HANDLED;
}
