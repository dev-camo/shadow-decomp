/* RenderWare plugin registries: the stream chunks of the plugins' data in objects. */
#include "rw/rwcore.h"

/* The registry entry of a plugin, or NULL */
static inline RwPluginRegEntry *PluginRegistryFindEntry(const RwPluginRegistry *registry,
                                                        RwUInt32 pluginID) {
    RwPluginRegEntry *entry = registry->firstRegEntry;

    while (entry != NULL) {
        if (entry->pluginID == pluginID) {
            break;
        }
        entry = entry->nextRegEntry;
    }
    return entry;
}

/* Sets a plugin's stream chunk callbacks; returns the plugin's offset, or -1 when it is not
 * registered */
RwInt32 _rwPluginRegistryAddPluginStream(RwPluginRegistry *registry, RwUInt32 pluginID,
                                         RwPluginDataChunkReadCallBack read,
                                         RwPluginDataChunkWriteCallBack write,
                                         RwPluginDataChunkGetSizeCallBack getSize) {
    RwPluginRegEntry *entry = PluginRegistryFindEntry(registry, pluginID);

    if (entry != NULL) {
        entry->readCB = read;
        entry->writeCB = write;
        entry->getSizeCB = getSize;
        return entry->offset;
    }
    return -1;
}

/* Sets the callback a plugin gets after an object's plugin chunks are read */
RwInt32 _rwPluginRegistryAddPlgnStrmlwysCB(RwPluginRegistry *registry, RwUInt32 pluginID,
                                           RwPluginDataChunkAlwaysCallBack callBack) {
    RwPluginRegEntry *entry = PluginRegistryFindEntry(registry, pluginID);

    if (entry != NULL) {
        entry->alwaysCB = callBack;
        return entry->offset;
    }
    return -1;
}

/* Sets a plugin's rights callback */
RwInt32 _rwPluginRegistryAddPlgnStrmRightsCB(RwPluginRegistry *registry, RwUInt32 pluginID,
                                             RwPluginDataChunkRightsCallBack callBack) {
    RwPluginRegEntry *entry = PluginRegistryFindEntry(registry, pluginID);

    if (entry != NULL) {
        entry->rightsCB = callBack;
        return entry->offset;
    }
    return -1;
}

/* Reads an object's extension chunk: each plugin's chunk goes to its read callback, or is
 * skipped; then each plugin's always callback is called */
RwPluginRegistry *_rwPluginRegistryReadDataChunks(RwPluginRegistry *registry, RwStream *stream,
                                                  void *object) {
    RwUInt32 length;
    RwUInt32 version;

    if (!RwStreamFindChunk(stream, rwID_EXTENSION, &length, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        RwPluginRegEntry *entry;

        while (length > 0) {
            RwUInt32 type;
            RwUInt32 size;

            if (!_rwStreamReadChunkHeader(stream, &type, &size, NULL, NULL)) {
                return NULL;
            }
            /* Matching workaround: the search is written out instead of calling
             * PluginRegistryFindEntry, with which two loads in _rwPluginRegistryReadDataChunks (lwz
             * r7,16(r31) and lwz r3,12(r1)) swap order. Revisit when the original's form of the
             * search is found. */
            entry = registry->firstRegEntry;
            while (entry != NULL) {
                if (entry->pluginID == type) {
                    break;
                }
                entry = entry->nextRegEntry;
            }
            if (entry != NULL && entry->readCB != NULL) {
                if (!entry->readCB(stream, size, object, entry->offset, entry->size)) {
                    return NULL;
                }
            } else if (!RwStreamSkip(stream, size)) {
                return NULL;
            }
            length -= size + rwCHUNKHEADERSIZE;
        }

        for (entry = registry->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
            if (entry->alwaysCB != NULL && !entry->alwaysCB(object, entry->offset, entry->size)) {
                return NULL;
            }
        }
        return registry;
    }
    RWERRORCORE((E_RW_BADVERSION));
    return NULL;
}

RwPluginRegistry *_rwPluginRegistryInvokeRights(const RwPluginRegistry *registry, RwUInt32 pluginID,
                                                void *object, RwUInt32 extraData) {
    RwPluginRegEntry *entry = PluginRegistryFindEntry(registry, pluginID);

    if (entry != NULL && entry->rightsCB != NULL) {
        if (entry->rightsCB(object, entry->offset, entry->size, extraData)) {
            return (RwPluginRegistry *)registry;
        }
        return NULL;
    }
    return NULL;
}

/* The size of an object's plugin chunks, with their headers */
RwInt32 _rwPluginRegistryGetSize(const RwPluginRegistry *registry, const void *object) {
    RwInt32 size = 0;
    RwPluginRegEntry *entry;

    for (entry = registry->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
        if (entry->getSizeCB != NULL) {
            RwInt32 plugSize = entry->getSizeCB(object, entry->offset, entry->size);

            if (plugSize > 0) {
                size += plugSize + rwCHUNKHEADERSIZE;
            }
        }
    }
    return size;
}

/* Writes an object's extension chunk with each plugin's chunk */
const RwPluginRegistry *_rwPluginRegistryWriteDataChunks(const RwPluginRegistry *registry,
                                                         RwStream *stream, const void *object) {
    RwPluginRegEntry *entry;

    if (!_rwStreamWriteVersionedChunkHeader(stream, rwID_EXTENSION,
                                            _rwPluginRegistryGetSize(registry, object),
                                            RW_STREAM_VERSION, RW_STREAM_BUILD)) {
        return NULL;
    }
    for (entry = registry->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
        if (entry->getSizeCB != NULL && entry->writeCB != NULL) {
            RwInt32 size = entry->getSizeCB(object, entry->offset, entry->size);

            if (size > 0) {
                if (!_rwStreamWriteVersionedChunkHeader(stream, entry->pluginID, size,
                                                        RW_STREAM_VERSION, RW_STREAM_BUILD)) {
                    return NULL;
                }
                if (!entry->writeCB(stream, size, object, entry->offset, entry->size)) {
                    return NULL;
                }
            }
        }
    }
    return registry;
}

/* Skips an object's extension chunk */
const RwPluginRegistry *_rwPluginRegistrySkipDataChunks(const RwPluginRegistry *registry,
                                                        RwStream *stream) {
    RwUInt32 length;

    if (!RwStreamFindChunk(stream, rwID_EXTENSION, &length, NULL)) {
        return NULL;
    }
    while (length > 0) {
        RwUInt32 size;

        if (!_rwStreamReadChunkHeader(stream, NULL, &size, NULL, NULL)) {
            return NULL;
        }
        if (!RwStreamSkip(stream, size)) {
            return NULL;
        }
        length -= size + rwCHUNKHEADERSIZE;
    }
    return registry;
}
