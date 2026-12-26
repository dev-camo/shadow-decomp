/* RenderWare plugin registries: registering plugins' data in objects of a type, and its
 * construction, destruction and copying. */
#include "rw/rwcore.h"

static RwFreeList toolkitRegEntriesSpace; /* the free list of registry entries */

static RwInt32 _rwPluginRegFreeListBlockSize = 64; /* registry entries per free list block */
static RwInt32 _rwPluginRegListPreallocBlocks = 1; /* free list blocks to preallocate */

static RwFreeList *toolkitRegEntries; /* the free list of registry entries, while open */
static RwUInt32 numRegToolkits;       /* the registries in toolkitNonFLRegList */

/* With a replaced free list allocator, the registries plugins were added to, so that closing can
 * empty them */
static RwPluginRegistry **toolkitNonFLRegList;

RwBool _rwPluginRegistryOpen(void) {
    toolkitRegEntries = RwFreeListCreateAndPreallocateSpace(
        sizeof(RwPluginRegEntry), _rwPluginRegFreeListBlockSize, 4, _rwPluginRegListPreallocBlocks,
        &toolkitRegEntriesSpace, rwMEMHINTDUR_GLOBAL);
    if (toolkitRegEntries == NULL) {
        return FALSE;
    }
    numRegToolkits = 0;
    return TRUE;
}

/* Frees a registry entry, after emptying its registry */
static void rwDestroyEntry(void *object, void *freelist) {
    RwPluginRegEntry *entry = (RwPluginRegEntry *)object;

    if (entry->parentRegistry->firstRegEntry != NULL) {
        entry->parentRegistry->sizeOfStruct = entry->parentRegistry->origSizeOfStruct;
        entry->parentRegistry->firstRegEntry = NULL;
        entry->parentRegistry->lastRegEntry = NULL;
    }
    RwFreeListFree((RwFreeList *)freelist, entry);
}

/* Frees all registry entries and empties the registries */
RwBool _rwPluginRegistryClose(void) {
    if (toolkitRegEntries != NULL) {
        RwFreeListForAllUsed(toolkitRegEntries, rwDestroyEntry, toolkitRegEntries);

        if (RwEngineInstance->memoryAlloc != _rwFreeListAllocReal) {
            RwUInt32 i;

            for (i = 0; i < numRegToolkits; i++) {
                RwPluginRegEntry *entry = toolkitNonFLRegList[i]->firstRegEntry;
                RwPluginRegistry *parentReg = NULL;

                if (entry != NULL) {
                    parentReg = entry->parentRegistry;
                }
                while (entry != NULL) {
                    RwPluginRegEntry *nextEntry = entry->nextRegEntry;

                    /* The original passes no free list */
                    RwFreeListFree(NULL, entry);
                    entry = nextEntry;
                }
                if (parentReg != NULL && parentReg->firstRegEntry != NULL) {
                    parentReg->sizeOfStruct = parentReg->origSizeOfStruct;
                    parentReg->firstRegEntry = NULL;
                    parentReg->lastRegEntry = NULL;
                }
            }
            if (toolkitNonFLRegList != NULL) {
                RwFree(toolkitNonFLRegList);
                toolkitNonFLRegList = NULL;
            }
        }

        RwFreeListDestroy(toolkitRegEntries);
        toolkitRegEntries = NULL;
    }
    return TRUE;
}

/* The default construct, destruct and copy callbacks, which do nothing */
static void *PluginDefaultConstructor(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

static void *PluginDefaultDestructor(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

static void *PluginDefaultCopy(void *dstObject, const void *src, RwInt32 offset, RwInt32 size) {
    return dstObject;
}

RwInt32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry *reg, RwUInt32 pluginID) {
    RwPluginRegEntry *entry;

    for (entry = reg->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID) {
            return entry->offset;
        }
    }
    return -1;
}

/* Registers a plugin of size bytes in the registry's objects */
RwInt32 _rwPluginRegistryAddPlugin(RwPluginRegistry *reg, RwInt32 size, RwUInt32 pluginID,
                                   RwPluginObjectConstructor constructCB,
                                   RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    RwPluginRegEntry *entry;
    RwInt32 newStructSize;
    const RwInt32 alignmentMask = sizeof(void *) - 1;

    if (toolkitRegEntries == NULL) {
        return -1;
    }
    if (_rwGetNumEngineInstances()) {
        RWERRORCORE((E_RW_PLUGININIT));
        return -1;
    }

    /* With a replaced free list allocator, closing must find the registry */
    if (RwEngineInstance->memoryAlloc != _rwFreeListAllocReal) {
        RwUInt32 i;

        for (i = 0; i < numRegToolkits; i++) {
            if (reg == toolkitNonFLRegList[i]) {
                break;
            }
        }
        if (numRegToolkits == i) {
            RwPluginRegistry **newRegistryList =
                RwMalloc((numRegToolkits + 1) * sizeof(RwPluginRegistry *), rwMEMHINTDUR_GLOBAL);
            RwUInt32 j = 0;

            if (toolkitNonFLRegList != NULL) {
                for (; j < numRegToolkits; j++) {
                    newRegistryList[j] = toolkitNonFLRegList[j];
                }
                RwFree(toolkitNonFLRegList);
                toolkitNonFLRegList = NULL;
            }
            newRegistryList[j] = reg;
            numRegToolkits++;
            toolkitNonFLRegList = newRegistryList;
        }
    }

    for (entry = reg->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID) {
            RWERRORCORE((E_RW_PLUGININIT));
            return entry->offset;
        }
    }

    /* Each registry starts with the size of an object containing pointers. Pad each plugin
     * so the next one can also hold a pointer. */
    newStructSize = reg->sizeOfStruct + ((size + alignmentMask) & ~alignmentMask);

    if (reg->maxSizeOfStruct != 0 && newStructSize > reg->maxSizeOfStruct) {
        return -1;
    }
    entry = RwFreeListAlloc(toolkitRegEntries, rwMEMHINTDUR_GLOBAL);
    if (entry != NULL) {
        entry->offset = reg->sizeOfStruct;
        reg->sizeOfStruct = newStructSize;
        entry->size = size;
        entry->pluginID = pluginID;
        entry->readCB = NULL;
        entry->writeCB = NULL;
        entry->getSizeCB = NULL;
        entry->alwaysCB = NULL;
        entry->rightsCB = NULL;
        entry->constructCB = constructCB != NULL ? constructCB : PluginDefaultConstructor;
        entry->destructCB = destructCB != NULL ? destructCB : PluginDefaultDestructor;
        entry->copyCB = copyCB != NULL ? copyCB : PluginDefaultCopy;
        entry->errStrCB = NULL;
        entry->nextRegEntry = NULL;
        entry->prevRegEntry = NULL;
        entry->parentRegistry = reg;
        if (reg->firstRegEntry == NULL) {
            reg->firstRegEntry = entry;
            reg->lastRegEntry = entry;
        } else {
            reg->lastRegEntry->nextRegEntry = entry;
            entry->prevRegEntry = reg->lastRegEntry;
            reg->lastRegEntry = entry;
        }
        return entry->offset;
    }
    return -1;
}

/* Constructs the plugins' data in an object; when one fails, the ones before it are destructed */
const RwPluginRegistry *_rwPluginRegistryInitObject(const RwPluginRegistry *reg, void *object) {
    RwPluginRegEntry *entry = reg->firstRegEntry;

    while (entry != NULL) {
        if (!entry->constructCB(object, entry->offset, entry->size)) {
            entry = entry->prevRegEntry;
            while (entry != NULL) {
                entry->destructCB(object, entry->offset, entry->size);
                entry = entry->prevRegEntry;
            }
            return NULL;
        }
        entry = entry->nextRegEntry;
    }
    return reg;
}

/* Destructs the plugins' data, last registered first */
const RwPluginRegistry *_rwPluginRegistryDeInitObject(const RwPluginRegistry *reg, void *object) {
    RwPluginRegEntry *entry = reg->lastRegEntry;

    while (entry != NULL) {
        const RwPluginObjectDestructor destructCB = entry->destructCB;
        RwInt32 offsetInObject = entry->offset;
        RwInt32 sizeInObject = entry->size;

        destructCB(object, offsetInObject, sizeInObject);
        entry = entry->prevRegEntry;
    }
    return reg;
}

const RwPluginRegistry *_rwPluginRegistryCopyObject(const RwPluginRegistry *reg, void *dstObject,
                                                    const void *srcObject) {
    RwPluginRegEntry *entry = reg->firstRegEntry;

    while (entry != NULL) {
        entry->copyCB(dstObject, srcObject, entry->offset, entry->size);
        entry = entry->nextRegEntry;
    }
    return reg;
}
