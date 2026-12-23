/* RenderWare colors: the color module, which only counts its instances. */
#include "rw/rwcore.h"

static RwModuleInfo colorModule; /* a module that only counts its instances */

void *_rwColorOpen(void *instance, RwInt32 offset, RwInt32 size) {
    colorModule.numInstances++;
    return instance;
}

void *_rwColorClose(void *instance, RwInt32 offset, RwInt32 size) {
    colorModule.numInstances--;
    return instance;
}
