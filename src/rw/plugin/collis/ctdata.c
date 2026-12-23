/* RenderWare collision plugin (plugin ID 0x11D): collision trees and their stream format (chunk
 * 0x2C, and the older format that came before version 0x36001). */
#include "rw/rpcollis.h"
#include "rw/rpworld.h"
#include "layout_check.h"

#define rwMEMHINT_COLLTREE (rwMEMHINTDUR_EVENT | rwID_COLLTREE)

/* the layout of the tree's STRUCT chunk */
typedef struct RpCollTreeStreamHeader {
    RwUInt32 flags;
    RwV3d inf;
    RwV3d sup;
    RwUInt32 numEntries;
    RwUInt32 numSplits;
} RpCollTreeStreamHeader;
CHECK_SIZEOF(RpCollTreeStreamHeader, 0x24);

/* Allocates a tree with room for numSplits splits and, with rpCOLLTREE_TRIANGLEMAP, a triangle map
 * after it. The compiler expanded this function where it is used. A debug build of another GameCube
 * game with this version of the library has it as a function of its own, with this name and these
 * parameters. It is not static there; this game has no copy of it. */
static inline RpCollTree *_rpCollTreeCreate(RwUInt16 numEntries, RwUInt16 numSplits, RwBBox *bbox,
                                            RwUInt32 flags) {
    RwUInt32 size;
    RpCollTree *tree;
    RwUInt8 *mem;

    size = sizeof(RpCollTree);
    if (numSplits != 0) {
        size += numSplits * sizeof(RpCollSplit) + 15;
    }
    if (flags & rpCOLLTREE_TRIANGLEMAP) {
        size += numEntries * sizeof(RwUInt16) + 1;
    }
    mem = RwMalloc(size, rwMEMHINT_COLLTREE);
    if (mem == NULL) {
        RWERRORPLUGIN(rpID_COLLISPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    tree = (RpCollTree *)mem;
    tree->flags = flags;
    tree->numEntries = numEntries;
    tree->numSplits = numSplits;
    tree->bbox = *bbox;
    mem += sizeof(RpCollTree);
    if (numSplits != 0) {
        mem = (RwUInt8 *)(((RwUInt32)mem + 15) & ~15);
        tree->splits = (RpCollSplit *)mem;
        mem += numSplits * sizeof(RpCollSplit);
    } else {
        tree->splits = NULL;
    }
    if (flags & rpCOLLTREE_TRIANGLEMAP) {
        tree->map = (RwUInt16 *)(((RwUInt32)mem + 1) & ~1);
    } else {
        tree->map = NULL;
    }
    return tree;
}

void _rpCollTreeDestroy(RpCollTree *tree) {
    RwFree(tree);
}

/* The stream size of a tree, without the header of its own chunk */
RwUInt32 _rpCollTreeStreamGetSize(const RpCollTree *tree) {
    RwUInt32 size =
        rwCHUNKHEADERSIZE + sizeof(RpCollTreeStreamHeader) + tree->numSplits * sizeof(RpCollSplit);

    if (tree->flags & rpCOLLTREE_TRIANGLEMAP) {
        size += tree->numEntries * sizeof(RwUInt16);
    }
    return size;
}

const RpCollTree *_rpCollTreeStreamWrite(const RpCollTree *tree, RwStream *stream) {
    RwUInt32 size;
    RpCollTreeStreamHeader streamCollTree;
    RwUInt32 i;

    size = _rpCollTreeStreamGetSize(tree);
    if (_rwStreamWriteVersionedChunkHeader(stream, rwID_COLLTREE, size, RW_STREAM_VERSION,
                                           RW_STREAM_BUILD) == NULL) {
        return NULL;
    }
    if (_rwStreamWriteVersionedChunkHeader(stream, rwID_STRUCT, size - rwCHUNKHEADERSIZE,
                                           RW_STREAM_VERSION, RW_STREAM_BUILD) == NULL) {
        return NULL;
    }
    streamCollTree.inf = tree->bbox.inf;
    streamCollTree.sup = tree->bbox.sup;
    streamCollTree.flags = tree->flags;
    streamCollTree.numEntries = tree->numEntries;
    streamCollTree.numSplits = tree->numSplits;
    RwMemLittleEndian32(&streamCollTree, sizeof(streamCollTree));
    if (RwStreamWrite(stream, &streamCollTree, sizeof(streamCollTree)) == NULL) {
        return NULL;
    }
    if (tree->numSplits != 0) {
        for (i = 0; i < tree->numSplits; i++) {
            RpCollSplit temp = tree->splits[i];

            RwMemLittleEndian16(&temp.leftSector.index, sizeof(RwUInt16));
            RwMemLittleEndian16(&temp.rightSector.index, sizeof(RwUInt16));
            RwMemLittleEndian32(&temp.leftSector.value, sizeof(RwReal));
            RwMemLittleEndian32(&temp.rightSector.value, sizeof(RwReal));
            if (RwStreamWrite(stream, &temp, sizeof(temp)) == NULL) {
                return NULL;
            }
        }
    }
    if (tree->flags & rpCOLLTREE_TRIANGLEMAP) {
        if (RwStreamWriteInt16(stream, (RwInt16 *)tree->map, tree->numEntries * sizeof(RwUInt16)) ==
            NULL) {
            return NULL;
        }
    }
    return tree;
}

RpCollTree *_rpCollTreeStreamRead(RwStream *stream) {
    RpCollTree *tree;
    RwUInt32 version;
    RpCollTreeStreamHeader streamCollTree;
    RwBBox bbox;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, NULL, &version)) {
        return NULL;
    }
    if (RwStreamRead(stream, &streamCollTree, sizeof(streamCollTree)) != sizeof(streamCollTree)) {
        return NULL;
    }
    RwMemNative32(&streamCollTree, sizeof(streamCollTree));
    bbox.inf = streamCollTree.inf;
    bbox.sup = streamCollTree.sup;
    tree = _rpCollTreeCreate(streamCollTree.numEntries, streamCollTree.numSplits, &bbox,
                             streamCollTree.flags);
    if (tree == NULL) {
        return NULL;
    }
    if (tree->numSplits != 0) {
        RwUInt32 size;
        RwUInt32 i;
        RpCollSplit *split;

        size = tree->numSplits * sizeof(RpCollSplit);
        if (RwStreamRead(stream, tree->splits, size) != size) {
            _rpCollTreeDestroy(tree);
            return NULL;
        }
        split = tree->splits;
        for (i = 0; i < tree->numSplits; i++, split++) {
            RwMemNative16(&split->leftSector.index, sizeof(RwUInt16));
            RwMemNative16(&split->rightSector.index, sizeof(RwUInt16));
            RwMemNative32(&split->leftSector.value, sizeof(RwReal));
            RwMemNative32(&split->rightSector.value, sizeof(RwReal));
        }
    }
    if (tree->flags & rpCOLLTREE_TRIANGLEMAP) {
        if (RwStreamReadInt16(stream, (RwInt16 *)tree->map, tree->numEntries * sizeof(RwUInt16)) ==
            NULL) {
            _rpCollTreeDestroy(tree);
            return NULL;
        }
    }
    return tree;
}

/* Reads a tree in the format older than version 0x36001: each split is two words of branch types
 * and indices and the two extents, and the leaves are rebuilt by walking the tree. *failConv is set
 * when a leaf is too large for this format. */
RpCollTree *_rpCollTreeStreamReadPre36001(RwStream *stream, RwUInt32 numEntries, RwUInt32 numSplits,
                                          RwBBox *bbox, RwBool *failConv) {
    RpCollTree *tree;
    RpCollSplit *split;
    RwUInt32 i;
    RpCollSector start;
    RpCollSector *curr;
    RpCollSector *stack[33];
    RwUInt32 nStack;

    *failConv = FALSE;
    tree = _rpCollTreeCreate(numEntries, numSplits, bbox, rpCOLLTREE_TRIANGLEMAP);
    if (tree == NULL) {
        return NULL;
    }
    if (tree->numSplits != 0) {
        split = tree->splits;
        for (i = 0; i < tree->numSplits; i++, split++) {
            RwUInt32 types;
            RwUInt32 indices;
            RwUInt32 leftType;
            RwUInt32 rightType;

            if (RwStreamReadInt32(stream, (RwInt32 *)&types, sizeof(types)) == NULL ||
                RwStreamReadInt32(stream, (RwInt32 *)&indices, sizeof(indices)) == NULL ||
                RwStreamReadReal(stream, &split->leftSector.value, sizeof(RwReal)) == NULL ||
                RwStreamReadReal(stream, &split->rightSector.value, sizeof(RwReal)) == NULL) {
                _rpCollTreeDestroy(tree);
                return NULL;
            }
            split->rightSector.type = types >> 16;
            split->leftSector.type = split->rightSector.type | 1;
            split->rightSector.index = indices;
            split->leftSector.index = indices >> 16;
            /* a branch of type 2 is another split; the leaves are read below */
            leftType = (types >> 8) & 0xFF;
            if (leftType == 2) {
                split->leftSector.contents = 0xFF;
            } else {
                split->leftSector.contents = 0;
            }
            rightType = types & 0xFF;
            if (rightType == 2) {
                split->rightSector.contents = 0xFF;
            } else {
                split->rightSector.contents = 0;
            }
        }

        /* the leaves follow in tree order: give each its triangle count and first index */
        start.contents = 0xFF;
        start.index = 0;
        curr = &start;
        nStack = 1;
        while (nStack != 0) {
            if (curr->contents != 0xFF) {
                RwUInt32 data;
                RwUInt16 count;

                if (RwStreamReadInt32(stream, (RwInt32 *)&data, sizeof(data)) == NULL) {
                    _rpCollTreeDestroy(tree);
                    return NULL;
                }
                count = data >> 16;
                if (count > 0xEF) {
                    *failConv = TRUE;
                    _rpCollTreeDestroy(tree);
                    RWERRORPLUGIN(rpID_COLLISPLUGIN, (1));
                    return NULL;
                }
                curr->contents = count;
                nStack--;
                curr->index = data;
                curr = stack[nStack];
            } else {
                split = &tree->splits[curr->index];
                stack[nStack++] = &split->rightSector;
                curr = &split->leftSector;
            }
        }
    } else {
        if (RwStreamSkip(stream, sizeof(RwInt32)) == NULL) {
            _rpCollTreeDestroy(tree);
            return NULL;
        }
    }
    if (tree->flags & rpCOLLTREE_TRIANGLEMAP) {
        RwUInt32 i;

        for (i = 0; i < tree->numEntries; i++) {
            RwInt32 index;

            if (RwStreamReadInt32(stream, &index, sizeof(index)) == NULL) {
                _rpCollTreeDestroy(tree);
                return NULL;
            }
            tree->map[i] = index;
        }
    }
    return tree;
}
