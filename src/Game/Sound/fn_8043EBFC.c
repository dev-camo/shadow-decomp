/* Entry points of Sega's GameCube AX sound library: the checked functions for players and bank file
 * loads that the game calls. The original file name is unknown. Definitions are in reverse address
 * order (deferred inlining). Error code names are inferred from where they are returned.
 *
 * gcaxSndCheckPlayer and gcaxSndCheckLoad have no copy in retail. They are functions of their own
 * in the RC1 prototype (disc ID GUPP8P), at 0x8043C8B4 and 0x8043CBF0; their names are inferred. */
#include "Game/Sound/gcaxSnd.h"
#include <stdarg.h>
#include <string.h>

#define GCAX_ERR_PARAM 0x03000001
#define GCAX_ERR_NO_HANDLE 0x07000101  /* no free player or load request */
#define GCAX_ERR_BAD_HANDLE 0x07000102 /* not an active player or load request */
#define GCAX_ERR_NULL_HANDLE 0x07000103
#define GCAX_ERR_FILE 0x09000001 /* not a bank list file */
#define GCAX_ERR_LOAD 0x09000101
#define GCAX_ERR_NOT_READY 0x0D000001 /* the library is not set up */

/* Sets up the library with the default work area, voice and ARAM sizes */
s32 gcaxSndInit(void *buffer, s32 arg1, s32 arg2) {
    gcaxSndStartup(buffer, 48, 0xE1000, 0x800000);
    return 0;
}

/* GCAX_MIX_MODE_MONO selects the mono mix, GCAX_MIX_MODE_STEREO the stereo mix. */
s32 gcaxSndSetMixMode(s32 mode) {
    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    switch (mode) {
    case GCAX_MIX_MODE_MONO:
        gcaxSndSetMonoMix(1);
        break;
    case GCAX_MIX_MODE_STEREO:
        gcaxSndSetMonoMix(0);
        break;
    default:
        return GCAX_ERR_PARAM;
    }
    return 0;
}

/* Takes a free load request */
s32 gcaxSndOpenLoad(void **out) {
    GcaxLoad *load;
    int i;
    s32 result;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    load = g_gcaxSndWork->loads;
    for (i = 0; i < GCAX_LOADS; i++, load++) {
        if (load->used == 0) {
            goto found;
        }
    }
    return GCAX_ERR_NO_HANDLE;

found:
    memset(load, 0, sizeof(GcaxLoad));
    load->used = 1;
    *out = load;
    result = 0;
    return result;
}

/* 0 for a load request in use, else an error code */
static s32 gcaxSndCheckLoad(GcaxLoad *load) {
    int i;

    if (load == NULL) {
        return GCAX_ERR_NULL_HANDLE;
    }
    for (i = 0; i < GCAX_LOADS; i++) {
        if (load == &g_gcaxSndWork->loads[i]) {
            if (load->used == 0) {
                break;
            }
            return 0;
        }
    }
    return GCAX_ERR_BAD_HANDLE;
}

/* Sets the file and completion callback of a load request */
s32 gcaxSndSetLoadData(void *handle, u8 *file, u32 arg2, GcaxCallback callback, void *arg) {
    s32 result;
    GcaxLoad *load = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckLoad(load)) != 0) {
        return result;
    }
    load->file = file;
    load->request = -1;
    load->field_0x8 = arg2;
    load->callback = callback;
    load->arg = arg;
    return 0;
}

/* Frees a load request, first waiting for its ARAM request. requestBusy is not volatile, so the
 * optimized wait reads the flag only once and never sees it clear. */
s32 gcaxSndCloseLoad(void *handle) {
    s32 result;
    GcaxLoad *load = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckLoad(load)) != 0) {
        return result;
    }
    if (load->used && load->request >= 0) {
        while (g_gcaxSndWork->requestBusy[load->request] != 0) {
        }
    }
    load->used = 0;
    return 0;
}

/* Loads the banks of a bank list file: each 16-byte entry gives a kind (GCAX_MLT_KIND_TONE_BANK
 * for wave and parameter data, GCAX_MLT_KIND_SEQ_BANK for sound data), a bank number and the
 * offset of its data after the 0x20-byte header. */
s32 gcaxSndLoadBankList(void *handle) {
    GcaxLoad *load = handle;
    s32 result;
    s32 status;
    s32 bank;
    s32 count;
    s32 kind;
    u8 *data;
    GcaxFileHeader *header;
    GcaxFileHeader *info;
    u32 *entry;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckLoad(load)) != 0) {
        return result;
    }
    data = load->file;
    header = (GcaxFileHeader *)data;
    info = (GcaxFileHeader *)(data + 0x10);
    entry = (u32 *)(data + 0x20);
    data = load->file + 0x20;
    if (header->magic != GCAX_MAGIC || header->kind != GCAX_KIND_MLT || info->magic != GCAX_MAGIC ||
        info->kind != GCAX_KIND_MLTM) {
        return GCAX_ERR_FILE;
    }
    count = info->size >> 4;
    result = 0;
    while (count-- > 0) {
        /* an unused entry; the original does not advance past it */
        if (entry[1] == 0xFFFFFFFF) {
            continue;
        }
        kind = (entry[0] >> 24) & 0xF;
        bank = (entry[1] >> 24) & 0xF;
        status = -1;
        switch (kind) {
        case GCAX_MLT_KIND_TONE_BANK:
            status = gcaxSndLoadToneBank(bank, data + entry[2], load->callback, load->arg,
                                         g_gcaxSndWork->loadAsync);
            break;
        case GCAX_MLT_KIND_SEQ_BANK:
            status = gcaxSndLoadSeqBank(bank, data + entry[2], load->callback, load->arg,
                                        g_gcaxSndWork->loadAsync);
            break;
        }
        if (status < 0) {
            result = GCAX_ERR_LOAD;
            break;
        }
        entry += 4;
    }
    return result;
}

/* 0 for an active player, else an error code */
static s32 gcaxSndCheckPlayer(GcaxPlayer *player) {
    int i;

    if (player == NULL) {
        return GCAX_ERR_NULL_HANDLE;
    }
    for (i = 0; i < GCAX_PLAYERS; i++) {
        if (player == &g_gcaxSndWork->players[i]) {
            if (player->flags == 0) {
                break;
            }
            return 0;
        }
    }
    return GCAX_ERR_BAD_HANDLE;
}

/* Takes a free player */
s32 gcaxSndOpenPlayer(void **out) {
    GcaxPlayer *player;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    player = gcaxSndAllocPlayer();
    if (player == NULL) {
        return GCAX_ERR_NO_HANDLE;
    }
    *out = player;
    return 0;
}

/* Frees a player */
s32 gcaxSndClosePlayer(void *handle) {
    s32 result;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    gcaxSndFreePlayer(player);
    return 0;
}

/* Frees all players. The original walks 64 player slots; the calls past the eight players fail
 * the handle check. */
s32 gcaxSndCloseAllPlayers(void) {
    int i;
    GcaxPlayer *player;
    s32 result;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    player = g_gcaxSndWork->players;
    for (i = 0; i < 64; i++, player++) {
        gcaxSndClosePlayer(player);
    }
    result = 0;
    return result;
}

/* Builds a MIDI message: status, the first data byte and, for messages with two data bytes, the
 * second one. The status parameter is a byte: only then do the callers convert the status at the
 * original's place (e.g. USA (GUPE8P) 0x801F22CC). ISO C leaves va_start undefined after a
 * parameter of such a type. */
s32 gcaxSndBuildMidiMessage(void *handle, GcaxMidiMessage *msg, u8 status, ...) {
    va_list args;
    s32 result;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    va_start(args, status);
    msg->status = status;
    msg->data1 = va_arg(args, int);
    switch (status & 0xF0) {
    case GCAX_MIDI_NOTE_OFF:
    case GCAX_MIDI_NOTE_ON:
    case GCAX_MIDI_POLY_AFTERTOUCH:
    case GCAX_MIDI_CONTROL_CHANGE:
    case GCAX_MIDI_CHANNEL_AFTERTOUCH:
    case GCAX_MIDI_PITCH_BEND:
        msg->data2 = va_arg(args, int);
        break;
    default:
        msg->data2 = 0;
        break;
    }
    msg->field_0x3 = 0;
    va_end(args);
    return 0;
}

/* Queues a MIDI message built by gcaxSndBuildMidiMessage with a note priority */
s32 gcaxSndSendMidiMessage(void *handle, GcaxMidiMessage *msg, char priority) {
    s32 result;
    u32 event;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    event = ((u8)msg->status << 24) | (msg->data1 << 16) | (msg->data2 << 8) | (u8)priority;
    gcaxSndQueueMidiEvent(player, event);
    return 0;
}

/* Attempts a frame update under the library lock. The update runs only at lock count 1, so with
 * this extra lock it counts a locked frame and skips player processing (original behavior). */
s32 gcaxSndUpdateLocked(void) {
    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    gcaxSndLock();
    gcaxSndUpdateFrame();
    gcaxSndUnlock();
    return 0;
}

/* The same locked update attempt as gcaxSndUpdateLocked: player processing is skipped */
s32 gcaxSndUpdateLockedEx(s32 arg0) {
    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    gcaxSndLock();
    gcaxSndUpdateFrame();
    gcaxSndUnlock();
    return 0;
}

/* Puts the high-quality reverb on aux bus A */
s32 gcaxSndEnableAuxAReverb(s32 arg0, s32 arg1) {
    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    gcaxSndSetAuxEffect(GCAX_AUX_BUS_A, GCAX_AUX_EFFECT_REVERB_HI);
    return 0;
}

/* Removes the effect from aux bus A */
s32 gcaxSndDisableAuxAEffect(void) {
    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    gcaxSndSetAuxEffect(GCAX_AUX_BUS_A, GCAX_AUX_EFFECT_NONE);
    return 0;
}

/* Resets all channels of a player */
s32 gcaxSndResetPlayerChannels(void *handle) {
    s32 result;
    int i;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    for (i = 0; i < GCAX_CHANNELS; i++) {
        gcaxSndResetChannel(player, i);
    }
    return 0;
}

/* Resets all channels of all players */
s32 gcaxSndResetAllChannels(void) {
    int i;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    for (i = 0; i < GCAX_PLAYERS; i++) {
        gcaxSndResetPlayerChannels(&g_gcaxSndWork->players[i]);
    }
    return 0;
}

/* Starts song song of the sound data of bank bank with note priority priority */
s32 gcaxSndStartSequence(void *handle, char bank, char song, char priority) {
    s32 result;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    /* the original accepts banks up to 31 although bankData and soundData have GCAX_BANKS (16)
     * entries */
    if (bank < 0 || bank > 31) {
        return GCAX_ERR_PARAM;
    }
    if (song < 0 || song > 127) {
        return GCAX_ERR_PARAM;
    }
    gcaxSndSeqStart(player, bank, song, priority);
    return 0;
}

/* Stops the player's sequence */
s32 gcaxSndStopSequence(void *handle) {
    s32 result;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    gcaxSndSeqStop(player);
    return 0;
}

s32 fn_8043EF48(void *handle, char arg1, s32 arg2) {
    return 0;
}

/* Fades the player's pitch over time milliseconds to a shift of steps (256 per semitone;
 * gcaxSndCalcPitchScale applies them in pairs, so an odd count rounds down to the next lower even
 * step) */
s32 gcaxSndFadePitch(void *handle, s16 steps, s32 time) {
    s32 result;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    gcaxSndStartPitchFade(player, gcaxSndCalcPitchScale(steps), time);
    return 0;
}

/* Fades the player's volume to volume / 127 over time milliseconds */
s32 gcaxSndFadeVolume(void *handle, char volume, s32 time) {
    s32 result;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    if (volume < -127 || volume > 127) {
        return GCAX_ERR_PARAM;
    }
    gcaxSndStartVolumeFade(player, volume / 127.0f, time);
    return 0;
}

/* Pauses a player */
s32 gcaxSndPausePlayer(void *handle) {
    s32 result;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    gcaxSndSeqPause(player);
    return 0;
}

/* Resumes a paused player */
s32 gcaxSndResumePlayer(void *handle) {
    s32 result;
    GcaxPlayer *player = handle;

    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    if ((result = gcaxSndCheckPlayer(player)) != 0) {
        return result;
    }
    gcaxSndSeqResume(player);
    return 0;
}

/* Frees all players and shuts the library down */
s32 gcaxSndQuit(void) {
    if (g_gcaxSndWork == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    gcaxSndCloseAllPlayers();
    gcaxSndShutdown();
    return 0;
}
