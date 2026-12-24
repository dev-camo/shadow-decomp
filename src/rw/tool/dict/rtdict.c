/* RenderWare dictionary toolkit: dictionary schemas, their current dictionary, finding entries by
 * name, and reading and destroying dictionaries.
 *
 * The compiler expanded RtDictSchemaAddDict, RtDictSchemaRemoveDict, _rtDictSchemaInitDict,
 * RtDictDeinit, RtDictAddEntry and RtDictSchemaCreateDict where they are called. All six are
 * functions of their own in the PS2 release (SLUS-21261), at 0x21EB80, 0x21EBD0, 0x21F3D8,
 * 0x21F468, 0x21F0F8 and 0x21EAD8. _rtDictSchemaInitDict has its name from the symbols of Silent
 * Hill: Shattered Memories; the names of the other five are inferred. */
#include "rw/rtdict.h"

/* The toolkit's error plugin ID (inferred) */
#define rwID_DICTTOOLKIT 0x1BF

/* Reports an error of the toolkit; args is the parenthesized error code and its arguments */
#define RWERROR(args)                                                                              \
    do {                                                                                           \
        RwError _rwErrorCode;                                                                      \
                                                                                                   \
        _rwErrorCode.pluginID = rwID_DICTTOOLKIT;                                                  \
        _rwErrorCode.errorCode = _rwerror args;                                                    \
        RwErrorSet(&_rwErrorCode);                                                                 \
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

/* Adds a dictionary to its schema's list */
RtDictSchema *RtDictSchemaAddDict(RtDictSchema *schema, RtDict *dict) {
    RtDict **slot =
        _rwSListGetNewEntry(schema->dictionaries, rwMEMHINTDUR_EVENT | schema->dictChunkType);

    if (slot == NULL) {
        return NULL;
    }
    *slot = dict;
    return schema;
}

/* Removes a dictionary from its schema's list, moving the last one into its place; NULL if the list
 * does not have it */
RtDictSchema *RtDictSchemaRemoveDict(RtDictSchema *schema, RtDict *dict) {
    RtDict **slot = _rwSListGetBegin(schema->dictionaries);
    RtDict **end = _rwSListGetEnd(schema->dictionaries);

    for (; slot != end; slot++) {
        if (dict == *slot) {
            *slot = *(RtDict **)_rwSListGetEntry(schema->dictionaries,
                                                 _rwSListGetNumEntries(schema->dictionaries) - 1);
            _rwSListDestroyEndEntries(schema->dictionaries, 1);
            return schema;
        }
    }
    return NULL;
}

RtDict *RtDictSchemaGetCurrentDict(RtDictSchema *schema) {
    return schema->current;
}

RtDictSchema *RtDictSchemaSetCurrentDict(RtDictSchema *schema, RtDict *dict) {
    schema->current = dict;
    return schema;
}

/* Sets up a new dictionary of a schema and adds it to the schema's list */
RtDict *_rtDictSchemaInitDict(RtDictSchema *schema, RtDict *dict) {
    dict->entries = _rwSListCreate(sizeof(void *), rwMEMHINTDUR_EVENT | schema->dictChunkType);
    if (dict->entries == NULL) {
        return NULL;
    }
    dict->schema = schema;
    if (RtDictSchemaAddDict(schema, dict) == NULL) {
        _rwSListDestroy(dict->entries);
        return NULL;
    }
    return dict;
}

/* Releases the entries of a dictionary and destroys their list */
RwBool RtDictDeinit(RtDict *dict) {
    void **end = _rwSListGetEnd(dict->entries);
    void **entry = _rwSListGetBegin(dict->entries);

    while (entry != end) {
        dict->schema->destroyCB(*entry++);
    }
    _rwSListDestroy(dict->entries);
    return TRUE;
}

/* Adds an entry to a dictionary, which takes a reference to it */
RtDict *RtDictAddEntry(RtDict *dict, void *entry) {
    *(void **)_rwSListGetNewEntry(dict->entries, rwMEMHINTDUR_EVENT | dict->schema->dictChunkType) =
        entry;
    dict->schema->addRefCB(entry);
    return dict;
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

/* Destroys a dictionary, releasing its entries */
RwBool RtDictDestroy(RtDict *dict) {
    if (dict == dict->schema->current) {
        dict->schema->current = NULL;
    }
    RtDictSchemaRemoveDict(dict->schema, dict);
    RtDictDeinit(dict);
    RwFree(dict);
    return TRUE;
}

/* Creates an empty dictionary of a schema */
RtDict *RtDictSchemaCreateDict(RtDictSchema *schema) {
    RtDict *dict = RwMalloc(sizeof(RtDict), rwMEMHINTDUR_EVENT | schema->dictChunkType);

    if (dict == NULL) {
        RWERROR((E_RW_NOMEM, sizeof(RtDict)));
        return NULL;
    }
    if (_rtDictSchemaInitDict(schema, dict) == NULL) {
        RwFree(dict);
        return NULL;
    }
    return dict;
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

    dict = RtDictSchemaCreateDict(schema);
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
        RtDictAddEntry(dict, entry);
        /* the dictionary now holds the only needed reference */
        schema->destroyCB(entry);
    }
    return dict;
}
