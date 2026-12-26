/* Setup of Sega's GameCube AX sound library: work area and ARAM setup, the AX frame callback and
 * its frame update, and the aux effects. The original file name is unknown. Definitions are in
 * reverse address order (deferred inlining).
 *
 * gcaxSndInitEffects, gcaxSndShutdownEffects and gcaxSndNewBanks have no copy in retail. They are
 * functions of their own in the RC1 prototype (disc ID GUPP8P), at 0x8043BDEC, 0x8043BD90 and
 * 0x8043BBE8; their names are inferred. */
#include "Game/gcaxSnd.h"
#include <dolphin/mix.h>
#include <string.h>

typedef void (*GcaxAuxCallback)(void *data, void *context);

/* (defined in reverse address order, like the functions) */
static s32 lbl_805F1408; /* the caller supplied the work area */
GcaxWork *lbl_805F1404;
static void *lbl_805F1400; /* the work area allocation */

/* Allocates the work area (unless the caller supplies one), puts the sound heap after it and sets
 * the default aux effect parameters */
void gcaxSndInitWork(void *buffer, u32 size) {
    void *memory;
    BOOL enabled = OSDisableInterrupts();
    u8 *heap;
    u32 heapSize;

    if (buffer != NULL) {
        lbl_805F1408 = 1;
        memory = buffer;
    } else {
        memory = OSAllocFromHeap(__OSCurrHeap, size);
    }
    if (memory == NULL) {
        OSReport("AX SDLIB: Panic: cannot allocate memory (%d)\n", size);
        for (;;) {
        }
    }
    OSReport("AX SDLIB: allocated (%d)\n", size);
    lbl_805F1400 = memory;
    lbl_805F1404 = (GcaxWork *)(((u32)memory + 31) & ~31);
    lbl_805F1404->active = 0;
    lbl_805F1404->inCallback = 0;
    OSRestoreInterrupts(enabled);

    memset(lbl_805F1404, 0, sizeof(GcaxWork));
    heap = (u8 *)(((u32)lbl_805F1404 + sizeof(GcaxWork) + 31) & ~31);
    heapSize = size - (heap - (u8 *)memory);
    fn_8043AEBC(heap, heapSize);

    lbl_805F1404->reverbStd.tempDisableFX = 0;
    lbl_805F1404->reverbStd.time = 3.0f;
    lbl_805F1404->reverbStd.preDelay = 0.1f;
    lbl_805F1404->reverbStd.damping = 0.5f;
    lbl_805F1404->reverbStd.coloration = 0.5f;
    lbl_805F1404->reverbStd.mix = 0.5f;
    lbl_805F1404->reverbHi.tempDisableFX = 0;
    lbl_805F1404->reverbHi.time = 3.0f;
    lbl_805F1404->reverbHi.preDelay = 0.1f;
    lbl_805F1404->reverbHi.damping = 0.5f;
    lbl_805F1404->reverbHi.coloration = 0.5f;
    lbl_805F1404->reverbHi.crosstalk = 0.3f;
    lbl_805F1404->reverbHi.mix = 0.5f;
    lbl_805F1404->chorus.baseDelay = 15;
    lbl_805F1404->chorus.variation = 0;
    lbl_805F1404->chorus.period = 500;
    lbl_805F1404->delay.delay[0] = 500;
    lbl_805F1404->delay.delay[1] = 500;
    lbl_805F1404->delay.delay[2] = 500;
    lbl_805F1404->delay.feedback[0] = 50;
    lbl_805F1404->delay.feedback[1] = 50;
    lbl_805F1404->delay.feedback[2] = 50;
    lbl_805F1404->delay.output[0] = 100;
    lbl_805F1404->delay.output[1] = 100;
    lbl_805F1404->delay.output[2] = 100;
}

/* Sets up the aux effects */
static void gcaxSndInitEffects(void) {
    AXFXReverbStdInit(&lbl_805F1404->reverbStd);
    AXFXReverbHiInit(&lbl_805F1404->reverbHi);
    AXFXChorusInit(&lbl_805F1404->chorus);
    AXFXDelayInit(&lbl_805F1404->delay);
}

/* Shuts the aux effects down */
static void gcaxSndShutdownEffects(void) {
    AXFXReverbStdShutdown(&lbl_805F1404->reverbStd);
    AXFXReverbHiShutdown(&lbl_805F1404->reverbHi);
    AXFXChorusShutdown(&lbl_805F1404->chorus);
    AXFXDelayShutdown(&lbl_805F1404->delay);
}

/* Sets up the voices and the aux effects */
void gcaxSndInitVoicesAndEffects(void) {
    fn_8043D61C();
    AXFXSetHooks(gcaxSndMalloc, fn_8043ACE8);
    gcaxSndInitEffects();
}

/* Sets the ARAM bank sizes, reserves ARAM for every bank that has one and reports the rest */
static void gcaxSndNewBanks(void) {
    int i;

    lbl_805F1404->config[0] = 0x7D000;
    lbl_805F1404->config[1] = 0x704E0;
    lbl_805F1404->config[2] = 0x57E40;
    lbl_805F1404->config[3] = 0x61A80;
    lbl_805F1404->config[4] = 0x57E40;
    lbl_805F1404->config[5] = 0x57E40;
    lbl_805F1404->config[6] = 0x222E0;
    lbl_805F1404->config[7] = 0x186A0;
    lbl_805F1404->config[8] = 0x29820;
    lbl_805F1404->config[9] = 0x30D40;
    lbl_805F1404->config[10] = 0x3A980;
    lbl_805F1404->config[11] = 0x5DC0;
    lbl_805F1404->config[12] = 0x61A80;
    lbl_805F1404->config[13] = 0x9C40;
    /* the original sets config[0..13] here and fn_8043B25C then overwrites config[0..15] and
     * field_0x13A44 */
    fn_8043B25C();
    for (i = 0; i < GCAX_BANKS; i++) {
        if (lbl_805F1404->config[i] != 0) {
            gcaxNewAramBank(i, (lbl_805F1404->config[i] + 31) & ~31);
        }
    }
    OSReport("AX SDLIB: aramRest=%d\n", lbl_805F1404->aramRest);
}

/* Sets up the library: the work area and sound heap in size bytes of buffer (allocated when
 * NULL), maxVoices voices and aramSize bytes of ARAM, starting with 0x500 bytes of silence and
 * the default ARAM banks */
s32 gcaxSndStartup(void *buffer, s32 maxVoices, u32 size, u32 aramSize) {
    u8 *silence;

    gcaxSndInitWork(buffer, size);
    lbl_805F1404->size = sizeof(GcaxWork);
    lbl_805F1404->field_0x2C = 0.0f;
    lbl_805F1404->arqOwner = 15;
    lbl_805F1404->maxVoices = maxVoices;
    lbl_805F1404->aramSize = aramSize;
    lbl_805F1404->aramBase = ARAlloc(lbl_805F1404->aramSize);
    lbl_805F1404->aramNext = (lbl_805F1404->aramBase + 31) & ~31;
    lbl_805F1404->aramRest =
        lbl_805F1404->aramSize - (lbl_805F1404->aramNext - lbl_805F1404->aramBase);

    silence = (u8 *)(((u32)lbl_805F1404->silence + 31) & ~31);
    memset(silence, 0, 0x500);
    fn_8043AB6C((u32)silence, lbl_805F1404->aramNext, 0x500, NULL, NULL);
    lbl_805F1404->silenceAddr = lbl_805F1404->aramNext;
    lbl_805F1404->aramNext += 0x500;
    lbl_805F1404->aramRest -= 0x500;

    lbl_805F1404->field_0x13A44 = 1.0f;
    gcaxSndNewBanks();
    lbl_805F1404->field_0x44 = 1;
    gcaxSndInitVoicesAndEffects();
    lbl_805F1404->active = 1;
    return 0;
}

/* Shuts the library down: stops the frame updates and the aux effects and frees the work area
 * (unless the caller supplied it) and the ARAM */
void gcaxSndShutdown(void) {
    BOOL enabled;
    u32 length;

    if (lbl_805F1404 != NULL) {
        enabled = OSDisableInterrupts();
        lbl_805F1404->active = 0;
        lbl_805F1404->lock++;
        OSRestoreInterrupts(enabled);
    }
    /* the original shuts the effects down outside the lbl_805F1404 != NULL checks */
    gcaxSndShutdownEffects();
    if (lbl_805F1404 != NULL) {
        lbl_805F1404 = NULL;
        if (lbl_805F1408 != 0) {
            lbl_805F1408 = 0;
        } else {
            OSFreeToHeap(__OSCurrHeap, lbl_805F1400);
        }
        lbl_805F1400 = NULL;
        ARFree(&length);
    }
}

/* The frame update: player messages, fades, voice updates and finished notes of every player */
void gcaxSndUpdateFrame(void) {
    int i;

    if (lbl_805F1404 == NULL || lbl_805F1404->active == 0) {
        return;
    }
    gcaxSndLock();
    if (lbl_805F1404->lock != 1) {
        lbl_805F1404->lockedFrames++;
        gcaxSndUnlock();
        return;
    }
    lbl_805F1404->prevTime = lbl_805F1404->time;
    lbl_805F1404->time = OSGetTime();
    lbl_805F1404->numNotes = fn_8043BB18();
    lbl_805F1404->numVoices = fn_8043D49C();
    for (i = 0; i < GCAX_PLAYERS; i++) {
        if (lbl_805F1404->players[i].flags & GCAX_PLAYER_IN_USE) {
            gcaxSndSeqUpdate(&lbl_805F1404->players[i]);
            fn_8043DD14(&lbl_805F1404->players[i]);
        }
        fn_8043D99C(&lbl_805F1404->players[i]);
        fn_8043D870(&lbl_805F1404->players[i]);
        fn_8043DAB0(&lbl_805F1404->players[i]);
        fn_8043DA0C(&lbl_805F1404->players[i]);
        fn_8043B5FC(&lbl_805F1404->players[i].notes);
    }
    lbl_805F1404->numNotes = fn_8043BB18();
    lbl_805F1404->numVoices = fn_8043D49C();
    gcaxSndUnlock();
}

void gcaxSndSetMonoMix(s32 mono) {
    lbl_805F1404->monoMix = mono ? TRUE : FALSE;
}

/* Sets the AX mode: 0 stereo, else Dolby Pro Logic II */
void gcaxSndSetSurroundMode(s32 surround) {
    lbl_805F1404->auxMix = surround ? TRUE : FALSE;
    if (surround) {
        AXSetMode(2);
    } else {
        AXSetMode(0);
    }
}

/* The AX frame callback. With inCallback set, the frame update runs with interrupts enabled. */
void gcaxSndAxCallback(void) {
    if (lbl_805F1404 != NULL && lbl_805F1404->inCallback) {
        lbl_805F1404->callbackCount++;
        OSEnableInterrupts();
        if (lbl_805F1404 != NULL && lbl_805F1404->active != 0) {
            gcaxSndUpdateFrame();
            lbl_805F1404->frames++;
        }
        OSDisableInterrupts();
        MIXUpdateSettings();
    } else {
        if (lbl_805F1404 != NULL && lbl_805F1404->active != 0) {
            gcaxSndUpdateFrame();
        }
        MIXUpdateSettings();
    }
}

/* Puts an effect on an aux bus (0: A, 1: B): 0 none, 1 standard reverb, 2 high-quality reverb,
 * 3 chorus, 4 delay */
void gcaxSndSetAuxEffect(s32 bus, s32 effect) {
    GcaxAuxCallback callback;
    void *context;

    switch (effect) {
    default:
        return;
    case 0:
        callback = NULL;
        context = NULL;
        break;
    case 1:
        callback = (GcaxAuxCallback)AXFXReverbStdCallback;
        context = &lbl_805F1404->reverbStd;
        break;
    case 2:
        callback = (GcaxAuxCallback)AXFXReverbHiCallback;
        context = &lbl_805F1404->reverbHi;
        break;
    case 3:
        callback = (GcaxAuxCallback)AXFXChorusCallback;
        context = &lbl_805F1404->chorus;
        break;
    case 4:
        callback = (GcaxAuxCallback)AXFXDelayCallback;
        context = &lbl_805F1404->delay;
        break;
    }
    switch (bus) {
    case 0:
        AXRegisterAuxACallback(callback, context);
        break;
    case 1:
        AXRegisterAuxBCallback(callback, context);
        break;
    }
}
