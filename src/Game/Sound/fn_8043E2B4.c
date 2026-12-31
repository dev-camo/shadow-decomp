/* Setup of Sega's GameCube AX sound library: work area and ARAM setup, the AX frame callback and
 * its frame update, and the aux effects. The original file name is unknown. Definitions are in
 * reverse address order (deferred inlining).
 *
 * gcaxSndInitEffects, gcaxSndShutdownEffects and gcaxSndNewBanks have no copy in retail. They are
 * functions of their own in the RC1 prototype (disc ID GUPP8P), at 0x8043BDEC, 0x8043BD90 and
 * 0x8043BBE8; their names are inferred. */
#include "Game/Sound/gcaxSnd.h"
#include <dolphin/mix.h>
#include <string.h>

typedef void (*GcaxAuxCallback)(void *data, void *context);

/* (defined in reverse address order, like the functions) */
static s32 s_workExternal; /* the caller supplied the work area */
GcaxWork *g_gcaxSndWork;
static void *s_workBuffer; /* the work area allocation */

/* Allocates the work area (unless the caller supplies one), puts the sound heap after it and sets
 * the default aux effect parameters */
void gcaxSndInitWork(void *buffer, u32 size) {
    void *memory;
    BOOL enabled = OSDisableInterrupts();
    u8 *heap;
    u32 heapSize;

    if (buffer != NULL) {
        s_workExternal = 1;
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
    s_workBuffer = memory;
    g_gcaxSndWork = (GcaxWork *)(((u32)memory + 31) & ~31);
    /* cppcheck-suppress-begin nullPointerRedundantCheck ; the loop above never ends */
    g_gcaxSndWork->active = 0;
    g_gcaxSndWork->inCallback = 0;
    /* cppcheck-suppress-end nullPointerRedundantCheck */
    OSRestoreInterrupts(enabled);

    memset(g_gcaxSndWork, 0, sizeof(GcaxWork));
    heap = (u8 *)(((u32)g_gcaxSndWork + sizeof(GcaxWork) + 31) & ~31);
    heapSize = size - (heap - (u8 *)memory);
    gcaxSndInitHeap(heap, heapSize);

    g_gcaxSndWork->reverbStd.tempDisableFX = 0;
    g_gcaxSndWork->reverbStd.time = 3.0f;
    g_gcaxSndWork->reverbStd.preDelay = 0.1f;
    g_gcaxSndWork->reverbStd.damping = 0.5f;
    g_gcaxSndWork->reverbStd.coloration = 0.5f;
    g_gcaxSndWork->reverbStd.mix = 0.5f;
    g_gcaxSndWork->reverbHi.tempDisableFX = 0;
    g_gcaxSndWork->reverbHi.time = 3.0f;
    g_gcaxSndWork->reverbHi.preDelay = 0.1f;
    g_gcaxSndWork->reverbHi.damping = 0.5f;
    g_gcaxSndWork->reverbHi.coloration = 0.5f;
    g_gcaxSndWork->reverbHi.crosstalk = 0.3f;
    g_gcaxSndWork->reverbHi.mix = 0.5f;
    g_gcaxSndWork->chorus.baseDelay = 15;
    g_gcaxSndWork->chorus.variation = 0;
    g_gcaxSndWork->chorus.period = 500;
    g_gcaxSndWork->delay.delay[0] = 500;
    g_gcaxSndWork->delay.delay[1] = 500;
    g_gcaxSndWork->delay.delay[2] = 500;
    g_gcaxSndWork->delay.feedback[0] = 50;
    g_gcaxSndWork->delay.feedback[1] = 50;
    g_gcaxSndWork->delay.feedback[2] = 50;
    g_gcaxSndWork->delay.output[0] = 100;
    g_gcaxSndWork->delay.output[1] = 100;
    g_gcaxSndWork->delay.output[2] = 100;
}

/* Sets up the aux effects */
static void gcaxSndInitEffects(void) {
    AXFXReverbStdInit(&g_gcaxSndWork->reverbStd);
    AXFXReverbHiInit(&g_gcaxSndWork->reverbHi);
    AXFXChorusInit(&g_gcaxSndWork->chorus);
    AXFXDelayInit(&g_gcaxSndWork->delay);
}

/* Shuts the aux effects down */
static void gcaxSndShutdownEffects(void) {
    AXFXReverbStdShutdown(&g_gcaxSndWork->reverbStd);
    AXFXReverbHiShutdown(&g_gcaxSndWork->reverbHi);
    AXFXChorusShutdown(&g_gcaxSndWork->chorus);
    AXFXDelayShutdown(&g_gcaxSndWork->delay);
}

/* Sets up the voices and the aux effects */
void gcaxSndInitVoicesAndEffects(void) {
    gcaxSndInitVoices();
    AXFXSetHooks(gcaxSndMalloc, gcaxSndFree);
    gcaxSndInitEffects();
}

/* Sets the ARAM bank sizes, reserves ARAM for every bank that has one and reports the rest */
static void gcaxSndNewBanks(void) {
    int i;

    g_gcaxSndWork->config[0] = 0x7D000;
    g_gcaxSndWork->config[1] = 0x704E0;
    g_gcaxSndWork->config[2] = 0x57E40;
    g_gcaxSndWork->config[3] = 0x61A80;
    g_gcaxSndWork->config[4] = 0x57E40;
    g_gcaxSndWork->config[5] = 0x57E40;
    g_gcaxSndWork->config[6] = 0x222E0;
    g_gcaxSndWork->config[7] = 0x186A0;
    g_gcaxSndWork->config[8] = 0x29820;
    g_gcaxSndWork->config[9] = 0x30D40;
    g_gcaxSndWork->config[10] = 0x3A980;
    g_gcaxSndWork->config[11] = 0x5DC0;
    g_gcaxSndWork->config[12] = 0x61A80;
    g_gcaxSndWork->config[13] = 0x9C40;
    /* the original sets config[0..13] here and gcaxSndInitDefaults then overwrites config[0..15]
     * and seqTickScale */
    gcaxSndInitDefaults();
    for (i = 0; i < GCAX_BANKS; i++) {
        if (g_gcaxSndWork->config[i] != 0) {
            gcaxNewAramBank(i, (g_gcaxSndWork->config[i] + 31) & ~31);
        }
    }
    OSReport("AX SDLIB: aramRest=%d\n", g_gcaxSndWork->aramRest);
}

/* Sets up the library: the work area and sound heap in size bytes of buffer (allocated when
 * NULL), maxVoices voices and aramSize bytes of ARAM, starting with 0x500 bytes of silence and
 * the default ARAM banks */
s32 gcaxSndStartup(void *buffer, s32 maxVoices, u32 size, u32 aramSize) {
    u8 *silence;

    gcaxSndInitWork(buffer, size);
    g_gcaxSndWork->size = sizeof(GcaxWork);
    g_gcaxSndWork->masterGainDb = 0.0f;
    g_gcaxSndWork->arqOwner = 15;
    g_gcaxSndWork->maxVoices = maxVoices;
    g_gcaxSndWork->aramSize = aramSize;
    g_gcaxSndWork->aramBase = ARAlloc(g_gcaxSndWork->aramSize);
    g_gcaxSndWork->aramNext = (g_gcaxSndWork->aramBase + 31) & ~31;
    g_gcaxSndWork->aramRest =
        g_gcaxSndWork->aramSize - (g_gcaxSndWork->aramNext - g_gcaxSndWork->aramBase);

    silence = (u8 *)(((u32)g_gcaxSndWork->silence + 31) & ~31);
    memset(silence, 0, 0x500);
    gcaxSndCopyToAramSync((u32)silence, g_gcaxSndWork->aramNext, 0x500, NULL, NULL);
    g_gcaxSndWork->silenceAddr = g_gcaxSndWork->aramNext;
    g_gcaxSndWork->aramNext += 0x500;
    g_gcaxSndWork->aramRest -= 0x500;

    g_gcaxSndWork->seqTickScale = 1.0f;
    gcaxSndNewBanks();
    g_gcaxSndWork->pauseKeepsNotes = 1;
    gcaxSndInitVoicesAndEffects();
    g_gcaxSndWork->active = 1;
    return 0;
}

/* Shuts the library down: stops the frame updates and the aux effects and frees the work area
 * (unless the caller supplied it) and the ARAM */
void gcaxSndShutdown(void) {
    BOOL enabled;
    u32 length;

    if (g_gcaxSndWork != NULL) {
        enabled = OSDisableInterrupts();
        g_gcaxSndWork->active = 0;
        g_gcaxSndWork->lock++;
        OSRestoreInterrupts(enabled);
    }
    /* the original shuts the effects down outside the g_gcaxSndWork != NULL checks */
    gcaxSndShutdownEffects();
    if (g_gcaxSndWork != NULL) {
        g_gcaxSndWork = NULL;
        if (s_workExternal != 0) {
            s_workExternal = 0;
        } else {
            OSFreeToHeap(__OSCurrHeap, s_workBuffer);
        }
        s_workBuffer = NULL;
        ARFree(&length);
    }
}

/* The frame update: player messages, fades, voice updates and finished notes of every player */
void gcaxSndUpdateFrame(void) {
    int i;

    if (g_gcaxSndWork == NULL || g_gcaxSndWork->active == 0) {
        return;
    }
    gcaxSndLock();
    if (g_gcaxSndWork->lock != 1) {
        g_gcaxSndWork->lockedFrames++;
        gcaxSndUnlock();
        return;
    }
    g_gcaxSndWork->prevTime = g_gcaxSndWork->time;
    g_gcaxSndWork->time = OSGetTime();
    g_gcaxSndWork->numNotes = gcaxSndGetActiveNoteCount();
    g_gcaxSndWork->numVoices = gcaxSndGetUsedVoiceCount();
    for (i = 0; i < GCAX_PLAYERS; i++) {
        if (g_gcaxSndWork->players[i].flags & GCAX_PLAYER_IN_USE) {
            gcaxSndSeqUpdate(&g_gcaxSndWork->players[i]);
            gcaxSndProcessMidiEvents(&g_gcaxSndWork->players[i]);
        }
        gcaxSndStepVolumeFade(&g_gcaxSndWork->players[i]);
        gcaxSndStepPitchFade(&g_gcaxSndWork->players[i]);
        gcaxSndRefreshChannels(&g_gcaxSndWork->players[i]);
        gcaxSndUpdatePlayerVoices(&g_gcaxSndWork->players[i]);
        gcaxSndCleanupFinishedNotes(&g_gcaxSndWork->players[i].notes);
    }
    g_gcaxSndWork->numNotes = gcaxSndGetActiveNoteCount();
    g_gcaxSndWork->numVoices = gcaxSndGetUsedVoiceCount();
    gcaxSndUnlock();
}

void gcaxSndSetMonoMix(s32 mono) {
    g_gcaxSndWork->monoMix = mono ? TRUE : FALSE;
}

/* Sets the AX mode: 0 stereo, else Dolby Pro Logic II */
void gcaxSndSetSurroundMode(s32 surround) {
    g_gcaxSndWork->auxMix = surround ? TRUE : FALSE;
    if (surround) {
        AXSetMode(AX_MODE_DPL2);
    } else {
        AXSetMode(AX_MODE_STEREO);
    }
}

/* The AX frame callback. With inCallback set, the frame update runs with interrupts enabled. */
void gcaxSndAxCallback(void) {
    if (g_gcaxSndWork != NULL && g_gcaxSndWork->inCallback) {
        g_gcaxSndWork->callbackCount++;
        OSEnableInterrupts();
        if (g_gcaxSndWork != NULL && g_gcaxSndWork->active != 0) {
            gcaxSndUpdateFrame();
            g_gcaxSndWork->frames++;
        }
        OSDisableInterrupts();
        MIXUpdateSettings();
    } else {
        if (g_gcaxSndWork != NULL && g_gcaxSndWork->active != 0) {
            gcaxSndUpdateFrame();
        }
        MIXUpdateSettings();
    }
}

/* Puts an effect on an aux bus (GCAX_AUX_BUS_A or GCAX_AUX_BUS_B): none, standard reverb,
 * high-quality reverb, chorus, or delay. */
void gcaxSndSetAuxEffect(s32 bus, s32 effect) {
    GcaxAuxCallback callback;
    void *context;

    switch (effect) {
    default:
        return;
    case GCAX_AUX_EFFECT_NONE:
        callback = NULL;
        context = NULL;
        break;
    case GCAX_AUX_EFFECT_REVERB_STD:
        callback = (GcaxAuxCallback)AXFXReverbStdCallback;
        context = &g_gcaxSndWork->reverbStd;
        break;
    case GCAX_AUX_EFFECT_REVERB_HI:
        callback = (GcaxAuxCallback)AXFXReverbHiCallback;
        context = &g_gcaxSndWork->reverbHi;
        break;
    case GCAX_AUX_EFFECT_CHORUS:
        callback = (GcaxAuxCallback)AXFXChorusCallback;
        context = &g_gcaxSndWork->chorus;
        break;
    case GCAX_AUX_EFFECT_DELAY:
        callback = (GcaxAuxCallback)AXFXDelayCallback;
        context = &g_gcaxSndWork->delay;
        break;
    }
    switch (bus) {
    case GCAX_AUX_BUS_A:
        AXRegisterAuxACallback(callback, context);
        break;
    case GCAX_AUX_BUS_B:
        AXRegisterAuxBCallback(callback, context);
        break;
    }
}
