/* RenderWare colors: the color module, which only counts its instances. */
#include "rw/rwcore.h"

static RwModuleInfo lbl_805F1550; /* a module that only counts its instances (inferred) */

void *fn_8047DB10(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805F1550.numInstances++;
    return instance;
}

void *fn_8047DB24(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805F1550.numInstances--;
    return instance;
}
