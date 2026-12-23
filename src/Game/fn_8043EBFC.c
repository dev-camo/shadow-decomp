/* Entry points of Sega's GameCube AX sound library: the checked functions for players and bank file
 * loads that the game calls. The original file name is unknown. Definitions are in reverse address
 * order (deferred inlining). Error code names are inferred from where they are returned. */
#include "Game/gcaxSnd.h"
#include <stdarg.h>
#include <string.h>

#define GCAX_ERR_PARAM 0x03000001
#define GCAX_ERR_NO_HANDLE 0x07000101  /* no free player or load request */
#define GCAX_ERR_BAD_HANDLE 0x07000102 /* not an active player or load request */
#define GCAX_ERR_NULL_HANDLE 0x07000103
#define GCAX_ERR_FILE 0x09000001 /* not a bank list file */
#define GCAX_ERR_LOAD 0x09000101
#define GCAX_ERR_NOT_READY 0x0D000001 /* the library is not set up */

/* 0 for an active player, else an error code. A separate function in the RC1 prototype
 * (disc ID GUPP8P) at 0x8043C8B4, called by the player entry points. */
static inline s32 gcaxSndCheckPlayer(GcaxPlayer *player) {
    int i;

    if (player == NULL) {
        return GCAX_ERR_NULL_HANDLE;
    }
    for (i = 0; i < GCAX_PLAYERS; i++) {
        if (player == &lbl_805F1404->players[i]) {
            if (player->flags == 0) {
                break;
            }
            return 0;
        }
    }
    return GCAX_ERR_BAD_HANDLE;
}

/* 0 for a load request in use, else an error code */
static inline s32 gcaxSndCheckLoad(GcaxLoad *load) {
    int i;

    if (load == NULL) {
        return GCAX_ERR_NULL_HANDLE;
    }
    for (i = 0; i < GCAX_LOADS; i++) {
        if (load == &lbl_805F1404->loads[i]) {
            if (load->used == 0) {
                break;
            }
            return 0;
        }
    }
    return GCAX_ERR_BAD_HANDLE;
}

/* Sets up the library with the default work area, voice and ARAM sizes */
s32 fn_8043FB24(void *buffer, s32 arg1, s32 arg2) {
    fn_8043E6F4(buffer, 48, 0xE1000, 0x800000);
    return 0;
}

/* 0 selects the mono mix, 1 the stereo mix */
s32 fn_8043FAB0(s32 mode) {
    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    switch (mode) {
    case 0:
        fn_8043E47C(1);
        break;
    case 1:
        fn_8043E47C(0);
        break;
    default:
        return GCAX_ERR_PARAM;
    }
    return 0;
}

/* Takes a free load request */
s32 fn_8043FA20(void **out) {
    GcaxLoad *load;
    int i;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    load = lbl_805F1404->loads;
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
    return 0;
}

/* Sets the file and completion callback of a load request */
s32 fn_8043F980(void *handle, u8 *file, u32 arg2, GcaxCallback callback, void *arg) {
    s32 result;
    GcaxLoad *load = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckLoad(load);
    if (result != 0) {
        return result;
    }
    load->file = file;
    load->request = -1;
    load->field_0x8 = arg2;
    load->callback = callback;
    load->arg = arg;
    return 0;
}

/* Frees a load request, first waiting for its ARAM request. The original reads the busy flag
 * once into a local, so the wait never sees it clear. */
s32 fn_8043F8C4(void *handle) {
    s32 result;
    GcaxLoad *load = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckLoad(load);
    if (result != 0) {
        return result;
    }
    if (load->used && load->request >= 0) {
        volatile u8 *flag = &lbl_805F1404->requestBusy[load->request];
        u8 busy = *flag;

        while (busy != 0) {
        }
    }
    load->used = 0;
    return 0;
}

/* Loads one bank list entry; negative on failure */
static inline s32 gcaxSndLoadEntry(GcaxLoad *load, u32 *entry, u8 *data) {
    s32 bank = (entry[1] >> 24) & 0xF;
    s32 status = -1;

    switch ((entry[0] >> 24) & 0xF) {
    case 1:
        status =
            fn_8043B05C(bank, data + entry[2], load->callback, load->arg, lbl_805F1404->loadAsync);
        break;
    case 4:
        status = fn_8043AF64(bank, (GcaxFileHeader *)(data + entry[2]), load->callback, load->arg,
                             lbl_805F1404->loadAsync);
        break;
    }
    return status;
}

/* Loads the banks of a bank list file: each 16-byte entry gives a kind (1: wave and parameter
 * data, 4: sound data), a bank number and the offset of its data after the 0x20-byte header. */
s32 fn_8043F70C(void *handle) {
    GcaxFileHeader *header;
    u8 *data;
    s32 count;
    u32 *entry;
    s32 result;
    GcaxLoad *load = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckLoad(load);
    if (result != 0) {
        return result;
    }
    header = (GcaxFileHeader *)load->file;
    entry = (u32 *)(header + 2);
    data = (u8 *)entry;
    if (header[0].magic != GCAX_MAGIC || header[0].kind != GCAX_KIND_MLT ||
        header[1].magic != GCAX_MAGIC || header[1].kind != GCAX_KIND_MLTM) {
        return GCAX_ERR_FILE;
    }
    result = 0;
    count = header[1].size >> 4;
    while (count-- > 0) {
        /* an unused entry; the original does not advance past it */
        if (entry[1] == 0xFFFFFFFF) {
            continue;
        }
        if (gcaxSndLoadEntry(load, entry, data) < 0) {
            result = GCAX_ERR_LOAD;
            break;
        }
        entry += 4;
    }
    return result;
}

/* Takes a free player */
s32 fn_8043F6AC(void **out) {
    GcaxPlayer *player;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    player = fn_8043E0E8();
    if (player == NULL) {
        return GCAX_ERR_NO_HANDLE;
    }
    *out = player;
    return 0;
}

/* Frees a player */
s32 fn_8043F60C(void *handle) {
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    fn_8043E088(player);
    return 0;
}

/* Frees all players. The original walks 64 player slots; the calls past the eight players fail
 * the handle check. */
s32 fn_8043F5AC(void) {
    int i;
    GcaxPlayer *player;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    player = lbl_805F1404->players;
    for (i = 0; i < 64; i++, player++) {
        fn_8043F60C(player);
    }
    return 0;
}

/* Builds a MIDI message: status, the first data byte and, for messages with two data bytes, the
 * second one */
s32 fn_8043F41C(void *handle, u8 *msg, u16 status, ...) {
    va_list args;
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    va_start(args, status);
    msg[0] = status;
    msg[1] = va_arg(args, int);
    switch (status & 0xF0) {
    case 0x80:
    case 0x90:
    case 0xA0:
    case 0xB0:
    case 0xD0:
    case 0xE0:
        msg[2] = va_arg(args, int);
        break;
    default:
        msg[2] = 0;
        break;
    }
    msg[3] = 0;
    va_end(args);
    return 0;
}

/* Queues a MIDI message built by fn_8043F41C with a note priority */
s32 fn_8043F35C(void *handle, u8 *msg, char priority) {
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    fn_8043E004(player, (msg[0] << 24) | (msg[1] << 16) | (msg[2] << 8) | (u8)priority);
    return 0;
}

/* Attempts a frame update under the library lock. The update runs only at lock count 1, so with
 * this extra lock it counts a locked frame and skips player processing (original behavior). */
s32 fn_8043F2F0(void) {
    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    gcaxSndLock();
    fn_8043E494();
    gcaxSndUnlock();
    return 0;
}

/* The same locked update attempt as fn_8043F2F0: player processing is skipped */
s32 fn_8043F284(s32 arg0) {
    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    gcaxSndLock();
    fn_8043E494();
    gcaxSndUnlock();
    return 0;
}

/* Puts the high-quality reverb on aux bus A */
s32 fn_8043F240(s32 arg0, s32 arg1) {
    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    fn_8043E2B4(0, 2);
    return 0;
}

/* Removes the effect from aux bus A */
s32 fn_8043F1FC(void) {
    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    fn_8043E2B4(0, 0);
    return 0;
}

/* Resets all channels of a player */
s32 fn_8043F13C(void *handle) {
    s32 result;
    int i;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    for (i = 0; i < GCAX_CHANNELS; i++) {
        fn_8043E228(player, i);
    }
    return 0;
}

/* Resets all channels of all players */
s32 fn_8043F0D4(void) {
    int i;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    for (i = 0; i < GCAX_PLAYERS; i++) {
        fn_8043F13C(&lbl_805F1404->players[i]);
    }
    return 0;
}

/* Starts song song of the sound data of bank bank with note priority priority */
s32 fn_8043EFF0(void *handle, char bank, char song, char priority) {
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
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
    fn_8043FDF8(player, bank, song, priority);
    return 0;
}

/* Stops the player's sequence */
s32 fn_8043EF50(void *handle) {
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    fn_8043FD70(player);
    return 0;
}

s32 fn_8043EF48(void *handle, char arg1, s32 arg2) {
    return 0;
}

/* Fades the player's pitch over time milliseconds to a shift of steps (256 per semitone;
 * fn_8043D318 applies them in pairs, so an odd count rounds down to the next lower even step) */
s32 fn_8043EE74(void *handle, s32 steps, s32 time) {
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    /* only the low 16 bits of steps are used */
    fn_8043D7B4(player, fn_8043D318((s16)steps), time);
    return 0;
}

/* Fades the player's volume to volume / 127 over time milliseconds */
s32 fn_8043ED7C(void *handle, char volume, s32 time) {
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    if (volume < -127 || volume > 127) {
        return GCAX_ERR_PARAM;
    }
    fn_8043D8E0(player, volume / 127.0f, time);
    return 0;
}

/* Pauses a player */
s32 fn_8043ECDC(void *handle) {
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    fn_8043FC98(player);
    return 0;
}

/* Resumes a paused player */
s32 fn_8043EC3C(void *handle) {
    s32 result;
    GcaxPlayer *player = handle;

    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    result = gcaxSndCheckPlayer(player);
    if (result != 0) {
        return result;
    }
    fn_8043FB58(player);
    return 0;
}

/* Frees all players and shuts the library down */
s32 fn_8043EBFC(void) {
    if (lbl_805F1404 == NULL) {
        return GCAX_ERR_NOT_READY;
    }
    fn_8043F5AC();
    fn_8043E624();
    return 0;
}
