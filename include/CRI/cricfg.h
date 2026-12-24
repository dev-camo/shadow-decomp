#ifndef CRI_CRICFG_H
#define CRI_CRICFG_H

/* CRI CFG (cfg_lib.c): named settings that the other libraries read. */

#include "CRI/cri_xpt.h"

#ifdef __cplusplus
extern "C" {
#endif

Sint32 CRICFG_Read(const Char8 *name, Sint32 *value);

#ifdef __cplusplus
}
#endif

#endif
