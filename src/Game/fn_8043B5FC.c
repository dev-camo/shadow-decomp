/* Notes of Sega's GameCube AX sound library: the players' note lists, note allocation and note
 * stealing. The original file name is unknown. Definitions are in reverse address order (deferred
 * inlining).
 *
 * gcaxSndFindFreeNote, gcaxSndFreeNote, gcaxSndFindNoteRef and gcaxSndCountVoices have no copy in
 * retail. They are functions of their own in the RC1 prototype (disc ID GUPP8P), at 0x80438908,
 * 0x804386E8, 0x80438300 and 0x80438124; their names are inferred. */
#include "Game/gcaxSnd.h"

static GcaxNode *gcaxSndFindNoteRef(GcaxList *notes, GcaxNote *note);
static int gcaxSndCountVoices(GcaxNote *note);

/* The next free note (round robin from noteCursor), or NULL. */
static GcaxNote *gcaxSndFindFreeNote(void) {
    int index;
    int i;

    for (i = 0; i < GCAX_NOTES; i++) {
        index = (lbl_805F1404->noteCursor + i) % GCAX_NOTES;
        if (!lbl_805F1404->notes[index].active) {
            lbl_805F1404->noteCursor = index + 1;
            return &lbl_805F1404->notes[index];
        }
    }
    return NULL;
}

/* Steals the next note of priority at most priority for reuse, or returns NULL. */
GcaxNote *fn_8043BCDC(int priority) {
    int i;

    for (i = 0; i < GCAX_NOTES; i++) {
        int index = (lbl_805F1404->noteCursor + i) % GCAX_NOTES;

        if (lbl_805F1404->notes[index].active && lbl_805F1404->notes[index].priority <= priority) {
            fn_8043BB54(&lbl_805F1404->notes[index]);
            lbl_805F1404->noteCursor = index + 1;
            return &lbl_805F1404->notes[index];
        }
    }
    return NULL;
}

/* Steals notes of priority at most priority until count voices are freed; returns the last
 * stolen note for reuse, or NULL. If only some of them can be freed, the loop never ends (original
 * behavior). */
GcaxNote *fn_8043BBC8(int priority, int count) {
    int i;
    GcaxNote *stolen = NULL;
    int remaining;
    int index;

    if (count <= 0) {
        return fn_8043BCDC(priority);
    }
    remaining = count;
    while (remaining > 0) {
        for (i = 0; i < GCAX_NOTES; i++) {
            index = (lbl_805F1404->noteCursor + i) % GCAX_NOTES;
            if (lbl_805F1404->notes[index].active &&
                lbl_805F1404->notes[index].priority <= priority) {
                remaining -= gcaxSndCountVoices(&lbl_805F1404->notes[index]);
                fn_8043BB54(&lbl_805F1404->notes[index]);
                lbl_805F1404->noteCursor = index + 1;
                stolen = &lbl_805F1404->notes[index];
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
        fn_8043C05C(&note->voices);
    }
    note->active = 0;
}

/* Releases a note: removes its reference from its player's note list, which frees its voices. */
void fn_8043BB54(GcaxNote *note) {
    GcaxList *notes;
    GcaxNode *ref;

    if (note != NULL) {
        if (note->owner->notes.head != NULL) {
            notes = &note->owner->notes;
            ref = gcaxSndFindNoteRef(notes, note);
            if (ref != NULL) {
                fn_8043B868(notes, ref);
            }
        }
    }
}

/* The number of notes in use. */
int fn_8043BB18(void) {
    int count = 0;
    int i;

    if (lbl_805F1404 != NULL) {
        for (i = 0; i < GCAX_NOTES; i++) {
            if (lbl_805F1404->notes[i].active) {
                count++;
            }
        }
    }
    return count;
}

/* Starts a note: allocates a note (stealing ones of lower or equal priority when too few voices
 * are free) and one voice per matching region of the channel's instrument, then starts them.
 * Returns the note, or NULL. */
GcaxNote *fn_8043B954(void *player, int channel, s32 key, int velocity, int priority) {
    GcaxNote *note = NULL;
    int numVoices;
    int needed;
    int i;
    GcaxVoice *voice;
    s32 bank = ((GcaxPlayer *)player)->channels[channel].bank;
    s32 program = ((GcaxPlayer *)player)->channels[channel].program;
    GcaxNode *ref;

    numVoices = fn_8043C9D0(bank, program, key);
    if (numVoices <= 0) {
        return NULL;
    }
    needed = numVoices - (lbl_805F1404->maxVoices - fn_8043D49C());
    if (needed < 0) {
        needed = 0;
    }
    if (needed != 0) {
        note = fn_8043BBC8(priority, needed);
        if (note == NULL) {
            return NULL;
        }
    } else {
        note = gcaxSndFindFreeNote();
        if (note == NULL) {
            note = fn_8043BCDC(priority);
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
        voice = fn_8043D4D8(note, 5, 0);
        if (voice == NULL) {
            fn_8043BB54(note);
            return NULL;
        }
        ref = fn_8043C12C(&note->voices, voice);
        if (ref == NULL) {
            fn_8043BB54(note);
            return NULL;
        }
    }
    fn_8043C89C(&note->voices, bank, program, key, velocity);
    return note;
}

/* Appends a reference to note to a player's note list. */
GcaxNode *fn_8043B910(GcaxList *notes, GcaxNote *note) {
    GcaxNode *ref = fn_8043B560(sizeof(GcaxNode), notes, NULL);

    if (ref != NULL) {
        ref->data = note;
    }
    return ref;
}

/* The next note reference of a player's note list (see fn_8043B3DC). */
GcaxNode *fn_8043B8F0(GcaxList *notes, GcaxNode *ref) {
    return fn_8043B3DC(notes, ref);
}

/* Destroys a note reference: frees the note's voice references and marks the note free. */
void fn_8043B89C(GcaxNode *ref) {
    if (ref != NULL && ref->data != NULL) {
        gcaxSndFreeNote(ref->data);
    }
}

/* Removes one note reference from a player's note list. */
void fn_8043B868(GcaxList *notes, GcaxNode *ref) {
    fn_8043B4B0(ref, notes, fn_8043B89C);
}

/* Frees every note reference of a player's note list. */
void fn_8043B840(GcaxList *notes) {
    fn_8043B44C(notes, fn_8043B89C);
}

/* fn_8043B3F4 predicate: 0 for the node referring to the note being searched for. */
int fn_8043B810(GcaxNode *node) {
    if (node != NULL && node->data == lbl_805F1404->searchNote) {
        return 0;
    }
    return 1;
}

/* The reference to note in a player's note list, or NULL. */
static GcaxNode *gcaxSndFindNoteRef(GcaxList *notes, GcaxNote *note) {
    lbl_805F1404->searchNote = note;
    return fn_8043B3F4(notes, fn_8043B810);
}

/* The number of voices a note holds. */
static int gcaxSndCountVoices(GcaxNote *note) {
    GcaxNode *ref = NULL;
    int count = 0;
    GcaxVoice *voice;

    if (note != NULL) {
        for (ref = NULL; (ref = fn_8043B3DC(&note->voices, ref)) != NULL;) {
            voice = ref->data;
            if (voice != NULL) {
                count++;
            }
        }
    }
    return count;
}

/* Restarts every stopped voice of the player's notes. */
void fn_8043B794(GcaxList *notes) {
    GcaxNode *ref = NULL;
    GcaxNote *note;
    GcaxNode *voiceRef = NULL;
    GcaxVoice *voice;

    while ((ref = fn_8043B3DC(notes, ref)) != NULL) {
        note = ref->data;
        if (note != NULL) {
            for (voiceRef = NULL; (voiceRef = fn_8043B3DC(&note->voices, voiceRef)) != NULL;) {
                voice = voiceRef->data;
                if (voice != NULL) {
                    fn_8043BD80(voice);
                }
            }
        }
    }
}

/* For every voice of the player's notes: a voice in envelope state 4 or later is silenced (level
 * 0, -96 dB, state 5); a voice in an earlier state is stopped by fn_8043BE04, which stops its AX
 * voice and releases its MIX channel. */
void fn_8043B6D0(GcaxList *notes) {
    GcaxNode *ref = NULL;
    GcaxNote *note;
    GcaxNode *voiceRef = NULL;
    GcaxVoice *voice;

    while ((ref = fn_8043B3DC(notes, ref)) != NULL) {
        note = ref->data;
        if (note != NULL) {
            for (voiceRef = NULL; (voiceRef = fn_8043B3DC(&note->voices, voiceRef)) != NULL;) {
                voice = voiceRef->data;
                if (voice != NULL) {
                    if (voice->envState >= 4) {
                        voice->envLevel = 0.0f;
                        voice->envGain = -96.0f;
                        voice->envState = 5;
                    } else {
                        fn_8043BE04(voice);
                    }
                }
            }
        }
    }
}

/* Releases the player's notes whose voices have all finished: stopped by AX, or in envelope
 * state 5 with a normalized level (0 to 1; fn_8043BE6C gives (level - 1) * 96 dB) below 0.2. */
void fn_8043B5FC(GcaxList *notes) {
    int playing;
    GcaxNode *voiceRef;
    GcaxNode *ref;
    GcaxNote *note;
    GcaxVoice *voice;

restart:
    for (ref = NULL; (ref = fn_8043B3DC(notes, ref)) != NULL;) {
        note = ref->data;
        playing = 0;
        if (note != NULL) {
            for (voiceRef = NULL; (voiceRef = fn_8043B3DC(&note->voices, voiceRef)) != NULL;) {
                voice = voiceRef->data;
                if (voice != NULL) {
                    playing++;
                    if ((voice->flags &
                         (GCAX_VOICE_USED | GCAX_VOICE_STARTED | GCAX_VOICE_STOPPED)) ==
                        (GCAX_VOICE_USED | GCAX_VOICE_STARTED)) {
                        if (voice->vpb->pb.state == 0 ||
                            (voice->envState == 5 && voice->envLevel < 0.2f)) {
                            playing--;
                        }
                    }
                }
            }
        }
        if (playing == 0) {
            fn_8043BB54(note);
            goto restart;
        }
    }
}
