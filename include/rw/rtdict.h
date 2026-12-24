#ifndef RW_RTDICT_H
#define RW_RTDICT_H

#include "rw/rwcore.h"
#include "layout_check.h"

/* RenderWare dictionaries: named entries of one kind (a schema), kept in dictionaries that are read
 * and written as stream chunks. The type and field names are inferred from the schemas' data and
 * the code that uses them. */

#ifdef __cplusplus
extern "C" {
#endif

typedef struct RtDict RtDict;

/* The callbacks a schema has for its entries (inferred from the functions it is given) */
typedef void *(*RtDictEntryAddRefCallBack)(void *entry);
typedef RwBool (*RtDictEntryDestroyCallBack)(void *entry);
typedef RwChar *(*RtDictEntryGetNameCallBack)(void *entry);
typedef RwUInt32 (*RtDictEntryStreamGetSizeCallBack)(void *entry);
typedef void *(*RtDictEntryStreamReadCallBack)(RwStream *stream);
typedef RwBool (*RtDictEntryStreamWriteCallBack)(void *entry, RwStream *stream);
/* reads a whole dictionary in a stream format older than the schema's compatibility version */
typedef RtDict *(*RtDictStreamReadCompatibilityCallBack)(RwStream *stream);

/* A kind of dictionary entry (0x34 bytes) */
typedef struct RtDictSchema {
    /* 0x00 */ const RwChar *name;
    /* 0x04 */ RwUInt32 dictChunkType;
    /* 0x08 */ RwUInt32 entryChunkType;
    /* 0x0C */ RwUInt32 compatibilityVersion; /* lower versions: streamReadCompatibilityCB */
    /* 0x10 */ RwSList *dictionaries;         /* of RtDict pointers */
    /* 0x14 */ RtDict *current; /* the current dictionary (RtDictSchemaGetCurrentDict) */
    /* 0x18 */ RtDictEntryAddRefCallBack addRefCB;
    /* 0x1C */ RtDictEntryDestroyCallBack destroyCB;
    /* 0x20 */ RtDictEntryGetNameCallBack getNameCB;
    /* 0x24 */ RtDictEntryStreamGetSizeCallBack streamGetSizeCB;
    /* 0x28 */ RtDictEntryStreamReadCallBack streamReadCB;
    /* 0x2C */ RtDictStreamReadCompatibilityCallBack streamReadCompatibilityCB;
    /* 0x30 */ RtDictEntryStreamWriteCallBack streamWriteCB;
} RtDictSchema;
CHECK_SIZEOF(RtDictSchema, 0x34);

/* A dictionary: its schema and its entries (8 bytes) */
struct RtDict {
    /* 0x0 */ RtDictSchema *schema;
    /* 0x4 */ RwSList *entries; /* of entry pointers */
};
CHECK_SIZEOF(struct RtDict, 0x8);

/* dictionaries */
RtDictSchema *RtDictSchemaInit(RtDictSchema *schema);
RwBool RtDictSchemaDestruct(RtDictSchema *schema);
RtDictSchema *RtDictSchemaAddDict(RtDictSchema *schema, RtDict *dict);
RtDictSchema *RtDictSchemaRemoveDict(RtDictSchema *schema, RtDict *dict);
RtDict *RtDictSchemaGetCurrentDict(RtDictSchema *schema); /* the current dictionary */
/* sets the current dictionary */
RtDictSchema *RtDictSchemaSetCurrentDict(RtDictSchema *schema, RtDict *dict);
RtDict *_rtDictSchemaInitDict(RtDictSchema *schema, RtDict *dict);
RwBool RtDictDeinit(RtDict *dict);
RtDict *RtDictAddEntry(RtDict *dict, void *entry);
void *RtDictFindNamedEntry(RtDict *dict, const RwChar *name); /* the entry of that name, or NULL */
RwBool RtDictDestroy(RtDict *dict);
RtDict *RtDictSchemaCreateDict(RtDictSchema *schema);
RtDict *RtDictSchemaStreamReadDict(RtDictSchema *schema, RwStream *stream);

#ifdef __cplusplus
}
#endif

#endif
