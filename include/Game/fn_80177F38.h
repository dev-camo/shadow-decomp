#ifndef GAME_FN_80177F38_H
#define GAME_FN_80177F38_H

#include <dolphin/types.h>

/* Placeholder names and parameter types; the behaviour comes from the bodies. fn_80177F38 returns
 * a function-local static object, constructing it and registering its destructor on the first
 * call. fn_8034B390 takes that object and passes the first word of each 8-byte entry of its list
 * at 0xC to fn_8034C708 (the disc error screen and the reset handling call it before they stop
 * the game). */
#ifdef __cplusplus
extern "C" {
#endif
void *fn_80177F38(void);
void fn_8034B390(void *arg0);
#ifdef __cplusplus
}
#endif

#endif
