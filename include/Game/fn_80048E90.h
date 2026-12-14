#ifndef GAME_FN_80048E90_H
#define GAME_FN_80048E90_H

#include "rw/rtcharset.h"

#ifdef __cplusplus
extern "C" {
#endif

/* The raster charset that fn_80048E90 creates when RenderWare starts and destroys when it closes
 * (USA (GUPE8P) .sbss 0x805EE170; name unknown). */
extern RtCharset *lbl_805EE170;

/* Handles the application's events before fn_80051850's own cases (placeholder name; behaviour
 * from its body). It returns 1 when it handled command, 0 when handling it failed and 2 for the
 * commands it leaves to fn_80051850. */
int fn_80048E90(int command, void *payload);

#ifdef __cplusplus
}
#endif

#endif
