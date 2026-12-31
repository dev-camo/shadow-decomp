/* Sequence playback of Sega's GameCube AX sound library: Standard MIDI File tracks from the sound
 * data, played through a player's MIDI event queue, with pause and resume. The original file name
 * is unknown. Definitions are in reverse address order (deferred inlining).
 *
 * gcaxSndReadVarLen has no copy in retail. It is a function of its own in the RC1 prototype
 * (disc ID GUPP8P), at 0x8043D6A4; its name is inferred. */
#include "Game/Sound/gcaxSnd.h"
#include <string.h>

/* Reads a MIDI variable-length quantity at *p and moves *p past it; -1 when it is longer than four
 * bytes (then *p stays) */
static s32 gcaxSndReadVarLen(u8 **p) {
    int i;
    int more;
    s32 value;
    u8 *cursor = *p;

    for (more = 0; more < 4; more++) {
        if (!(cursor[more] & 0x80)) {
            goto found;
        }
    }
    return -1;

found:
    value = 0;
    for (i = 0; i < more + 1; i++) {
        value <<= 7;
        value += *cursor & 0x7F;
        cursor++;
    }
    *p = cursor;
    return value;
}

/* Plays the player's sequence up to the current frame time */
void gcaxSndSeqUpdate(GcaxPlayer *player) {
    GcaxSequence *seq;
    u8 *cursor;
    u8 *next;
    u8 status;
    s32 delta;
    f32 frameTicks;

    if (!(player->flags & GCAX_PLAYER_IN_USE)) {
        return;
    }
    if (!(player->state & GCAX_PLAYER_SEQUENCE)) {
        return;
    }
    if (player->state & GCAX_PLAYER_PAUSED) {
        return;
    }
    seq = &player->seq;
    cursor = seq->cursor;
    if (cursor == NULL) {
        return;
    }
    g_gcaxSndWork->elapsed = g_gcaxSndWork->time - seq->lastTime;
    if (g_gcaxSndWork->elapsed < 0) {
        g_gcaxSndWork->elapsed = -g_gcaxSndWork->elapsed;
    }

restart:
    seq->beatTime = 60.0f / seq->tempo;
    frameTicks = OSTicksToMicroseconds((u32)g_gcaxSndWork->elapsed);
    frameTicks *= g_gcaxSndWork->seqTickScale;
    frameTicks *= seq->division;
    frameTicks *= seq->tempo;
    frameTicks /= 60000000.0f;
    seq->prevNow = seq->now;
    seq->delta = frameTicks;
    seq->now += frameTicks;
    do {
        next = cursor;
        delta = gcaxSndReadVarLen(&next);
        if (delta < 0) {
            cursor = NULL;
            break;
        }
        if (seq->time + delta > seq->now) {
            break;
        }
        cursor = next;
        seq->prevTime = seq->time;
        seq->time += delta;

        if (*cursor & 0x80) {
            status = *cursor++;
        } else {
            status = seq->runningStatus;
        }
        if (status == GCAX_MIDI_META_EVENT) {
            seq->runningStatus = GCAX_MIDI_META_EVENT;
            switch (*cursor) {
            case GCAX_MIDI_META_SET_TEMPO:
                /* microseconds per quarter note */
                seq->tempo = 60000000.0f / ((cursor[2] << 16) + (cursor[3] << 8) + cursor[4]);
                cursor += 5;
                break;
            case GCAX_MIDI_META_END_OF_TRACK:
                cursor = NULL;
                goto done;
            }
        } else {
            switch (status & 0xF0) {
            case GCAX_MIDI_NOTE_OFF:
            case GCAX_MIDI_NOTE_ON:
            case GCAX_MIDI_PITCH_BEND:
                gcaxSndQueueMidiEvent(player, (status << 24) + (cursor[0] << 16) +
                                                  (cursor[1] << 8) + (u8)seq->priority);
                seq->runningStatus = status;
                cursor += 2;
                break;
            case GCAX_MIDI_CONTROL_CHANGE:
                if (cursor[0] == GCAX_MIDI_CC_LOOP) {
                    /* GCAX_MIDI_CC_LOOP marks a loop: the first one sets the loop point and count
                     * (0 loops forever), later ones jump back while the count lasts */
                    if (seq->loopStart == NULL) {
                        seq->loopStart = cursor + 2;
                        seq->loopCount = cursor[1];
                        cursor += 2;
                        seq->loopTime = seq->time;
                        seq->loopNow = seq->prevNow;
                        seq->loopTempo = seq->tempo;
                        break;
                    }
                    if (seq->loopCount == 0) {
                    loop:
                        cursor = seq->loopStart;
                        seq->now = seq->loopNow;
                        seq->time = seq->loopTime;
                        seq->tempo = seq->loopTempo;
                        goto restart;
                    }
                    if (seq->loopCount > 0) {
                        seq->loopCount--;
                        if (seq->loopCount > 0) {
                            goto loop;
                        }
                        seq->runningStatus = 0;
                        cursor += 2;
                    }
                    break;
                }
                gcaxSndQueueMidiEvent(player, (status << 24) + (cursor[0] << 16) +
                                                  (cursor[1] << 8) + (u8)seq->priority);
                seq->runningStatus = status;
                cursor += 2;
                break;
            case GCAX_MIDI_POLY_AFTERTOUCH:
            case GCAX_MIDI_PROGRAM_CHANGE:
            case GCAX_MIDI_CHANNEL_AFTERTOUCH:
                gcaxSndQueueMidiEvent(player, (status << 24) + (cursor[0] << 16));
                seq->runningStatus = status;
                cursor += 1;
                break;
            }
        }
    } while (seq->time < seq->now);

done:
    seq->cursor = cursor;
    seq->lastTime = g_gcaxSndWork->time;
    if (cursor == NULL) {
        player->state &= ~GCAX_PLAYER_SEQUENCE;
        if (player->notes.head != NULL) {
            gcaxSndNoteListClear(&player->notes);
            player->notes.head = NULL;
        }
        memset(&player->seq, 0, sizeof(GcaxSequence));
    }
}

/* Starts song song (the top byte of its entry) of the sound data of bank bank */
s32 gcaxSndSeqStart(GcaxPlayer *player, s32 bank, s32 song, s32 priority) {
    u8 *midi;
    u32 *table;
    u32 *entry;
    GcaxSequence *seq;
    GcaxFileHeader *file;
    u16 *info;
    BOOL enabled;

    if (!(player->flags & GCAX_PLAYER_IN_USE)) {
        return -1;
    }
    table = (u32 *)g_gcaxSndWork->soundData[bank].addr;
    if (table == NULL) {
        return -1;
    }
    for (entry = table; *entry != 0; entry++) {
        if (GCAX_COUNT(*entry) == song) {
            goto found;
        }
    }
    return -1;

found:
    file = (GcaxFileHeader *)((u8 *)table + GCAX_OFFSET(*entry));
    if (file->magic != GCAX_MAGIC || file->kind != GCAX_KIND_MSBM) {
        return -1;
    }
    enabled = OSDisableInterrupts();
    player->state = 0;
    player->state |= GCAX_PLAYER_SEQUENCE;
    if (player->notes.head != NULL) {
        gcaxSndNoteListClear(&player->notes);
        player->notes.head = NULL;
    }
    seq = &player->seq;
    /* behind the header there is a halfword and then a Standard MIDI File */
    info = (u16 *)((u8 *)table + GCAX_OFFSET(*entry) + 0x10);
    midi = (u8 *)table + GCAX_OFFSET(*entry) + 0x12;
    /* the original sets this before clearing the whole state */
    seq->field_0x0 = *info;
    memset(seq, 0, sizeof(GcaxSequence));
    seq->division = *(u16 *)(midi + 12); /* the last member of the header chunk */
    midi += 22;                          /* the first event of the track chunk */
    seq->lastTime = seq->startTime = g_gcaxSndWork->time;
    seq->tempo = 120.0f;
    seq->priority = priority;
    seq->start = midi;
    seq->cursor = midi;
    OSRestoreInterrupts(enabled);
    return 0;
}

/* Stops the player's sequence: silences its notes and clears the sequence state */
s32 gcaxSndSeqStop(GcaxPlayer *player) {
    BOOL enabled;

    if (!(player->flags & GCAX_PLAYER_IN_USE)) {
        return -1;
    }
    enabled = OSDisableInterrupts();
    player->state &= ~GCAX_PLAYER_SEQUENCE;
    if (player->notes.head != NULL) {
        gcaxSndNoteListClear(&player->notes);
        player->notes.head = NULL;
    }
    memset(&player->seq, 0, sizeof(GcaxSequence));
    OSRestoreInterrupts(enabled);
    return 0;
}

/* Pauses the player: its sequence stops advancing and its notes stop */
void gcaxSndSeqPause(GcaxPlayer *player) {
    BOOL enabled;

    if (!(player->flags & GCAX_PLAYER_IN_USE)) {
        return;
    }
    enabled = OSDisableInterrupts();
    gcaxSndLock();
    if (!(player->state & GCAX_PLAYER_PAUSED)) {
        player->pauseTime = g_gcaxSndWork->time;
        player->state |= GCAX_PLAYER_PAUSED;
        if (player->notes.head != NULL) {
            if (g_gcaxSndWork->pauseKeepsNotes == 1) {
                gcaxSndPauseNoteList(&player->notes);
            } else {
                gcaxSndNoteListClear(&player->notes);
                player->notes.head = NULL;
            }
        }
    }
    gcaxSndUnlock();
    OSRestoreInterrupts(enabled);
}

/* Resumes a paused player, moving its sequence times past the pause */
void gcaxSndSeqResume(GcaxPlayer *player) {
    BOOL enabled;

    if (!(player->flags & GCAX_PLAYER_IN_USE)) {
        return;
    }
    enabled = OSDisableInterrupts();
    gcaxSndLock();
    if (!(player->state & GCAX_PLAYER_SEQUENCE)) {
        player->state &= ~GCAX_PLAYER_PAUSED;
        gcaxSndUnlock();
        OSRestoreInterrupts(enabled);
        return;
    }
    if (player->state & GCAX_PLAYER_PAUSED) {
        player->seq.startTime += g_gcaxSndWork->time - player->pauseTime;
        player->seq.lastTime += g_gcaxSndWork->time - player->pauseTime;
        player->state &= ~GCAX_PLAYER_PAUSED;
        if (g_gcaxSndWork->pauseKeepsNotes == 1) {
            gcaxSndResumeNoteList(&player->notes);
        }
    }
    gcaxSndUnlock();
    OSRestoreInterrupts(enabled);
}
