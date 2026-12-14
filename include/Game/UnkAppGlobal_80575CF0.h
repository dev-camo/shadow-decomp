#ifndef GAME_UNK_APP_GLOBAL_80575CF0_H
#define GAME_UNK_APP_GLOBAL_80575CF0_H

#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Input device slot inside UnkAppGlobal_80575CF0 (placeholder struct name; deviceType and used are
 * inferred from the 0/1/2 init stores and nonzero guard in fn_80051A10). */
typedef struct UnkInputDevice_80051528 {
    /* 0x00 */ int deviceType;
    /* 0x04 */ int used;
    /* 0x08 */ int (*eventHandler)(int command, void *payload);
} UnkInputDevice_80051528;
CHECK_SIZEOF(UnkInputDevice_80051528, 0xC);

/* Global application skeleton state (placeholder name; USA (GUPE8P) 0x80575CF0). appName receives
 * "RenderWare Application"; field_0x04 and field_0x08 receive the current video mode's width and
 * height in main; quit is inferred from command 0x15 setting it to 1 and main's loop terminating
 * on it; field_0x14/0x20/0x2C are initialized with deviceType 0, 1 and 2. */
typedef struct UnkAppGlobal_80575CF0 {
    /* 0x00 */ const char *appName;
    /* 0x04 */ int field_0x04;
    /* 0x08 */ int field_0x08;
    /* 0x0C */ int quit; /* name inferred */
    /* 0x10 */ int field_0x10;
    /* 0x14 */ UnkInputDevice_80051528 field_0x14;
    /* 0x20 */ UnkInputDevice_80051528 field_0x20;
    /* 0x2C */ UnkInputDevice_80051528 field_0x2C;
} UnkAppGlobal_80575CF0;
CHECK_SIZEOF(UnkAppGlobal_80575CF0, 0x38);

extern UnkAppGlobal_80575CF0 lbl_80575CF0;

#ifdef __cplusplus
}
#endif

#endif
