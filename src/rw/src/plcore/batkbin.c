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
RwInt32 _rwPluginRegistryAddPluginStream(RwPluginRegistry *reg, RwUInt32 pluginID,
                                         RwPluginDataChunkReadCallBack readCB,
                                         RwPluginDataChunkWriteCallBack writeCB,
                                         RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwPluginRegEntry *entry = PluginRegistryFindEntry(reg, pluginID);

    if (entry != NULL) {
        entry->readCB = readCB;
        entry->writeCB = writeCB;
        entry->getSizeCB = getSizeCB;
        return entry->offset;
    }
    return -1;
}

/* Sets the callback a plugin gets after an object's plugin chunks are read */
RwInt32 _rwPluginRegistryAddPlgnStrmlwysCB(RwPluginRegistry *reg, RwUInt32 pluginID,
                                           RwPluginDataChunkAlwaysCallBack alwaysCB) {
    RwPluginRegEntry *entry = PluginRegistryFindEntry(reg, pluginID);

    if (entry != NULL) {
        entry->alwaysCB = alwaysCB;
        return entry->offset;
    }
    return -1;
}

/* Sets a plugin's rights callback */
RwInt32 _rwPluginRegistryAddPlgnStrmRightsCB(RwPluginRegistry *reg, RwUInt32 pluginID,
                                             RwPluginDataChunkRightsCallBack rightsCB) {
    RwPluginRegEntry *entry = PluginRegistryFindEntry(reg, pluginID);

    if (entry != NULL) {
        entry->rightsCB = rightsCB;
        return entry->offset;
    }
    return -1;
}

/* Reads an object's extension chunk: each plugin's chunk goes to its read callback, or is
 * skipped; then each plugin's always callback is called */
RwPluginRegistry *_rwPluginRegistryReadDataChunks(RwPluginRegistry *reg, RwStream *stream,
                                                  void *object) {
    RwUInt32 length;
    RwUInt32 version;

    if (!RwStreamFindChunk(stream, rwID_EXTENSION, &length, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        RwPluginRegEntry *entry;

        while (length > 0) {
            RwUInt32 readType;
            RwUInt32 readLength;

            if (!_rwStreamReadChunkHeader(stream, &readType, &readLength, NULL, NULL)) {
                return NULL;
            }
            /* Matching workaround: the search is written out instead of calling
             * PluginRegistryFindEntry, with which two loads in _rwPluginRegistryReadDataChunks (lwz
             * r7,16(r31) and lwz r3,12(r1)) swap order. Revisit when the original's form of the
             * search is found. */
            entry = reg->firstRegEntry;
            while (entry != NULL) {
                if (entry->pluginID == readType) {
                    break;
                }
                entry = entry->nextRegEntry;
            }
            if (entry != NULL && entry->readCB != NULL) {
                if (!entry->readCB(stream, readLength, object, entry->offset, entry->size)) {
                    return NULL;
                }
            } else if (!RwStreamSkip(stream, readLength)) {
                return NULL;
            }
            length -= readLength + rwCHUNKHEADERSIZE;
        }

        for (entry = reg->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
            if (entry->alwaysCB != NULL && !entry->alwaysCB(object, entry->offset, entry->size)) {
                return NULL;
            }
        }
        return reg;
    }
    RWERRORCORE((E_RW_BADVERSION));
    return NULL;
}

RwPluginRegistry *_rwPluginRegistryInvokeRights(const RwPluginRegistry *reg, RwUInt32 id, void *obj,
                                                RwUInt32 extraData) {
    RwPluginRegEntry *entry = PluginRegistryFindEntry(reg, id);

    if (entry != NULL && entry->rightsCB != NULL) {
        if (entry->rightsCB(obj, entry->offset, entry->size, extraData)) {
            return (RwPluginRegistry *)reg;
        }
        return NULL;
    }
    return NULL;
}

/* The size of an object's plugin chunks, with their headers */
RwInt32 _rwPluginRegistryGetSize(const RwPluginRegistry *reg, const void *object) {
    RwInt32 size = 0;
    RwPluginRegEntry *entry;

    for (entry = reg->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
        if (entry->getSizeCB != NULL) {
            RwInt32 thisSize = entry->getSizeCB(object, entry->offset, entry->size);

            if (thisSize > 0) {
                size += thisSize + rwCHUNKHEADERSIZE;
            }
        }
    }
    return size;
}

/* Writes an object's extension chunk with each plugin's chunk */
const RwPluginRegistry *_rwPluginRegistryWriteDataChunks(const RwPluginRegistry *reg,
                                                         RwStream *stream, const void *object) {
    RwPluginRegEntry *entry;

    if (!_rwStreamWriteVersionedChunkHeader(stream, rwID_EXTENSION,
                                            _rwPluginRegistryGetSize(reg, object),
                                            RW_STREAM_VERSION, RW_STREAM_BUILD)) {
        return NULL;
    }
    for (entry = reg->firstRegEntry; entry != NULL; entry = entry->nextRegEntry) {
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
    return reg;
}

/* Skips an object's extension chunk */
const RwPluginRegistry *_rwPluginRegistrySkipDataChunks(const RwPluginRegistry *reg,
                                                        RwStream *stream) {
    RwUInt32 length;

    if (!RwStreamFindChunk(stream, rwID_EXTENSION, &length, NULL)) {
        return NULL;
    }
    while (length > 0) {
        RwUInt32 readLength;

        if (!_rwStreamReadChunkHeader(stream, NULL, &readLength, NULL, NULL)) {
            return NULL;
        }
        if (!RwStreamSkip(stream, readLength)) {
            return NULL;
        }
        length -= readLength + rwCHUNKHEADERSIZE;
    }
    return reg;
}
