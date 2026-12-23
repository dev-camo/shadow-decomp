/* RenderWare delta morph plugin (plugin ID 0x122), engine part: the engine plugin, which sets up the
 * plugin's pipelines while an engine instance is open, and the attachment of the whole plugin. */
#include "rw/rpdmorph.h"
#include "layout_check.h"

/* The plugin's engine globals (inferred) */
typedef struct DMorphEngineGlobals {
    /* 0x0 */ RwInt32 field_0x0;
    /* 0x4 */ RwInt32 numInstances; /* the open engine instances */
} DMorphEngineGlobals;
CHECK_SIZEOF(DMorphEngineGlobals, 0x8);

DMorphEngineGlobals rpDMorphModule = {0, 0};

/* engine plugin constructor: creates the pipelines for the first instance */
static void *DMorphOpen(void *instance, RwInt32 offset, RwInt32 size) {
    if (rpDMorphModule.numInstances == 0) {
        fn_80445C38(1);
    }
    rpDMorphModule.numInstances++;
    return instance;
}

/* engine plugin destructor: destroys the pipelines with the last instance */
static void *DMorphClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (--rpDMorphModule.numInstances == 0) {
        fn_80445C9C();
    }
    return instance;
}

/* Attaches the delta morph plugin to the engine, geometries and atomics */
RwBool RpDMorphPluginAttach(void) {
    if (RwEngineRegisterPlugin(0, rpID_DMORPHPLUGIN, DMorphOpen, DMorphClose) < 0) {
        return FALSE;
    }
    if (_rpDMorphGeometryPluginAttach() == FALSE) {
        return FALSE;
    }
    return _rpDMorphAtomicPluginAttach() != 0;
}
