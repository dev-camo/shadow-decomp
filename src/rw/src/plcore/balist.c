/* RenderWare lists: fixed-size entries in one array that grows as entries are added. */
#include "rw/rwcore.h"

/* The entries a new list has room for */
#define rwSLISTINITIALENTRIES 20

RwSList *_rwSListCreate(RwInt32 size, RwUInt32 hint) {
    RwSList *sList = RwMalloc(sizeof(RwSList), rwMEMHINTDUR_EVENT);

    if (sList == NULL) {
        RWERRORCORE((E_RW_NOMEM, sizeof(RwSList)));
        return NULL;
    }
    sList->numElementsFilled = 0;
    sList->numElementsAlloced = rwSLISTINITIALENTRIES;
    sList->entrySize = size;
    sList->listElements =
        RwMalloc(sList->numElementsAlloced * sList->entrySize, hint | rwMEMHINTFLAG_RESIZABLE);
    if (sList->listElements == NULL) {
        RWERRORCORE((E_RW_NOMEM, sList->numElementsAlloced * sList->entrySize));
        RwFree(sList);
        return NULL;
    }
    return sList;
}

RwSList *_rwSListEmpty(RwSList *sList) {
    sList->numElementsFilled = 0;
    return sList;
}

/* Adds an entry, growing the array by a quarter when it is full */
void *_rwSListGetNewEntry(RwSList *sList, RwUInt32 hint) {
    void *entry;

    if (sList->numElementsFilled >= sList->numElementsAlloced) {
        RwUInt8 *newElements = RwRealloc(
            sList->listElements,
            sList->entrySize * (sList->numElementsAlloced + sList->numElementsAlloced / 4), hint);

        if (newElements == NULL) {
            RWERRORCORE((E_RW_NOMEM, sList->entrySize * (sList->numElementsAlloced +
                                                         sList->numElementsAlloced / 4)));
            return NULL;
        }
        sList->listElements = newElements;
        sList->numElementsAlloced += sList->numElementsAlloced / 4;
    }
    entry = &sList->listElements[sList->numElementsFilled * sList->entrySize];
    sList->numElementsFilled++;
    return entry;
}

/* Adds entries, growing the array by a quarter more than needed when they do not fit */
void *_rwSListGetNewEntries(RwSList *sList, RwInt32 size, RwUInt32 hint) {
    void *entries;

    if (sList->numElementsFilled + size >= sList->numElementsAlloced) {
        RwUInt8 *newElements = RwRealloc(
            sList->listElements,
            sList->entrySize * (sList->numElementsAlloced + size + sList->numElementsAlloced / 4),
            hint);

        if (newElements == NULL) {
            RWERRORCORE((E_RW_NOMEM, sList->entrySize * (sList->numElementsAlloced + size +
                                                         sList->numElementsAlloced / 4)));
            return NULL;
        }
        sList->listElements = newElements;
        sList->numElementsAlloced =
            sList->numElementsAlloced + size + sList->numElementsAlloced / 4;
    }
    entries = &sList->listElements[sList->numElementsFilled * sList->entrySize];
    sList->numElementsFilled += size;
    return entries;
}

RwSList *_rwSListDestroyEndEntries(RwSList *sList, RwInt32 count) {
    sList->numElementsFilled -= count;
    return sList;
}

void *_rwSListGetArray(RwSList *sList) {
    if (sList->numElementsFilled != 0) {
        return sList->listElements;
    }
    return NULL;
}

RwBool _rwSListDestroy(RwSList *sList) {
    if (sList->listElements != NULL && sList->numElementsAlloced != 0) {
        RwFree(sList->listElements);
        sList->listElements = NULL;
        sList->numElementsAlloced = 0;
    }
    RwFree(sList);
    return TRUE;
}

RwInt32 _rwSListGetNumEntries(RwSList *sList) {
    return sList->numElementsFilled;
}

/* Destroys the list, returning its array if it holds entries (freeing it otherwise) */
void *_rwSListToArray(RwSList *sList) {
    void *array = NULL;

    if (sList->numElementsFilled != 0) {
        array = sList->listElements;
    } else if (sList->listElements != NULL) {
        RwFree(sList->listElements);
        sList->listElements = NULL;
        array = NULL;
    }
    RwFree(sList);
    return array;
}

void *_rwSListGetEntry(RwSList *sList, RwInt32 index) {
    return &sList->listElements[sList->entrySize * index];
}

void *_rwSListGetBegin(RwSList *sList) {
    return sList->listElements;
}

void *_rwSListGetEnd(RwSList *sList) {
    return &sList->listElements[sList->entrySize * sList->numElementsFilled];
}
