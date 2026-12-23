/* RenderWare dictionary toolkit: dictionary schemas, their current dictionary, finding entries by
 * name, and reading and destroying dictionaries. */
#include "rw/rtdict.h"

/* The toolkit's error plugin ID (inferred) */
#define rwID_DICTTOOLKIT 0x1BF

/* Reports an error of the toolkit; args is the parenthesized error code and its arguments */
#define RWERROR(args)                                                                              \
    do {                                                                                           \
        RwError error_;                                                                            \
                                                                                                   \
        error_.pluginID = rwID_DICTTOOLKIT;                                                        \
        error_.errorCode = _rwerror args;                                                          \
        RwErrorSet(&error_);                                                                       \
    } while (0)

RtDictSchema *RtDictSchemaInit(RtDictSchema *schema) {
    schema->dictionaries =
        _rwSListCreate(sizeof(RtDict *), rwMEMHINTDUR_GLOBAL | schema->dictChunkType);
    if (schema->dictionaries == NULL) {
        return NULL;
    }
    schema->current = NULL;
    return schema;
}

RwBool RtDictSchemaDestruct(RtDictSchema *schema) {
    _rwSListDestroy(schema->dictionaries);
    return TRUE;
}

RtDict *RtDictSchemaGetCurrentDict(RtDictSchema *schema) {
    return schema->current;
}

RtDictSchema *RtDictSchemaSetCurrentDict(RtDictSchema *schema, RtDict *dict) {
    schema->current = dict;
    return schema;
}

void *RtDictFindNamedEntry(RtDict *dict, const RwChar *name) {
    void **slot;
    void *entry;
    RtDictEntryGetNameCallBack getName = dict->schema->getNameCB;
    void **end = _rwSListGetEnd(dict->entries);

    for (slot = _rwSListGetBegin(dict->entries); slot != end; slot++) {
        entry = *slot;
        if (rwstrcmp(getName(entry), name) == 0) {
            return entry;
        }
    }
    return NULL;
}

/* Adds a dictionary to its schema's list */
static inline RtDictSchema *DictSchemaAddDict(RtDictSchema *schema, RtDict *dict) {
    RtDict **slot =
        _rwSListGetNewEntry(schema->dictionaries, rwMEMHINTDUR_EVENT | schema->dictChunkType);

    if (slot == NULL) {
        return NULL;
    }
    *slot = dict;
    return schema;
}

/* Removes a dictionary from its schema's list, moving the last one into its place */
static inline RtDictSchema *DictSchemaRemoveDict(RtDictSchema *schema, RtDict *dict) {
    RtDict **slot = _rwSListGetBegin(schema->dictionaries);
    RtDict **end = _rwSListGetEnd(schema->dictionaries);

    for (; slot != end; slot++) {
        if (dict == *slot) {
            *slot = *(RtDict **)_rwSListGetEntry(schema->dictionaries,
                                                 _rwSListGetNumEntries(schema->dictionaries) - 1);
            _rwSListDestroyEndEntries(schema->dictionaries, 1);
            break;
        }
    }
    return schema;
}

/* Sets up a new dictionary of a schema and adds it to the schema's list */
static inline RtDict *DictInit(RtDict *dict, RtDictSchema *schema) {
    dict->entries = _rwSListCreate(sizeof(void *), rwMEMHINTDUR_EVENT | schema->dictChunkType);
    if (dict->entries == NULL) {
        return NULL;
    }
    dict->schema = schema;
    if (DictSchemaAddDict(schema, dict) == NULL) {
        _rwSListDestroy(dict->entries);
        return NULL;
    }
    return dict;
}

static inline RtDict *DictSchemaCreateDict(RtDictSchema *schema) {
    RtDict *dict = RwMalloc(sizeof(RtDict), rwMEMHINTDUR_EVENT | schema->dictChunkType);

    if (dict == NULL) {
        RWERROR((E_RW_NOMEM, sizeof(RtDict)));
        return NULL;
    }
    if (DictInit(dict, schema) == NULL) {
        RwFree(dict);
        return NULL;
    }
    return dict;
}

/* Adds an entry to a dictionary, which takes a reference to it */
static inline RtDict *DictAddEntry(RtDict *dict, void *entry) {
    *(void **)_rwSListGetNewEntry(dict->entries, rwMEMHINTDUR_EVENT | dict->schema->dictChunkType) =
        entry;
    dict->schema->addRefCB(entry);
    return dict;
}

/* Destroys a dictionary, releasing its entries */
RwBool RtDictDestroy(RtDict *dict) {
    void **end;
    void **entry;

    if (dict == dict->schema->current) {
        dict->schema->current = NULL;
    }
    DictSchemaRemoveDict(dict->schema, dict);
    end = _rwSListGetEnd(dict->entries);
    entry = _rwSListGetBegin(dict->entries);
    while (entry != end) {
        dict->schema->destroyCB(*entry++);
    }
    _rwSListDestroy(dict->entries);
    RwFree(dict);
    return TRUE;
}

/* Reads a dictionary and its entries from a stream, after its chunk header */
RtDict *RtDictSchemaStreamReadDict(RtDictSchema *schema, RwStream *stream) {
    RwUInt32 length;
    RwUInt32 version;
    RwUInt32 numEntries;
    RtDict *dict;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return NULL;
    }
    if (version < schema->compatibilityVersion) {
        return schema->streamReadCompatibilityCB(stream);
    }
    if (RwStreamRead(stream, &numEntries, length) == 0) {
        return NULL;
    }
    RwMemNative32(&numEntries, sizeof(RwUInt32));

    dict = DictSchemaCreateDict(schema);
    if (dict == NULL) {
        return NULL;
    }
    while (numEntries-- != 0) {
        void *entry;

        if (!RwStreamFindChunk(stream, schema->entryChunkType, &length, &version) ||
            (entry = schema->streamReadCB(stream)) == NULL) {
            RtDictDestroy(dict);
            return NULL;
        }
        DictAddEntry(dict, entry);
        /* the dictionary now holds the only needed reference */
        schema->destroyCB(entry);
    }
    return dict;
}
