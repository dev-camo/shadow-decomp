/* RenderWare pipeline library: sorting an array of records by an unsigned key word inside each
 * record. Unlocking a pipeline sorts its input requirements with it. */
#include "rw/rwcore.h"

/* the key of a record: the word at keyOffset in it */
#define SORTKEY(record, keyOffset) (*(RwUInt32 *)((RwUInt8 *)(record) + (keyOffset)))

/* Ranges smaller than this many records are left to the insertion sort */
#define SORTMINRANGE 5

/* The most ranges the radix sort keeps waiting; each one splits off at a lower key bit, so 32 is
 * enough for 32-bit keys */
#define SORTMAXRANGES 32

/* A range of records still to be sorted on the key bits from bit down */
typedef struct tagStackEntry {
    /* 0x0 */ RwUInt8 *l; /* the first record */
    /* 0x4 */ RwUInt8 *r; /* the last record */
    /* 0x8 */ RwUInt32 bit;
} tagStackEntry;
CHECK_SIZEOF(tagStackEntry, 0xC);

/* Swaps two records of elementSize bytes word by word */
#define SORTSWAP(l, r, elementSize)                                                                \
    do {                                                                                           \
        RwUInt8 *_l = (RwUInt8 *)(l);                                                              \
        RwUInt8 *_r = (RwUInt8 *)(r);                                                              \
        RwUInt32 _elementSize = (elementSize);                                                     \
                                                                                                   \
        while (_elementSize >= sizeof(RwUInt32)) {                                                 \
            RwUInt32 t0 = *(RwUInt32 *)_l;                                                         \
            RwUInt32 t1 = *(RwUInt32 *)_r;                                                         \
                                                                                                   \
            *(RwUInt32 *)_r = t0;                                                                  \
            *(RwUInt32 *)_l = t1;                                                                  \
            _l += sizeof(RwUInt32);                                                                \
            _r += sizeof(RwUInt32);                                                                \
            _elementSize -= sizeof(RwUInt32);                                                      \
        }                                                                                          \
    } while (0)

/* Keeps a range for later */
#define SORTPUSH(first, last, keyBit)                                                              \
    do {                                                                                           \
        stackptr->l = (first);                                                                     \
        stackptr->r = (last);                                                                      \
        stackptr->bit = (keyBit);                                                                  \
        stackptr++;                                                                                \
    } while (0)

/* The position of the highest bit that is set in un, or -1 when none is */
static RwUInt32 _msbitpos(RwUInt32 un) {
    RwUInt32 pos;

    if (un != 0) {
        pos = 0;
        while ((un >>= 1) != 0) {
            pos++;
        }
    } else {
        pos = (RwUInt32)-1;
    }
    return pos;
}

/* Radix exchange sort of the records from first to last (inclusive) on the key bits from bit
 * down: records with the bit clear move before those with it set, then both halves are sorted
 * on the next bit. Ranges smaller than SORTMINRANGE records are left unsorted. */
static void _repartition(RwUInt8 *l, RwUInt8 *r, RwUInt32 elementSize, RwUInt32 elementKeyOffset,
                         RwUInt32 partitioningBit) {
    tagStackEntry stack[SORTMAXRANGES];
    tagStackEntry *stackptr = stack;

    SORTPUSH(l, r, partitioningBit);
    do {
        stackptr--;
        l = stackptr->l;
        r = stackptr->r;
        partitioningBit = stackptr->bit;

        do {
            RwUInt8 *savel = l;
            RwUInt8 *saver = r;
            RwUInt8 *defer_l;
            RwUInt8 *defer_r;

            /* move the records with the bit set to the end */
            do {
                while (!(SORTKEY(l, elementKeyOffset) & partitioningBit)) {
                    l += elementSize;
                    if (l > r) {
                        goto partitioned;
                    }
                }
                while (SORTKEY(r, elementKeyOffset) & partitioningBit) {
                    r -= elementSize;
                    if (l > r) {
                        goto partitioned;
                    }
                }
                SORTSWAP(l, r, elementSize);
                l += elementSize;
                r -= elementSize;
            } while (l <= r);

        partitioned:
            partitioningBit >>= 1;
            if (partitioningBit == 0) {
                break;
            }

            /* keep the upper part for later and go on with the lower one */
            defer_l = r + elementSize;
            defer_r = saver;
            if (defer_r >= defer_l + elementSize * SORTMINRANGE) {
                SORTPUSH(defer_l, defer_r, partitioningBit);
            }
            r = l - elementSize;
            l = savel;
        } while (r >= l + elementSize * SORTMINRANGE);
    } while (stackptr != stack);
}

/* Insertion sort of numElements records whose first record has the smallest key, which stops
 * every search for a record's place */
static void _insertionsort(RwUInt8 *elements, RwUInt32 numElements, RwUInt32 elementSize,
                           RwUInt32 elementKeyOffset) {
    /* Matching workaround: from the second record on, the loop advances and counts down in its
     * condition. Measured in _rx_rxRadixExchangeSort (190 words in every form): the closest
     * alternative, for (elements += elementSize; --numElements != 0; elements += elementSize),
     * differs in 4 words (a register copy becomes an add, one branch target moves and the count
     * decrement is scheduled one slot later); a for (;;) loop that advances, counts down and breaks
     * at its top differs in 64 words, and while (--numElements != 0) with the advance in the body
     * in 63. Revisit with the for form when the original loop form is found. */
    while (elements += elementSize, --numElements != 0) {
        RwUInt32 keyToPlace;
        RwUInt8 *p;

        /* swap the record down past every record before it with a larger key */
        keyToPlace = SORTKEY(elements, elementKeyOffset);
        p = elements;
        while (SORTKEY(p -= elementSize, elementKeyOffset) > keyToPlace) {
            SORTSWAP(p, p + elementSize, elementSize);
        }
    }
}

/* Sorts numElements records of elementSize bytes into ascending order of the key word at
 * elementKeyOffset, whose values lie between keyLo and keyHi: a radix sort brings the records close
 * to their places, then an insertion sort finishes */
void _rx_rxRadixExchangeSort(void *elements, RwUInt32 numElements, RwUInt32 elementSize,
                             RwUInt32 elementKeyOffset, RwUInt32 keyLo, RwUInt32 keyHi) {
    if (elements != NULL && elementKeyOffset + sizeof(RwUInt32) <= elementSize && keyLo < keyHi) {
        if (numElements > SORTMINRANGE) {
            _repartition(elements, (RwUInt8 *)elements + (numElements - 1) * elementSize,
                         elementSize, elementKeyOffset, 1 << _msbitpos(keyHi));
        }

        if (numElements > 1) {
            RwUInt32 i;
            RwUInt32 minKey;
            RwUInt32 minKeyIndex;

            /* the radix sort leaves the smallest key among the first records; move it to the
             * front so that the insertion sort below always stops */
            i = SORTMINRANGE - 1;
            if (numElements - 1 < i) {
                i = numElements - 1;
            }
            minKeyIndex = i;
            minKey = SORTKEY((RwUInt8 *)elements + i * elementSize, elementKeyOffset);
            i--;
            do {
                RwUInt32 key = SORTKEY((RwUInt8 *)elements + i * elementSize, elementKeyOffset);

                if (key < minKey) {
                    minKey = key;
                    minKeyIndex = i;
                }
            } while (i-- != 0);
            if (minKeyIndex != 0) {
                SORTSWAP(elements, (RwUInt8 *)elements + minKeyIndex * elementSize, elementSize);
            }

            _insertionsort(elements, numElements, elementSize, elementKeyOffset);
        }
    }
}
