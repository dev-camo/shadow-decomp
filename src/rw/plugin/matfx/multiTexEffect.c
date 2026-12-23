/* RenderWare multi-texture effects (part of the material effects plugin, plugin ID 0x120): the
 * platforms' effect callbacks, the effect dictionaries, and creating, finding, naming and releasing
 * effects. */
#include "rw/rpmatfx.h"
#include <string.h>

#define rwMEMHINT_MTEFFECT (rwMEMHINTDUR_EVENT | rpID_MULTITEXPLUGIN)

/* the chunk an effect file holds an effect in (inferred) */
#define rwID_MTEFFECT 0x20

/* The names and members of this file's records are those of a debug build of another GameCube game
 * with this version of the library. */

/* The multi-texture effect callbacks registered for a platform */
typedef struct EffectRegEntry {
    /* 0x00 */ RwPlatformID platformID;
    /* 0x04 */ rpMTEffectDestroyCallBack destroy; /* NULL frees the effect */
    /* 0x08 */ rpMTEffectStreamReadCallBack streamRead;
    /* 0x0C */ rpMTEffectStreamWriteCallBack streamWrite;
    /* 0x10 */ rpMTEffectStreamGetSizeCallBack streamGetSize;
} EffectRegEntry;
CHECK_SIZEOF(EffectRegEntry, 0x14);

/* A walk through a list: the element that it has reached, and the end. Here both are links of a
 * linked list, which ends at the list's own link. */
typedef struct Iterator {
    /* 0x0 */ void *cur;
    /* 0x4 */ void *end;
} Iterator;
CHECK_SIZEOF(Iterator, 0x8);

/* An effect that is found through a const link but is not const itself. With a plain pointer in
 * place of this union, or of the Iterator that walks the dictionaries in RpMTEffectFind, the
 * compiler leaves out the copy of the found effect at USA (GUPE8P) 0x804A9988. */
typedef union RpPtrMTEffect {
    RpMTEffect *ptrMTEffect;
    const RpMTEffect *constptrMTEffect;
} RpPtrMTEffect;
CHECK_SIZEOF(RpPtrMTEffect, 0x4);

/* The struct chunk of an effect in a stream */
typedef struct BinaryEffect {
    /* 0x0 */ RwUInt32 platformID;
} BinaryEffect;
CHECK_SIZEOF(BinaryEffect, 0x4);

static EffectRegEntry EffectRegEntries[rpMTNUMPLATFORMS]; /* each platform's callbacks */
static RpMTEffectDict *DummyDict;                         /* dictionary created on open */

/* Takes an effect out of its dictionary, if it is in one, releasing the dictionary's reference
 * (name inferred) */
#define MTEFFECTDICTREMOVEEFFECT(effect)                                                           \
    do {                                                                                           \
        if ((effect)->dictLink.next != NULL) {                                                     \
            rwLinkListRemoveLLLink(&(effect)->dictLink);                                           \
            RpMTEffectDestroy(effect);                                                             \
        }                                                                                          \
    } while (0)

/* Clears every platform's callbacks */
RwBool _rpMTEffectSystemInit(void) {
    memset(EffectRegEntries, 0, sizeof(EffectRegEntries));
    return TRUE;
}

RwBool _rpMTEffectRegisterPlatform(RwPlatformID platformID, rpMTEffectStreamReadCallBack streamRead,
                                   rpMTEffectStreamWriteCallBack streamWrite,
                                   rpMTEffectStreamGetSizeCallBack streamGetSize,
                                   rpMTEffectDestroyCallBack destroy) {
    EffectRegEntry *regEntry = &EffectRegEntries[platformID];

    regEntry->platformID = platformID;
    regEntry->streamRead = streamRead;
    regEntry->streamWrite = streamWrite;
    regEntry->streamGetSize = streamGetSize;
    regEntry->destroy = destroy;
    return TRUE;
}

/* Starts the list of dictionaries with a current one, and allocates the effect path buffers */
RwBool _rpMTEffectOpen(void) {
    RwUInt32 pathSize;
    RwUInt32 totalSize;
    RwChar *path;

    rwLinkListInitialize(&MULTITEXTUREGLOBAL(dictList));

    DummyDict = RpMTEffectDictCreate();
    if (DummyDict == NULL) {
        return FALSE;
    }
    MULTITEXTUREGLOBAL(currentDict) = DummyDict;

    /* the path, then the path with an effect's name */
    pathSize = rpMTEFFECTPATHLENGTH;
    totalSize = pathSize + pathSize + rpMTEFFECTNAMELENGTH;
    path = RwMalloc(totalSize, rwMEMHINTDUR_GLOBAL | rpID_MULTITEXPLUGIN);
    if (path == NULL) {
        RpMTEffectDictDestroy(MULTITEXTUREGLOBAL(currentDict));
        RWERRORPLUGIN(rpID_MATFXPLUGIN, (E_RW_NOMEM, totalSize));
        return FALSE;
    }
    memset(path, 0, totalSize);
    MULTITEXTUREGLOBAL(path) = path;
    MULTITEXTUREGLOBAL(fileName) = path + pathSize;
    MULTITEXTUREGLOBAL(pathSize) = pathSize;
    return TRUE;
}

/* Frees the effect path buffers and destroys the dictionary made when opening */
RwBool _rpMTEffectClose(void) {
    Iterator iter;

    if (MULTITEXTUREGLOBAL(path) != NULL) {
        RwFree(MULTITEXTUREGLOBAL(path));
        MULTITEXTUREGLOBAL(path) = NULL;
        MULTITEXTUREGLOBAL(fileName) = NULL;
        MULTITEXTUREGLOBAL(pathSize) = 0;
    }

    iter.cur = MULTITEXTUREGLOBAL(dictList).link.next;
    iter.end = &MULTITEXTUREGLOBAL(dictList).link;
    while (iter.cur != iter.end) {
        const RpMTEffectDict *dict = MTEFFECTDICTFROMLINK(iter.cur);

        if (dict == DummyDict) {
            RpMTEffectDictDestroy(DummyDict);
            DummyDict = NULL;
            break;
        }
        iter.cur = ((RwLLLink *)iter.cur)->next;
    }
    return TRUE;
}

RpMTEffect *_rpMTEffectInit(RpMTEffect *effect, RwPlatformID platformID) {
    memset(effect, 0, sizeof(RpMTEffect));
    effect->platformID = platformID;
    effect->refCount = 1;
    effect->dictLink.next = effect->dictLink.prev = NULL;
    if (platformID != 0 && MULTITEXTUREGLOBAL(currentDict) != NULL) {
        RpMTEffectDictAddEffect(MULTITEXTUREGLOBAL(currentDict), effect);
    }
    return effect;
}

RpMTEffectDict *RpMTEffectDictCreate(void) {
    RpMTEffectDict *dict;
    RwUInt32 size = sizeof(RpMTEffectDict);

    dict = RwMalloc(size, rwMEMHINT_MTEFFECT);
    if (dict == NULL) {
        RWERRORPLUGIN(rpID_MATFXPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    rwLinkListInitialize(&dict->effectList);
    rwLinkListAddLLLink(&MULTITEXTUREGLOBAL(dictList), &dict->dictListLink);
    return dict;
}

/* Removes the dictionary's effects from it and frees it */
void RpMTEffectDictDestroy(RpMTEffectDict *dict) {
    Iterator iter;
    RpPtrMTEffect PtrMTEffect;

    if (dict == MULTITEXTUREGLOBAL(currentDict)) {
        MULTITEXTUREGLOBAL(currentDict) = NULL;
    }

    iter.cur = dict->effectList.link.next;
    iter.end = &dict->effectList.link;
    while (iter.cur != iter.end) {
        PtrMTEffect.constptrMTEffect = MTEFFECTFROMDICTLINK(iter.cur);
        iter.cur = ((RwLLLink *)iter.cur)->next;
        RpMTEffectDictRemoveEffect(PtrMTEffect.ptrMTEffect);
    }

    rwLinkListRemoveLLLink(&dict->dictListLink);
    RwFree(dict);
}

/* Moves an effect into a dictionary, which holds a reference to it */
RpMTEffectDict *RpMTEffectDictAddEffect(RpMTEffectDict *dict, RpMTEffect *effect) {
    MTEFFECTDICTREMOVEEFFECT(effect);
    rwLinkListAddLLLink(&dict->effectList, &effect->dictLink);
    RpMTEffectAddRef(effect);
    return dict;
}

/* Takes an effect out of its dictionary, releasing the dictionary's reference */
RpMTEffect *RpMTEffectDictRemoveEffect(RpMTEffect *effect) {
    MTEFFECTDICTREMOVEEFFECT(effect);
    return effect;
}

RpMTEffect *RpMTEffectCreateDummy(void) {
    RpMTEffect *effect;
    RwUInt32 size = sizeof(RpMTEffect);

    effect = RwMalloc(size, rwMEMHINT_MTEFFECT);
    if (effect == NULL) {
        RWERRORPLUGIN(rpID_MATFXPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    return _rpMTEffectInit(effect, 0);
}

void RpMTEffectDestroy(RpMTEffect *effect) {
    effect->refCount--;
    if (effect->refCount == 0) {
        RpMTEffectDictRemoveEffect(effect);
        if (effect->platformID != 0) {
            EffectRegEntry *regEntry = &EffectRegEntries[effect->platformID];

            if (regEntry->destroy != NULL) {
                regEntry->destroy(effect);
                return;
            }
        }
        RwFree(effect);
    }
}

/* Finds an effect in a dictionary by name.
 * The compiler expanded this function and the next one in RpMTEffectFind. The debug build has both
 * as functions of their own, with these names, parameters and variables. They are not static there;
 * this game has no copy of them. */
static inline RpMTEffect *RpMTEffectDictFindNamedEffect(const RpMTEffectDict *dict,
                                                        const RwChar *name) {
    Iterator iter;
    RpPtrMTEffect PtrMTEffect;

    iter.cur = dict->effectList.link.next;
    iter.end = (void *)&dict->effectList.link;
    while (iter.cur != iter.end) {
        PtrMTEffect.constptrMTEffect = MTEFFECTFROMDICTLINK(iter.cur);
        if (rwstrcmp(PtrMTEffect.constptrMTEffect->name, name) == 0) {
            return PtrMTEffect.ptrMTEffect;
        }
        iter.cur = ((RwLLLink *)iter.cur)->next;
    }
    return NULL;
}

/* Reads an effect from a stream: its platform, its name and the platform's data */
static inline RpMTEffect *RpMTEffectStreamRead(RwStream *stream) {
    BinaryEffect binEffect;
    EffectRegEntry *regEntry;
    RpMTEffect *effect;
    RwChar name[rpMTEFFECTNAMELENGTH];
    RwUInt32 version;
    RwUInt32 length;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, NULL, NULL) ||
        RwStreamRead(stream, &binEffect, sizeof(binEffect)) == 0) {
        return NULL;
    }
    RwMemNative32(&binEffect, sizeof(binEffect));

    regEntry = &EffectRegEntries[binEffect.platformID];
    if (regEntry->streamRead == NULL) {
        return NULL;
    }
    if (_rwStringStreamFindAndRead(name, stream) == NULL) {
        return NULL;
    }
    if (!RwStreamFindChunk(stream, rwID_EXTENSION, &length, &version)) {
        return NULL;
    }
    effect = regEntry->streamRead(stream, binEffect.platformID, version, length);
    if (effect == NULL) {
        return NULL;
    }
    RpMTEffectSetName(effect, name);
    return effect;
}

RpMTEffect *RpMTEffectFind(RwChar *name) {
    RpMTEffect *effect = NULL;
    RwStream *stream;
    RwChar *scratch;

    if (MULTITEXTUREGLOBAL(currentDict) != NULL) {
        effect = RpMTEffectDictFindNamedEffect(MULTITEXTUREGLOBAL(currentDict), name);
    } else {
        Iterator iter;

        iter.cur = MULTITEXTUREGLOBAL(dictList).link.next;
        iter.end = &MULTITEXTUREGLOBAL(dictList).link;
        while (iter.cur != iter.end) {
            const RpMTEffectDict *dict = MTEFFECTDICTFROMLINK(iter.cur);

            effect = RpMTEffectDictFindNamedEffect(dict, name);
            if (effect != NULL) {
                break;
            }
            iter.cur = ((RwLLLink *)iter.cur)->next;
        }
    }
    if (effect != NULL) {
        RpMTEffectAddRef(effect);
        return effect;
    }

    /* read the effect from the file of its name in the effect path */
    scratch = MULTITEXTUREGLOBAL(fileName);
    rwstrcpy(scratch, MULTITEXTUREGLOBAL(path));
    rwstrncat(scratch, name, rpMTEFFECTNAMELENGTH - 1);
    stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, scratch);
    if (stream == NULL) {
        return NULL;
    }
    if (!RwStreamFindChunk(stream, rwID_MTEFFECT, NULL, NULL)) {
        RwStreamClose(stream, NULL);
        return NULL;
    }
    effect = RpMTEffectStreamRead(stream);
    RwStreamClose(stream, NULL);
    return effect;
}

RpMTEffect *RpMTEffectSetName(RpMTEffect *effect, RwChar *name) {
    rwstrncpy(effect->name, name, rpMTEFFECTNAMELENGTH - 1);
    return effect;
}

RpMTEffect *RpMTEffectAddRef(RpMTEffect *effect) {
    effect->refCount++;
    return effect;
}
