/* RenderWare plugin registries: registering plugins' data in objects of a type, and its
 * construction, destruction and copying. */
#include "rw/rwcore.h"

static RwFreeList lbl_805E2AD0; /* the free list of registry entries */

static RwInt32 lbl_805EDEC0 = 64; /* registry entries per free list block */
static RwInt32 lbl_805EDEC4 = 1;  /* free list blocks to preallocate */

static RwFreeList *lbl_805F1590; /* the free list of registry entries, while open */
static RwUInt32 lbl_805F158C;    /* the registries in lbl_805F1588 */

/* With a replaced free list allocator, the registries plugins were added to, so that closing can
 * empty them */
static RwPluginRegistry **lbl_805F1588;

RwBool fn_80481B98(void) {
    lbl_805F1590 = fn_8047FC04(sizeof(RwPluginRegEntry), lbl_805EDEC0, 4, lbl_805EDEC4,
                               &lbl_805E2AD0, rwMEMHINTDUR_GLOBAL);
    if (lbl_805F1590 == NULL) {
        return FALSE;
    }
    lbl_805F158C = 0;
    return TRUE;
}

/* Frees a registry entry, after emptying its registry */
static void fn_80481BF4(void *mem, void *data) {
    RwPluginRegEntry *entry = (RwPluginRegEntry *)mem;
    RwPluginRegistry *registry = entry->parentRegistry;

    if (registry->firstRegEntry != NULL) {
        registry->sizeOfStruct = registry->origSizeOfStruct;
        entry->parentRegistry->firstRegEntry = NULL;
        entry->parentRegistry->lastRegEntry = NULL;
    }
    RwFreeListFree((RwFreeList *)data, entry);
}

/* Frees all registry entries and empties the registries */
RwBool fn_80481C58(void) {
    if (lbl_805F1590 != NULL) {
        fn_804800DC(lbl_805F1590, fn_80481BF4, lbl_805F1590);

        if (lbl_805F15B4->rwfreelistalloc != fn_8047FDB0) {
            RwUInt32 i;

            for (i = 0; i < lbl_805F158C; i++) {
                RwPluginRegistry *registry = NULL;
                RwPluginRegEntry *entry = lbl_805F1588[i]->firstRegEntry;

                if (entry != NULL) {
                    registry = entry->parentRegistry;
                }
                while (entry != NULL) {
                    RwPluginRegEntry *next = entry->nextRegEntry;

                    /* The original passes no free list */
                    RwFreeListFree(NULL, entry);
                    entry = next;
                }
                if (registry != NULL && registry->firstRegEntry != NULL) {
                    registry->sizeOfStruct = registry->origSizeOfStruct;
                    registry->firstRegEntry = NULL;
                    registry->lastRegEntry = NULL;
                }
            }
            if (lbl_805F1588 != NULL) {
                RwFree(lbl_805F1588);
                lbl_805F1588 = NULL;
            }
        }

        fn_8047FCDC(lbl_805F1590);
        lbl_805F1590 = NULL;
    }
    return TRUE;
}

/* The default construct, destruct and copy callbacks, which do nothing */
static void *fn_80481D8C(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

static void *fn_80481D90(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

static void *fn_80481D94(void *dst, const void *src, RwInt32 offset, RwInt32 size) {
    return dst;
}

RwInt32 fn_80481D98(RwPluginRegistry *registry, RwUInt32 pluginID) {
    RwPluginRegEntry *entry;

    for (entry = registry->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID) {
            return entry->offset;
        }
    }
    return -1;
}

/* Registers a plugin of size bytes in the registry's objects */
RwInt32 fn_80481DC8(RwPluginRegistry *registry, RwInt32 size, RwUInt32 pluginID,
                    RwPluginObjectConstructor constructor, RwPluginObjectDestructor destructor,
                    RwPluginObjectCopy copy) {
    RwPluginRegEntry *entry;
    RwInt32 newSize;

    if (lbl_805F1590 == NULL) {
        return -1;
    }
    if (fn_80485D64()) {
        RWERRORCORE((E_RW_PLUGININIT));
        return -1;
    }

    /* With a replaced free list allocator, closing must find the registry */
    if (lbl_805F15B4->rwfreelistalloc != fn_8047FDB0) {
        RwUInt32 i;

        for (i = 0; i < lbl_805F158C; i++) {
            if (registry == lbl_805F1588[i]) {
                break;
            }
        }
        if (lbl_805F158C == i) {
            RwPluginRegistry **registries =
                RwMalloc((lbl_805F158C + 1) * sizeof(RwPluginRegistry *), rwMEMHINTDUR_GLOBAL);
            RwUInt32 j = 0;

            if (lbl_805F1588 != NULL) {
                for (; j < lbl_805F158C; j++) {
                    registries[j] = lbl_805F1588[j];
                }
                RwFree(lbl_805F1588);
                lbl_805F1588 = NULL;
            }
            registries[j] = registry;
            lbl_805F158C++;
            lbl_805F1588 = registries;
        }
    }

    for (entry = registry->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID) {
            RWERRORCORE((E_RW_PLUGININIT));
            return entry->offset;
        }
    }

    newSize = registry->sizeOfStruct + ((size + 3) & ~3);

    if (registry->maxSizeOfStruct != 0 && newSize > registry->maxSizeOfStruct) {
        return -1;
    }
    entry = RwFreeListAlloc(lbl_805F1590, rwMEMHINTDUR_GLOBAL);
    if (entry != NULL) {
        entry->offset = registry->sizeOfStruct;
        registry->sizeOfStruct = newSize;
        entry->size = size;
        entry->pluginID = pluginID;
        entry->readCB = NULL;
        entry->writeCB = NULL;
        entry->getSizeCB = NULL;
        entry->alwaysCB = NULL;
        entry->rightsCB = NULL;
        entry->constructCB = constructor != NULL ? constructor : fn_80481D8C;
        entry->destructCB = destructor != NULL ? destructor : fn_80481D90;
        entry->copyCB = copy != NULL ? copy : fn_80481D94;
        entry->errStrCB = NULL;
        entry->nextRegEntry = NULL;
        entry->prevRegEntry = NULL;
        entry->parentRegistry = registry;
        if (registry->firstRegEntry == NULL) {
            registry->firstRegEntry = entry;
            registry->lastRegEntry = entry;
        } else {
            registry->lastRegEntry->nextRegEntry = entry;
            entry->prevRegEntry = registry->lastRegEntry;
            registry->lastRegEntry = entry;
        }
        return entry->offset;
    }
    return -1;
}

/* Constructs the plugins' data in an object; when one fails, the ones before it are destructed */
RwPluginRegistry *fn_8048209C(const RwPluginRegistry *registry, void *object) {
    RwPluginRegEntry *entry = registry->firstRegEntry;

    while (entry != NULL) {
        if (!entry->constructCB(object, entry->offset, entry->size)) {
            RwPluginRegEntry *constructed;

            for (constructed = entry->prevRegEntry; constructed != NULL;
                 constructed = constructed->prevRegEntry) {
                constructed->destructCB(object, constructed->offset, constructed->size);
            }
            return NULL;
        }
        entry = entry->nextRegEntry;
    }
    return (RwPluginRegistry *)registry;
}

/* Destructs the plugins' data, last registered first */
RwPluginRegistry *fn_80482144(const RwPluginRegistry *registry, void *object) {
    RwPluginRegEntry *entry = registry->lastRegEntry;

    while (entry != NULL) {
        entry->destructCB(object, entry->offset, entry->size);
        entry = entry->prevRegEntry;
    }
    return (RwPluginRegistry *)registry;
}

RwPluginRegistry *fn_804821B0(const RwPluginRegistry *registry, void *dst, const void *src) {
    RwPluginRegEntry *entry = registry->firstRegEntry;

    while (entry != NULL) {
        entry->copyCB(dst, src, entry->offset, entry->size);
        entry = entry->nextRegEntry;
    }
    return (RwPluginRegistry *)registry;
}
