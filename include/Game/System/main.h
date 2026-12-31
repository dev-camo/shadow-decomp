#ifndef GAME_SYSTEM_MAIN_H
#define GAME_SYSTEM_MAIN_H

#include "Game/System/RsFramework.h"
#include "rw/rtcharset.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The raster charset for debug texts (RsCharsetPrint). It exists while RenderWare runs. */
extern RtCharset *charSet_Debug;

/* The application's handler for the events of the framework. RsEventHandler passes each event to it
 * before its own cases. Returns RS_EVENT_FAILED when a step fails and RS_EVENT_NOT_HANDLED for the
 * events that it leaves to RsEventHandler. */
RsEventResult AppEventHandler(RsEvent event, void *param);

#ifdef __cplusplus
}
#endif

#endif
