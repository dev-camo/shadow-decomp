#ifndef GAME_SYSTEM_GCN_H
#define GAME_SYSTEM_GCN_H

#include <dolphin/types.h>

#include "Game/System/RsFramework.h"
#include "rw/rwcore.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The part of the framework that belongs to the console (gcn.c). RsFramework.cpp calls
 * these functions, and the game itself some of them. The names are from an unstripped PS2 binary of
 * Sonic Heroes, whose own console file has functions of the same names; the names of the parameters
 * are inferred. */

/* Handles the events that need the console. Here that is only RS_EVENT_GET_MEMORY_FUNCTIONS, for
 * which it returns RS_EVENT_FAILED when the memory functions cannot be set up. Returns
 * RS_EVENT_NOT_HANDLED otherwise. */
RsEventResult PsEventHandler(RsEvent event, void *param);

/* Lets the player choose the video mode unless useDefault is set. This version has no choice and
 * always returns TRUE. */
RwBool psSelectDevice(RwBool useDefault);
/* Starts the console's libraries and picks the render mode for the TV format. */
RwBool psInitialize(void);
/* Stops the program. */
void psTerminate(void);
/* Does nothing and returns TRUE. */
RwBool psNativeTextureSupport(void);
/* Registers the file system of the disc as the default one. Returns FALSE when that fails. */
RwBool psInstallFileSystem(void);

/* The work of RsPathnameCreate and RsPathnameDestroy. */
RwChar *psPathnameCreate(const RwChar *path);
void psPathnameDestroy(RwChar *path);

/* The time since the console's clock started, in microseconds and in milliseconds. */
s64 psMicroTimer(void);
u32 psTimer(void);

void psCameraShowRaster(RwCamera *camera);
/* Does nothing. The North American Xbox release prints the message (0x115D0). */
void psErrorMessage(const RwChar *message);

#ifdef __cplusplus
}
#endif

#endif
