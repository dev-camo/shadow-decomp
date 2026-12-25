/* The application's handler for the start-up, shut-down and frame commands, with the out-of-line
 * copies of the debug listener's functions (USA (GUPE8P) 0x80048E90..0x8004924C; original file
 * name unknown). fn_80051850 passes each command here before its own cases.
 *
 * The compiler expands the static helpers into fn_80048E90 except InitializeApplication, which
 * stays out of line because it calls the inline fn_80049108 (at level 1 a function that calls an
 * inline function is not expanded). The two expanded helpers are still emitted after the other
 * functions, and the link drops them. The E3 2005 prototype (G9SJ8P) has the same handler at
 * 0x8005F93C with InitializeApplication, fn_80049108 and the listener's construction expanded into
 * it. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/fn_80048E90.h"
#include "Game/DefaultDebugListener.h"
#include "Game/GameSystem.h"
#include "Game/UnkAppGlobal_80575CF0.h"
#include "Game/RpAtomicMCC.h"
#include "Game/fn_80051528.h"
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

RtCharset *lbl_805EE170;

/* The colours of the charset's characters and of their background (names inferred from
 * RtCharsetCreate's parameters). */
static const RwRGBA s_charsetForeground = {200, 200, 200, 255};
static const RwRGBA s_charsetBackground = {64, 64, 64, 0};

/* Attaches the RenderWare plugins in this order: world, collision, hierarchical animation,
 * skinning, the game's own plugin (RpAtomicMCC), material effects, UV animation, delta morphing,
 * user data and particle tanks. Returns FALSE at the first that fails (name inferred). */
static RwBool AttachRenderWarePlugins(void) {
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

/* Starts RenderWare on displayID with fn_80051598, creates the raster charset and sets the game up
 * with fn_801E2234. Returns FALSE after the first step that fails, reporting the first two
 * failures with fn_80051A10 (name inferred from the first message). */
static RwBool InitializeRenderWare(void *displayID) {
    if (!fn_80051598(displayID)) {
        fn_80051A10("Error initializing RenderWare.");
        return FALSE;
    }

    lbl_805EE170 = RtCharsetCreate(&s_charsetForeground, &s_charsetBackground);
    if (lbl_805EE170 == NULL) {
        fn_80051A10("Cannot create raster charset.");
        return FALSE;
    }

    if (!fn_801E2234()) {
        return FALSE;
    }

    return TRUE;
}

/* Runs the default start-up (fn_80051528); when it succeeds, sets the screen width and height
 * (field_0x04 and field_0x08) to 640 and 480 where they are still 0, names the application and
 * creates the debug listener. Returns FALSE when the default start-up fails (name inferred). */
static RwBool InitializeApplication(void) {
    if (fn_80051528()) {
        if (lbl_80575CF0.field_0x04 == 0) {
            lbl_80575CF0.field_0x04 = 640;
        }
        if (lbl_80575CF0.field_0x08 == 0) {
            lbl_80575CF0.field_0x08 = 480;
        }
        lbl_80575CF0.appName = "RW3 Static Geometry Construction Example";
        fn_80049108();
        return TRUE;
    }
    return FALSE;
}

/* The cases are in the order of their code. Command 0x0E shuts down: once fn_801E21E4 has shut the
 * game's systems down, it destroys the charset and closes RenderWare with fn_800517A0. Command
 * 0x12 runs a frame with fn_801E1EB8 and sets quit when that returns false. Commands 0x00 and
 * 0x04 need nothing more. */
int fn_80048E90(int command, void *payload) {
    switch (command) {
    case 0x10:
        return InitializeApplication() ? 1 : 0;
    case 0x00:
        return 1;
    case 0x0D:
        return InitializeRenderWare(payload) ? 1 : 0;
    case 0x0E:
        if (fn_801E21E4()) {
            if (lbl_805EE170 != NULL) {
                RwRasterDestroy(lbl_805EE170);
            }
            fn_800517A0();
        }
        return 1;
    case 0x09:
        return AttachRenderWarePlugins() ? 1 : 0;
    case 0x04:
        return 1;
    case 0x12:
        if (!fn_801E1EB8()) {
            lbl_80575CF0.quit = 1;
        }
        return 1;
    }
    return 2;
}
