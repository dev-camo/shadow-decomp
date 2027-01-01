/* The attributes that the game's models carry as user data of their geometries, under the names
 * "ATTR_OBJPARM" and "ATTR_WORLDPARM". A value is the first number of the user data; that there is
 * one is not checked. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). The names of the functions are inferred, and so is that of the file, from
 * the contents and the link order: most files of this folder are linked in alphabetical order, and
 * this one stands between GadgetStageData.cpp and GadgetUtility.cpp. */
#include "Game/Gadget/GadgetUserData.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"
#include <cstring>

static const char *const s_attrObjParm = "ATTR_OBJPARM.ATTR_OBJPARM";
static const char *const s_attrWorldParm = "ATTR_WORLDPARM.ATTR_WORLDPARM";

/* The world of each WorldParm (name inferred). */
static WorldIndex s_parmWorlds[] = {
    WORLD_O, WORLD_O, WORLD_OW, WORLD_OL, WORLD_OS, WORLD_D, WORLD_AF,
    WORLD_A, WORLD_K, WORLD_G,  WORLD_GL, WORLD_M,  WORLD_N, WORLD_N,
};

/* What ApplyClumpObjParm does for one atomic. */
static RpAtomic *ApplyAtomicObjParm(RpAtomic *atomic, void *) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry) {
        RwInt32 count = RpGeometryGetUserDataArrayCount(geometry);
        for (RwInt32 i = 0; i < count; ++i) {
            RpUserDataArray *array = RpGeometryGetUserDataArray(geometry, i);
            if (array && fn_80452C80(array) == rpINTUSERDATA &&
                strcmp(RpUserDataArrayGetName(array), s_attrObjParm) == 0) {
                RwInt32 value = fn_80452C88(array, 0);
                if (value & 1) {
                    geometry->flags &= ~rpGEOMETRYLIGHT;
                }
                return atomic;
            }
        }
    }
    return atomic;
}

void ApplyClumpObjParm(RpClump *clump) {
    RpClumpForAllAtomics(clump, ApplyAtomicObjParm, NULL);
}

/* Stores the atomic's WorldParm in *parm and ends the search with a null pointer when it has
 * one. */
static RpAtomic *GetAtomicWorldParm(RpAtomic *atomic, void *parm) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry) {
        RwInt32 count = RpGeometryGetUserDataArrayCount(geometry);
        for (RwInt32 i = 0; i < count; ++i) {
            RpUserDataArray *array = RpGeometryGetUserDataArray(geometry, i);
            if (array && fn_80452C80(array) == rpINTUSERDATA &&
                strcmp(RpUserDataArrayGetName(array), s_attrWorldParm) == 0) {
                *static_cast<WorldParm *>(parm) = static_cast<WorldParm>(fn_80452C88(array, 0));
                return NULL;
            }
        }
    }
    return atomic;
}

WorldParm GetClumpWorldParm(RpClump *clump) {
    WorldParm parm = WORLD_PARM_NONE;
    RpClumpForAllAtomics(clump, GetAtomicWorldParm, &parm);
    return parm;
}

WorldIndex GetWorldIndex(WorldParm parm) {
    return s_parmWorlds[parm];
}
