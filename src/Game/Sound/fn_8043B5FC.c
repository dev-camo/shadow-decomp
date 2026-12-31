/* Notes of Sega's GameCube AX sound library: the players' note lists, note allocation and note
 * stealing. The original file name is unknown. Definitions are in reverse address order (deferred
 * inlining).
 *
 * gcaxSndFindFreeNote, gcaxSndFreeNote, gcaxSndFindNoteRef and gcaxSndCountVoices have no copy in
 * retail. They are functions of their own in the RC1 prototype (disc ID GUPP8P), at 0x80438908,
 * 0x804386E8, 0x80438300 and 0x80438124; their names are inferred. */
#include "Game/Sound/gcaxSnd.h"

static GcaxNode *gcaxSndFindNoteRef(GcaxList *notes, GcaxNote *note);
static int gcaxSndCountVoices(GcaxNote *note);

/* The next free note (round robin from noteCursor), or NULL. */
static GcaxNote *gcaxSndFindFreeNote(void) {
    int index;
    int i;

    for (i = 0; i < GCAX_NOTES; i++) {
        index = (g_gcaxSndWork->noteCursor + i) % GCAX_NOTES;
        if (!g_gcaxSndWork->notes[index].active) {
            g_gcaxSndWork->noteCursor = index + 1;
            return &g_gcaxSndWork->notes[index];
        }
    }
    return NULL;
}

/* Steals the next note of priority at most priority for reuse, or returns NULL. */
GcaxNote *gcaxSndStealNote(int priority) {
    int i;

    for (i = 0; i < GCAX_NOTES; i++) {
        int index = (g_gcaxSndWork->noteCursor + i) % GCAX_NOTES;

        if (g_gcaxSndWork->notes[index].active &&
            g_gcaxSndWork->notes[index].priority <= priority) {
            gcaxSndReleaseNote(&g_gcaxSndWork->notes[index]);
            g_gcaxSndWork->noteCursor = index + 1;
            return &g_gcaxSndWork->notes[index];
        }
    }
    return NULL;
}

/* Steals notes of priority at most priority until count voices are freed; returns the last
 * stolen note for reuse, or NULL. If only some of them can be freed, the loop never ends (original
 * behavior). */
GcaxNote *gcaxSndStealNotesForVoices(int priority, int count) {
    int i;
    GcaxNote *stolen = NULL;
    int remaining;
    int index;

    if (count <= 0) {
        return gcaxSndStealNote(priority);
    }
    remaining = count;
    while (remaining > 0) {
        for (i = 0; i < GCAX_NOTES; i++) {
            index = (g_gcaxSndWork->noteCursor + i) % GCAX_NOTES;
            if (g_gcaxSndWork->notes[index].active &&
                g_gcaxSndWork->notes[index].priority <= priority) {
                remaining -= gcaxSndCountVoices(&g_gcaxSndWork->notes[index]);
                gcaxSndReleaseNote(&g_gcaxSndWork->notes[index]);
                g_gcaxSndWork->noteCursor = index + 1;
                stolen = &g_gcaxSndWork->notes[index];
                break;
            }
        }
        if (remaining == count) {
            break;
        }
    }
    return stolen;
}

/* Frees the note's voices and marks it free. */
static void gcaxSndFreeNote(GcaxNote *note) {
    if (note->voices.head != NULL) {
        gcaxSndVoiceListClear(&note->voices);
    }
    note->active = 0;
}

/* Releases a note: removes its reference from its player's note list, which frees its voices. */
void gcaxSndReleaseNote(GcaxNote *note) {
    GcaxList *notes;
    GcaxNode *ref;

    if (note != NULL) {
        if (note->owner->notes.head != NULL) {
            notes = &note->owner->notes;
            ref = gcaxSndFindNoteRef(notes, note);
            if (ref != NULL) {
                gcaxSndNoteListRemove(notes, ref);
            }
        }
    }
}

/* The number of notes in use. */
int gcaxSndGetActiveNoteCount(void) {
    int count = 0;
    int i;

    if (g_gcaxSndWork != NULL) {
        for (i = 0; i < GCAX_NOTES; i++) {
            if (g_gcaxSndWork->notes[i].active) {
                count++;
            }
        }
    }
    return count;
}

/* Starts a note: allocates a note (stealing ones of lower or equal priority when too few voices
 * are free) and one voice per matching region of the channel's instrument, then starts them.
 * Returns the note, or NULL. */
GcaxNote *gcaxSndStartNote(void *player, int channel, s32 key, int velocity, int priority) {
    GcaxNote *note = NULL;
    int numVoices;
    int needed;
    int i;
    GcaxVoice *voice;
    s32 bank = ((GcaxPlayer *)player)->channels[channel].bank;
    s32 program = ((GcaxPlayer *)player)->channels[channel].program;
    GcaxNode *ref;

    numVoices = gcaxSndCountProgramRegions(bank, program, key);
    if (numVoices <= 0) {
        return NULL;
    }
    needed = numVoices - (g_gcaxSndWork->maxVoices - gcaxSndGetUsedVoiceCount());
    if (needed < 0) {
        needed = 0;
    }
    if (needed != 0) {
        note = gcaxSndStealNotesForVoices(priority, needed);
        if (note == NULL) {
            return NULL;
        }
    } else {
        note = gcaxSndFindFreeNote();
        if (note == NULL) {
            note = gcaxSndStealNote(priority);
            if (note == NULL) {
                return NULL;
            }
        }
    }
    note->owner = player;
    note->key = key;
    note->channel = channel;
    note->velocity = velocity;
    note->priority = priority;
    note->numVoices = numVoices;
    note->active = 1;
    note->voices.head = NULL;
    for (i = 0; i < numVoices; i++) {
        voice = gcaxSndAllocVoice(note, 5, 0);
        if (voice == NULL) {
            gcaxSndReleaseNote(note);
            return NULL;
        }
        ref = gcaxSndVoiceListAdd(&note->voices, voice);
        if (ref == NULL) {
            gcaxSndReleaseNote(note);
            return NULL;
        }
    }
    gcaxSndStartNoteVoices(&note->voices, bank, program, key, velocity);
    return note;
}

/* Appends a reference to note to a player's note list. */
GcaxNode *gcaxSndNoteListAdd(GcaxList *notes, GcaxNote *note) {
    GcaxNode *ref = gcaxSndListAppend(sizeof(GcaxNode), notes, NULL);

    if (ref != NULL) {
        ref->data = note;
    }
    return ref;
}

/* The next note reference of a player's note list (see gcaxSndListNext). */
GcaxNode *gcaxSndNoteListNext(GcaxList *notes, GcaxNode *ref) {
    return gcaxSndListNext(notes, ref);
}

/* Destroys a note reference: frees the note's voice references and marks the note free. */
void gcaxSndDestroyNoteRef(GcaxNode *ref) {
    if (ref != NULL && ref->data != NULL) {
        gcaxSndFreeNote(ref->data);
    }
}

/* Removes one note reference from a player's note list. */
void gcaxSndNoteListRemove(GcaxList *notes, GcaxNode *ref) {
    gcaxSndListRemove(ref, notes, gcaxSndDestroyNoteRef);
}

/* Frees every note reference of a player's note list. */
void gcaxSndNoteListClear(GcaxList *notes) {
    gcaxSndListClear(notes, gcaxSndDestroyNoteRef);
}

/* gcaxSndListFind predicate: 0 for the node referring to the note being searched for. */
int gcaxSndMatchSearchNote(GcaxNode *node) {
    if (node != NULL && node->data == g_gcaxSndWork->searchNote) {
        return 0;
    }
    return 1;
}

/* The reference to note in a player's note list, or NULL. */
static GcaxNode *gcaxSndFindNoteRef(GcaxList *notes, GcaxNote *note) {
    g_gcaxSndWork->searchNote = note;
    return gcaxSndListFind(notes, gcaxSndMatchSearchNote);
}

/* The number of voices a note holds. */
static int gcaxSndCountVoices(GcaxNote *note) {
    GcaxNode *ref = NULL;
    int count = 0;
    GcaxVoice *voice;

    if (note != NULL) {
        for (ref = NULL; (ref = gcaxSndListNext(&note->voices, ref)) != NULL;) {
            voice = ref->data;
            if (voice != NULL) {
                count++;
            }
        }
    }
    return count;
}

/* Restarts every stopped voice of the player's notes. */
void gcaxSndResumeNoteList(GcaxList *notes) {
    GcaxNode *ref = NULL;
    GcaxNote *note;
    GcaxNode *voiceRef = NULL;
    GcaxVoice *voice;

    while ((ref = gcaxSndListNext(notes, ref)) != NULL) {
        note = ref->data;
        if (note != NULL) {
            for (voiceRef = NULL; (voiceRef = gcaxSndListNext(&note->voices, voiceRef)) != NULL;) {
                voice = voiceRef->data;
                if (voice != NULL) {
                    gcaxSndRestartVoice(voice);
                }
            }
        }
    }
}

/* For every voice of the player's notes: a voice in GCAX_ENV_RELEASE_START or later is silenced
 * (level 0, -96 dB, GCAX_ENV_RELEASE); a voice in an earlier state is stopped by gcaxSndStopVoice,
 * which stops its AX voice and releases its MIX channel. */
void gcaxSndPauseNoteList(GcaxList *notes) {
    GcaxNode *ref = NULL;
    GcaxNote *note;
    GcaxNode *voiceRef = NULL;
    GcaxVoice *voice;

    while ((ref = gcaxSndListNext(notes, ref)) != NULL) {
        note = ref->data;
        if (note != NULL) {
            for (voiceRef = NULL; (voiceRef = gcaxSndListNext(&note->voices, voiceRef)) != NULL;) {
                voice = voiceRef->data;
                if (voice != NULL) {
                    if (voice->envState >= GCAX_ENV_RELEASE_START) {
                        voice->envLevel = 0.0f;
                        voice->envGain = -96.0f;
                        voice->envState = GCAX_ENV_RELEASE;
                    } else {
                        gcaxSndStopVoice(voice);
                    }
                }
            }
        }
    }
}

/* Releases the player's notes whose voices have all finished: stopped by AX, or in
 * GCAX_ENV_RELEASE with a normalized level (0 to 1; gcaxSndUpdateVoiceEnvelope gives
 * (level - 1) * 96 dB) below 0.2. */
void gcaxSndCleanupFinishedNotes(GcaxList *notes) {
    int playing;
    GcaxNode *voiceRef;
    GcaxNode *ref;
    GcaxNote *note;
    GcaxVoice *voice;

restart:
    for (ref = NULL; (ref = gcaxSndListNext(notes, ref)) != NULL;) {
        note = ref->data;
        playing = 0;
        if (note != NULL) {
            for (voiceRef = NULL; (voiceRef = gcaxSndListNext(&note->voices, voiceRef)) != NULL;) {
                voice = voiceRef->data;
                if (voice != NULL) {
                    playing++;
                    if ((voice->flags &
                         (GCAX_VOICE_USED | GCAX_VOICE_STARTED | GCAX_VOICE_STOPPED)) ==
                        (GCAX_VOICE_USED | GCAX_VOICE_STARTED)) {
                        if (voice->vpb->pb.state == AX_PB_STATE_STOP ||
                            (voice->envState == GCAX_ENV_RELEASE && voice->envLevel < 0.2f)) {
                            playing--;
                        }
                    }
                }
            }
        }
        if (playing == 0) {
            gcaxSndReleaseNote(note);
            goto restart;
        }
    }
}
