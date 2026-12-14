#ifndef GAME_GCN_H
#define GAME_GCN_H

#include <dolphin/types.h>

#include "rw/rtcharset.h"
#include "rw/rwcore.h"

#ifdef __cplusplus
extern "C" {
#endif

int fn_80050EBC(int command, void *payload);
int fn_80050F00(int arg);
void fn_80050F08(void);
int fn_80050F3C(void);
int fn_80051144(void);
int fn_8005114C(void);
void fn_800511D8(char *path);
char *fn_80051218(const char *path);
s64 fn_80051328(void);
u32 fn_80051374(void);
void fn_800513B4(RwCamera *camera);
void fn_800513DC(void);
void *fn_800513E0(const RwChar *name, const RwChar *access);
void fn_80051400(RtCharset *charset, const RwChar *str, int col, int row, int flags);

#ifdef __cplusplus
}
#endif

#endif
