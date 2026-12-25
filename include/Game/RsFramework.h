#ifndef GAME_RSFRAMEWORK_H
#define GAME_RSFRAMEWORK_H

#include <dolphin/types.h>

#include "rw/rtcharset.h"
#include "rw/rwcore.h"
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The program's framework (Game/RsFramework.cpp; file name inferred). main (Game/gcn.c) sends
 * events to RsEventHandler, which offers each one to the console's handler (PsEventHandler,
 * Game/gcn.h) and then to the application's (AppEventHandler, Game/main.h), and does the default
 * action of some events that neither has handled. It seems to come from an example program of
 * RenderWare: the application still calls itself "RW3 Static Geometry Construction Example".
 *
 * Sonic Heroes has the same framework. The names of the functions and of RsGlobal are from an
 * unstripped PS2 binary of that game unless a comment calls them inferred. The names of the types,
 * enumerators, members and parameters are inferred. */

/* The events: who sends them, and what happens. A default action is a function of
 * Game/RsFramework.cpp. The PS2 release of this game (SLUS-21261) tests the events and the results
 * below as single bytes, which its compiler does with enumerations. */
typedef enum RsEvent {
    /* main after the start, with an RwRect of the video mode's size. The application accepts it and
     * does nothing. */
    RS_EVENT_SCREEN_RECT = 0x00,
    /* main after the start, with each argument of the command line. The default action,
     * rsCommandLine, passes the argument on with RS_EVENT_ARGUMENT, which nothing handles. */
    RS_EVENT_COMMAND_LINE = 0x01,
    RS_EVENT_ARGUMENT = 0x02,
    /* RsRwInitialize. The default action is RsSetDebug. */
    RS_EVENT_SET_DEBUG = 0x03,
    /* RsRwInitialize between attaching the plugins and RwEngineOpen. The application accepts it and
     * does nothing. */
    RS_EVENT_BEFORE_ENGINE_OPEN = 0x04,
    /* Sent before every RwEngineOpen. The application attaches RenderWare's plugins. */
    RS_EVENT_ATTACH_PLUGINS = 0x09,
    /* RsRwInitialize after RwEngineStart. The default action is RsRegisterImageLoader. */
    RS_EVENT_REGISTER_IMAGE_LOADER = 0x0A,
    /* main, with the display for RsRwInitialize, and after its loop. The default actions are
     * RsRwInitialize and RsRwTerminate; the application handles both events and calls these
     * functions itself. */
    RS_EVENT_RW_INITIALIZE = 0x0D,
    RS_EVENT_RW_TERMINATE = 0x0E,
    /* RsRwInitialize between RwEngineOpen and RwEngineStart. The default action is
     * RsSelectDevice. */
    RS_EVENT_SELECT_DEVICE = 0x0F,
    /* The first and the last event of main. The default actions are RsInitialize, which the
     * application calls itself, and RsTerminate. */
    RS_EVENT_INITIALIZE = 0x10,
    RS_EVENT_TERMINATE = 0x11,
    /* main until RsGlobal.quit is set. The application runs one frame of the game. */
    RS_EVENT_FRAME = 0x12,
    /* For the keyboard's handler, with an RsKeyData. The PS2 release's main sends the first and
     * then the second for each character that it reads. */
    RS_EVENT_KEY_DOWN = 0x13,
    RS_EVENT_KEY_UP = 0x14,
    /* RsEventHandler sets RsGlobal.quit. */
    RS_EVENT_QUIT = 0x15,
    /* main before RenderWare starts, with each argument of the command line. The default action is
     * rsPreInitCommandLine. */
    RS_EVENT_PRE_INIT_COMMAND_LINE = 0x1C,
    /* RsRwInitialize, with the RwMemoryFunctions that the console's handler fills in. */
    RS_EVENT_GET_MEMORY_FUNCTIONS = 0x1E
} RsEvent;

typedef enum RsEventResult {
    RS_EVENT_FAILED = 0,
    RS_EVENT_HANDLED = 1,
    RS_EVENT_NOT_HANDLED = 2
} RsEventResult;

/* The data of the two key events. The PS2 release's main stores -1 and the character that it has
 * read, RsErrorMessage 0xFF in both members. */
typedef struct RsKeyData {
    /* 0x0 */ RwInt32 field_0x0;
    /* 0x4 */ RwInt32 character;
} RsKeyData;
CHECK_SIZEOF(RsKeyData, 0x8);

/* Handles an event of an input device. */
typedef RsEventResult (*RsInputHandler)(RsEvent event, void *param);

/* The kinds of input device. Nothing uses the devices of the last two kinds. */
typedef enum RsInputKind {
    RS_INPUT_KEYBOARD = 0,
    RS_INPUT_KIND_1 = 1,
    RS_INPUT_KIND_2 = 2
} RsInputKind;

typedef struct RsInput {
    /* 0x0 */ RsInputKind kind;
    /* 0x4 */ RwBool used; /* the handler is only called while this is set */
    /* 0x8 */ RsInputHandler handler;
} RsInput;
CHECK_SIZEOF(RsInput, 0xC);

/* The state of the program. */
typedef struct RsGlobalData {
    /* 0x00 */ const RwChar *appName;
    /* 0x04 */ RwInt32 width; /* the size of the video mode in pixels */
    /* 0x08 */ RwInt32 height;
    /* 0x0C */ RwBool quit;
    /* 0x10 */ RwInt32 field_0x10; /* nothing uses it */
    /* 0x14 */ RsInput keyboard;
    /* 0x20 */ RsInput field_0x20;
    /* 0x2C */ RsInput field_0x2C;
} RsGlobalData;
CHECK_SIZEOF(RsGlobalData, 0x38);

extern RsGlobalData RsGlobal;

/* Handles event as described above. Returns the first result that is not RS_EVENT_NOT_HANDLED, or
 * RS_EVENT_NOT_HANDLED when nothing has handled the event. */
RsEventResult RsEventHandler(RsEvent event, void *param);
/* Passes event to the keyboard's handler while RsGlobal.keyboard is used. */
RsEventResult RsKeyboardEventHandler(RsEvent event, void *param);

/* Sets RsGlobal to its defaults (the name "RenderWare Application", the size 0 and no input device
 * in use) and returns psInitialize's result. */
RwBool RsInitialize(void);
/* Ends the program with psTerminate. */
void RsTerminate(void);

/* Starts RenderWare on displayID, an RwGameCubeDeviceConfig, with the file system of the disc and
 * the charset toolkit, initialises the pads and lets the player choose the picture mode. Returns
 * FALSE when a step fails, after closing what it had opened. */
RwBool RsRwInitialize(void *displayID);
/* Closes the charset toolkit, destroys every texture dictionary, closes the file systems, and
 * stops, closes and terminates RenderWare. */
void RsRwTerminate(void);

/* Selects the video mode with psSelectDevice: the default one, unless rsPreInitCommandLine has
 * found the argument "-vms". */
RwBool RsSelectDevice(void);
/* Does nothing and returns TRUE. */
RwBool RsRegisterImageLoader(void);

/* Returns a copy of path in memory from RenderWare's allocator, or null when the allocation fails.
 * The copy skips a leading '.', then '/', then '\', then ':' (each at most once, in that order) and
 * has every '\' and ':' it still contains replaced by '/'. */
RwChar *RsPathnameCreate(const RwChar *path);
/* Frees a copy that RsPathnameCreate has returned (nothing when path is null). */
void RsPathnameDestroy(RwChar *path);

/* Shows the camera's picture on the screen. */
void RsCameraShowRaster(RwCamera *camera);

/* Reports an error: passes message to psErrorMessage, which does nothing, and sends
 * RS_EVENT_KEY_UP and RS_EVENT_KEY_DOWN to the keyboard. */
void RsErrorMessage(const RwChar *message);

/* Returns the time in microseconds. The name is inferred from psMicroTimer and from RsTimer, which
 * stands beside this function in the PS2 release (0x28EA30, this one 0x28EA20) and returns
 * milliseconds. */
s64 RsMicroTimer(void);

/* Opens a file with RwFopen (name inferred). */
void *RsFopen(const RwChar *name, const RwChar *access);

/* Draws str at a column and a row, counted in characters. Flag bits: 1/2 add an inset of 5 columns
 * on the left/right, 4/8 one of 2 or 5 rows at the top/bottom, and an axis without a flag (flags 0,
 * 1, 2 vertically; 0, 4, 8 horizontally) is centred. */
void RsCharsetPrint(RtCharset *charset, const RwChar *str, RwInt32 col, RwInt32 row, RwInt32 flags);

#ifdef __cplusplus
}
#endif

#endif
