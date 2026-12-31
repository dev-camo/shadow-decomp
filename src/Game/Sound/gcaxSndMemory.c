/* gcaxSndMemory.c (from its panics, which stay on lines 174 and 194): ARAM banks, sound heap and
 * ARAM requests, in reverse address order. gcaxSnd.h describes the exported functions. */
#include "Game/Sound/gcaxSnd.h"

static void gcaxSndResetHeap(void);
static u32 gcaxSndGetFreeSize(void);
static GcaxMemBlock *gcaxSndFindPrevBlock(GcaxMemBlock *block);

int gcaxNewAramBank(int bank, int size) {
    int result = -1;

    size = (size + 31) & ~31;
    if (bank >= 0 && bank < GCAX_BANKS && g_gcaxSndWork->aramRest >= size) {
        result = 0;
        g_gcaxSndWork->aramBank[bank].addr = g_gcaxSndWork->aramNext;
        g_gcaxSndWork->aramBank[bank].size = size;
        g_gcaxSndWork->aramNext += size;
        g_gcaxSndWork->aramRest -= size;
    }
    if (result != 0) {
        OSReport("AX SDLIB: gcaxNewAramBank(%d,%d) failed (should not happen\n", bank, size);
    }
    return result;
}

int gcaxSndLoadToneBank(int bank, u8 *file, GcaxCallback callback, void *arg, int async) {
    int request = 0;
    GcaxFileHeader *header = (GcaxFileHeader *)(file + 0x10); /* after the file header */

    if (header->magic != GCAX_MAGIC || header->kind != GCAX_KIND_MPBW) {
        return -1;
    }
    if (g_gcaxSndWork->aramBank[bank].size < header->size) {
        return -2;
    }
    if (callback == (GcaxCallback)-1) { /* no callback */
        async = 0;
        callback = 0;
    }
    request = gcaxSndCopyToAram((u32)(header + 1), g_gcaxSndWork->aramBank[bank].addr, header->size,
                                callback, arg, async);
    header = (GcaxFileHeader *)((u8 *)header + header->size + sizeof(GcaxFileHeader));
    if (header->magic != GCAX_MAGIC || header->kind != GCAX_KIND_MPBP) {
        return -3;
    }
    if (g_gcaxSndWork->bankData[bank].addr != 0) {
        gcaxSndFree((void *)g_gcaxSndWork->bankData[bank].addr);
    }
    g_gcaxSndWork->bankData[bank].addr = (u32)gcaxSndMalloc(header->size);
    if (g_gcaxSndWork->bankData[bank].addr == 0) {
        return -4;
    }
    g_gcaxSndWork->bankData[bank].size = header->size;
    memcpy((void *)g_gcaxSndWork->bankData[bank].addr, header + 1, header->size);
    return request;
}

int gcaxSndLoadSeqBank(int bank, u8 *file, GcaxCallback callback, void *arg, int notify) {
    int result = 0;
    GcaxFileHeader *header = (GcaxFileHeader *)file;

    if (header->magic != GCAX_MAGIC || header->kind != GCAX_KIND_MSB) {
        return -1;
    }
    if (callback == (GcaxCallback)-1) {
        notify = 0;
        callback = 0;
    }
    if (g_gcaxSndWork->soundData[bank].addr != 0) {
        gcaxSndFree((void *)g_gcaxSndWork->soundData[bank].addr);
    }
    g_gcaxSndWork->soundData[bank].addr = (u32)gcaxSndMalloc(header->size);
    if (g_gcaxSndWork->soundData[bank].addr == 0) {
        return -2;
    }
    g_gcaxSndWork->soundData[bank].size = header->size;
    memcpy((void *)g_gcaxSndWork->soundData[bank].addr, header + 1, header->size);
    if (notify) {
        callback(arg);
    }
    return result;
}

void gcaxSndInitHeap(u8 *base, u32 size) {
    BOOL enabled = OSDisableInterrupts();

    g_gcaxSndWork->heapHead = (GcaxMemBlock *)(((u32)base + 31) & ~31);
    size -= (32 - ((u32)base & 31)) & 31;
    size &= ~3;
    g_gcaxSndWork->heapSize = size;
    gcaxSndResetHeap();
    OSRestoreInterrupts(enabled);
}

void *gcaxSndMalloc(u32 size) {
    GcaxMemBlock *block = g_gcaxSndWork->heapHead;
    GcaxMemBlock *next;
    GcaxMemBlock *rest;
    u32 avail;
    BOOL enabled = OSDisableInterrupts();
    u32 aligned = (size + 31) & ~31;

    for (; block->next != NULL; block = block->next) {
        if (block->magic == GCAX_MEM_FREE) {
            avail = (u32)block->next - (u32)block - sizeof(GcaxMemBlock);
            if (avail >= aligned) {
                goto found;
            }
        }
    }
    OSReport("AX SDLIB: gacxSndMalloc(%d) failed (should not happen, rest=%d\n", size,
             gcaxSndGetFreeSize()); /* the message misspells the function name */
    OSRestoreInterrupts(enabled);
    return NULL;

found:
    if (avail > aligned + sizeof(GcaxMemBlock)) { /* split when the rest can hold a block */
        next = block->next;
        rest = (GcaxMemBlock *)((u8 *)(block + 1) + aligned);
        rest->magic = GCAX_MEM_FREE;
        rest->field_0x2 = 0;
        rest->next = next;
        block->next = rest;
    }
    block->magic = GCAX_MEM_USED;
    OSRestoreInterrupts(enabled);
    return block + 1;
}

void gcaxSndFree(void *ptr) {
    BOOL enabled = OSDisableInterrupts();
    GcaxMemBlock *block = (GcaxMemBlock *)ptr - 1;
    GcaxMemBlock *other;

    block->magic = GCAX_MEM_FREE;
    if (block->next != NULL) {
        other = block->next;
        if (other->magic == GCAX_MEM_FREE) {
            block->next = other->next;
        }
    }
    other = gcaxSndFindPrevBlock(block);
    if (other != NULL && other->magic == GCAX_MEM_FREE) {
        other->next = block->next;
    }
    OSRestoreInterrupts(enabled);
}

static u32 gcaxSndGetFreeSize(void) {
    u32 freeTotal = 0;
    BOOL enabled = OSDisableInterrupts();
    GcaxMemBlock *block;

    if (g_gcaxSndWork != NULL && g_gcaxSndWork->heapHead != NULL) {
        for (block = g_gcaxSndWork->heapHead; block->next != NULL; block = block->next) {
            if (block->magic == GCAX_MEM_FREE) {
                freeTotal += (u32)block->next - (u32)block - sizeof(GcaxMemBlock);
            }
        }
    }
    OSRestoreInterrupts(enabled);
    return freeTotal;
}

/* ARQ completion: frees the request slot and calls its callback. */
static void gcaxSndArqCallback(u32 request) {
    int i;

    for (i = 0; i < GCAX_ARQ_REQUESTS; i++) {
        if ((u32)&g_gcaxSndWork->requests[i] == request) {
            goto found;
        }
    }
    GCAX_PANIC("AX SDLIB: Panic: arq not found at %s:%s\n");

found:
    /* release the slot before the callback, which may post the next request */
    g_gcaxSndWork->requestBusy[i] = 0;
    if (g_gcaxSndWork->requestCallback[i] != NULL) {
        g_gcaxSndWork->requestCallback[i](g_gcaxSndWork->requestCallbackArg[i]);
    }
}

/* Claims a request slot and posts the copy of length bytes from main memory to ARAM. Returns the
 * slot, which is busy until the transfer is done. */
static int gcaxSndPostRequest(u32 source, u32 dest, u32 length, GcaxCallback callback, void *arg) {
    int i;

    for (i = 0; i < GCAX_ARQ_REQUESTS; i++) {
        if (g_gcaxSndWork->requestBusy[i] == 0) {
            goto found;
        }
    }
    GCAX_PANIC("AX SDLIB: Panic: no more at %s:%s\n");

found:
    g_gcaxSndWork->requestBusy[i] = 1;
    g_gcaxSndWork->requestCallback[i] = callback;
    g_gcaxSndWork->requestCallbackArg[i] = arg;
    ARQPostRequest(&g_gcaxSndWork->requests[i], g_gcaxSndWork->arqOwner, ARQ_TYPE_MRAM_TO_ARAM,
                   ARQ_PRIORITY_HIGH, source, dest, length, gcaxSndArqCallback);
    return i;
}

void gcaxSndCopyToAramSync(u32 source, u32 dest, u32 length, GcaxCallback callback, void *arg) {
    int i = gcaxSndPostRequest(source, dest, length, callback, arg);
    volatile u8 *busy = &g_gcaxSndWork->requestBusy[i]; /* cleared by gcaxSndArqCallback */

    while (*busy != 0) {
    }
}

int gcaxSndCopyToAram(u32 source, u32 dest, u32 length, GcaxCallback callback, void *arg,
                      int async) {
    int i = gcaxSndPostRequest(source, dest, length, callback, arg);
    volatile u8 *busy = &g_gcaxSndWork->requestBusy[i]; /* cleared by gcaxSndArqCallback */

    if (!async) {
        while (*busy != 0) {
        }
    }
    return i;
}

/* gcaxSndResetHeap, gcaxSndFindPrevBlock, gcaxSndGetFreeSize and gcaxSndPostRequest have no copy in
 * retail; their names are inferred. The RC1 prototype (disc ID GUPP8P) has them at 0x8043780C,
 * 0x80437644, 0x80437504 and 0x80437348.
 *
 * Matching workaround: the first two stand here at the end of the file. The prototype has them
 * directly above their only callers, gcaxSndInitHeap and gcaxSndFree, but there they would move the
 * panics off lines 174 and 194. Revisit if the original's line layout is recovered. */

/* Makes the whole heap one free block, ending in a used sentinel block. */
static void gcaxSndResetHeap(void) {
    BOOL enabled = OSDisableInterrupts();
    GcaxMemBlock *head = g_gcaxSndWork->heapHead;
    GcaxMemBlock *tail = (GcaxMemBlock *)((u8 *)g_gcaxSndWork->heapHead + g_gcaxSndWork->heapSize -
                                          sizeof(GcaxMemBlock));

    head->magic = GCAX_MEM_FREE;
    head->field_0x2 = 0;
    head->next = tail;
    tail->magic = GCAX_MEM_USED;
    tail->field_0x2 = 0;
    tail->next = NULL;
    OSRestoreInterrupts(enabled);
}

/* The heap block before block, or NULL when block is the first one or not in the heap. */
static GcaxMemBlock *gcaxSndFindPrevBlock(GcaxMemBlock *block) {
    GcaxMemBlock *prev = NULL;
    GcaxMemBlock *cur;

    for (cur = g_gcaxSndWork->heapHead; cur->next != NULL; cur = cur->next) {
        if (cur == block) {
            return prev;
        }
        prev = cur;
    }
    return NULL;
}
