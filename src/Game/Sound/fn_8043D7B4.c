/* MIDI sequence players of Sega's GameCube AX sound library: player allocation, the MIDI event
 * queue and its channel messages, and the volume and pitch fades. The original file name is
 * unknown. Definitions are in reverse address order (deferred inlining).
 *
 * gcaxSndNoteOff, gcaxSndNoteOn, gcaxSndProgramChange, gcaxSndUpdateMix, gcaxSndUpdateBend,
 * gcaxSndApplyVolumeFade and gcaxSndApplyPitchFade have no copy in retail. They are functions of
 * their own in the RC1 prototype (disc ID GUPP8P), at 0x8043B104, 0x8043B078, 0x8043AE44,
 * 0x8043ADE8, 0x8043ADC8, 0x8043AC44 and 0x8043AB18; their names are inferred. */
#include "Game/Sound/gcaxSnd.h"
#include <string.h>

static void gcaxSndNoteOff(GcaxPlayer *player, u8 channel, u8 key, u8 velocity);
static void gcaxSndNoteOn(GcaxPlayer *player, u8 channel, u8 key, u8 velocity, s32 priority);
static void gcaxSndProgramChange(GcaxPlayer *player, u8 channel, u8 program);
static void gcaxSndUpdateMix(GcaxPlayer *player, int channel);
static void gcaxSndUpdateBend(GcaxPlayer *player, int channel);

/* Restores a channel's controllers to their defaults */
void gcaxSndResetChannel(GcaxPlayer *player, int channel) {
    BOOL enabled = OSDisableInterrupts();

    player->channels[channel].flags = 0;
    player->channels[channel].volume = 100;
    player->channels[channel].pan = 64;
    player->channels[channel].pitchBend = 0x2000;
    player->channels[channel].expression = 127;
    player->channels[channel].surroundRear = 0;
    player->channels[channel].field_0x28 = 0;
    player->channels[channel].surroundPan = -1;
    /* the original assigns the integer pattern 0x88888888 to all three fields; the two f32 fields
     * get it converted to float (a constant load plus stfs), field_0x38 as an integer (stw) */
    player->channels[channel].field_0x38 = 0x88888888;
    player->channels[channel].field_0x3C = 0x88888888;
    player->channels[channel].field_0x40 = 0x88888888;
    OSRestoreInterrupts(enabled);
}

/* Takes a free player and sets it up with default channels; NULL when all are in use */
GcaxPlayer *gcaxSndAllocPlayer(void) {
    GcaxPlayer *player = NULL;
    int i;
    BOOL enabled = OSDisableInterrupts();

    for (i = 0; i < GCAX_PLAYERS; i++) {
        if (!(g_gcaxSndWork->players[i].flags & GCAX_PLAYER_IN_USE)) {
            goto found;
        }
    }
    OSRestoreInterrupts(enabled);
    return NULL;

found:
    player = &g_gcaxSndWork->players[i];
    memset(player, 0, sizeof(GcaxPlayer));
    player->flags |= GCAX_PLAYER_IN_USE;
    player->volume = 0.0f;
    player->field_0xC = 0.0f;
    player->pitchScale = 1.0f;
    player->field_0x28 = 0.0f;
    player->field_0x10 = 1.0f;
    player->volumeFade.remaining = -1.0f;
    player->pitchFade.remaining = -1.0f;
    for (i = 0; i < GCAX_CHANNELS; i++) {
        player->channels[i].field_0x4 = i;
        gcaxSndResetChannel(player, i);
    }
    OSRestoreInterrupts(enabled);
    return player;
}

/* Frees a player and its notes */
void gcaxSndFreePlayer(GcaxPlayer *player) {
    BOOL enabled = OSDisableInterrupts();

    if (player->notes.head != NULL) {
        gcaxSndNoteListClear(&player->notes);
        player->notes.head = NULL;
    }
    player->flags &= ~GCAX_PLAYER_IN_USE;
    OSRestoreInterrupts(enabled);
}

/* Queues a MIDI message; it is dropped when the queue is full */
void gcaxSndQueueMidiEvent(GcaxPlayer *player, u32 event) {
    BOOL enabled = OSDisableInterrupts();

    if (player->eventCount < GCAX_EVENTS) {
        player->events[player->eventWrite] = event;
        player->eventCount++;
        player->eventWrite++;
        player->eventWrite %= GCAX_EVENTS;
    }
    OSRestoreInterrupts(enabled);
}

/* Handles the queued MIDI messages: note off and on, control and program change, pitch bend */
void gcaxSndProcessMidiEvents(GcaxPlayer *player) {
    BOOL enabled;
    u32 event;
    u8 channel;
    u8 data1;
    u8 data2;
    s32 priority;
    u8 status;

    while (player->eventCount != 0) {
        enabled = OSDisableInterrupts();
        player->eventCount--;
        event = player->events[player->eventRead];
        player->eventRead++;
        player->eventRead %= GCAX_EVENTS;
        OSRestoreInterrupts(enabled);

        status = (event >> 24) & 0xF0;
        channel = (event >> 24) & 0xF;
        data1 = (event >> 16) & 0xFF;
        data2 = (event >> 8) & 0xFF;
        priority = (s8)(event & 0xFF);
        switch (status) {
        case GCAX_MIDI_NOTE_OFF:
            if (!(player->channels[channel].flags & GCAX_CHANNEL_SUSTAIN)) {
                gcaxSndNoteOff(player, channel, data1, data2);
            }
            break;
        case GCAX_MIDI_NOTE_ON:
            if (data2 != 0) {
                gcaxSndNoteOn(player, channel, data1, data2, priority);
            } else if (!(player->channels[channel].flags & GCAX_CHANNEL_SUSTAIN)) {
                gcaxSndNoteOff(player, channel, data1, data2);
            }
            break;
        case GCAX_MIDI_POLY_AFTERTOUCH:
            break;
        case GCAX_MIDI_CONTROL_CHANGE:
            gcaxSndControlChange(player, channel, data1, data2);
            break;
        case GCAX_MIDI_PROGRAM_CHANGE:
            gcaxSndProgramChange(player, channel, data1);
            break;
        case GCAX_MIDI_CHANNEL_AFTERTOUCH:
            break;
        case GCAX_MIDI_PITCH_BEND:
            gcaxSndPitchBend(player, channel, ((data2 & 0x7F) << 7) + (data1 & 0x7F));
            break;
        }
    }
}

/* Releases the notes of a key on a channel. A player with GCAX_PLAYER_DROP_NOTES drops them at once
 * instead. The velocity is not used. */
static void gcaxSndNoteOff(GcaxPlayer *player, u8 channel, u8 key, u8 velocity) {
    GcaxNode *node;
    GcaxNote *note;
    GcaxNode *ref;
    GcaxVoice *voice;

    for (node = NULL; (node = gcaxSndNoteListNext(&player->notes, node)) != NULL;) {
        note = node->data;
        if (note != NULL && note->channel == channel && note->key == key) {
            if (player->flags & GCAX_PLAYER_DROP_NOTES) {
                gcaxSndNoteListRemove(&player->notes, node);
            } else {
                for (ref = NULL; (ref = gcaxSndListNext(&note->voices, ref)) != NULL;) {
                    voice = ref->data;
                    if (voice != NULL && voice->envState < GCAX_ENV_RELEASE_START) {
                        voice->envState = GCAX_ENV_RELEASE_START;
                    }
                }
            }
        }
    }
}

/* Starts a note and adds it to the player's note list */
static void gcaxSndNoteOn(GcaxPlayer *player, u8 channel, u8 key, u8 velocity, s32 priority) {
    GcaxNote *note;
    GcaxNode *node = gcaxSndNoteListAdd(&player->notes, NULL);

    if (node != NULL) {
        note = gcaxSndStartNote(player, channel, key, velocity, priority);
        if (note == NULL) {
            gcaxSndNoteListRemove(&player->notes, node);
        } else {
            note->owner = player;
            note->key = key;
            note->channel = channel;
            node->data = note;
        }
    }
}

/* MIDI control change */
void gcaxSndControlChange(GcaxPlayer *player, u8 channel, u8 control, u8 value) {
    s32 send;
    s32 route;

    value &= 0x7F;
    switch (control) {
    case GCAX_MIDI_CC_BANK_MSB:
    case GCAX_MIDI_CC_BANK_LSB:
        player->channels[channel].bank = value;
        break;
    case GCAX_MIDI_CC_VOLUME:
        player->channels[channel].volume = value;
        gcaxSndUpdateMix(player, channel);
        break;
    case GCAX_MIDI_CC_PAN:
        player->channels[channel].pan = value;
        player->channels[channel].surroundPan = -1;
        gcaxSndUpdateMix(player, channel);
        break;
    case GCAX_MIDI_CC_EXPRESSION:
        player->channels[channel].expression = value;
        gcaxSndUpdateMix(player, channel);
        break;
    case GCAX_MIDI_CC_SURROUND_REAR:
        player->channels[channel].surroundRear = value;
        gcaxSndUpdateMix(player, channel);
        break;
    case GCAX_MIDI_CC_SURROUND_PAN:
        value &= 0x7F; /* the RC1 prototype masks it a second time */
        if (value <= 64) {
            send = value * 2;
            if (send > 127) {
                send = 127;
            }
            route = 0;
        } else {
            route = 127;
            send = (127 - value) * 2;
        }
        player->channels[channel].surroundPan = send;
        player->channels[channel].surroundRear = route;
        gcaxSndUpdateMix(player, channel);
        break;
    case GCAX_MIDI_CC_SUSTAIN:
        if (value >= 64) {
            player->channels[channel].flags |= GCAX_CHANNEL_SUSTAIN;
        } else {
            player->channels[channel].flags &= ~GCAX_CHANNEL_SUSTAIN;
        }
        break;
    case GCAX_MIDI_CC_RESET_ALL_CONTROLLERS:
        gcaxSndResetChannel(player, channel);
        gcaxSndUpdateMix(player, channel);
        break;
    }
}

/* MIDI program change */
static void gcaxSndProgramChange(GcaxPlayer *player, u8 channel, u8 program) {
    player->channels[channel].program = program & 0x7F;
}

/* MIDI pitch bend: a 14-bit value centred on 0x2000 */
void gcaxSndPitchBend(GcaxPlayer *player, u8 channel, u16 bend) {
    player->channels[channel].pitchBend = bend & 0x3FFF;
    gcaxSndUpdateBend(player, channel);
}

/* Called when a controller has changed a channel's volume, pan, expression, surroundRear or
 * surroundPan. The body is empty in the prototype as well. */
static void gcaxSndUpdateMix(GcaxPlayer *player, int channel) {}

/* Updates a channel's pitch bend offset: the bend relative to its centre */
static void gcaxSndUpdateBend(GcaxPlayer *player, int channel) {
    player->channels[channel].pitchBendOffset = player->channels[channel].pitchBend - 0x2000;
}

/* Recomputes every channel's pitch bend offset */
void gcaxSndRefreshChannels(GcaxPlayer *player) {
    int i;

    if (player->flags & GCAX_PLAYER_IN_USE) {
        for (i = 0; i < GCAX_CHANNELS; i++) {
            gcaxSndUpdateMix(player, i);
            gcaxSndUpdateBend(player, i);
        }
    }
}

/* Updates envelope, mix and pitch of all voices of the player's notes */
void gcaxSndUpdatePlayerVoices(GcaxPlayer *player) {
    GcaxNode *node;

    if (!(player->flags & GCAX_PLAYER_IN_USE)) {
        return;
    }
    for (node = NULL; (node = gcaxSndNoteListNext(&player->notes, node)) != NULL;) {
        GcaxNode *ref;
        int channel = ((GcaxNote *)node->data)->channel;

        for (ref = NULL;
             (ref = gcaxSndVoiceListNext(&((GcaxNote *)node->data)->voices, ref)) != NULL;) {
            gcaxSndUpdateVoiceEnvelope(ref->data);
            gcaxSndUpdateVoiceMix(ref->data, player);
            gcaxSndUpdateVoicePitch(ref->data, player->channels[channel].pitchBendOffset,
                                    player->pitchScale);
        }
    }
}

/* Sets the volume from the fade's remaining time. When none is left, the volume becomes the target
 * and the fade ends. */
static void gcaxSndApplyVolumeFade(GcaxPlayer *player) {
    if (player->volumeFade.remaining <= 0.0f) {
        player->volume = player->volumeFade.target;
        player->volumeFade.time = 0.0f;
        player->volumeFade.remaining = -1.0f;
    } else {
        player->volume = (player->volumeFade.target - player->volumeFade.start) *
                             (1.0f - player->volumeFade.remaining / player->volumeFade.time) +
                         player->volumeFade.start;
    }
}

/* Advances the volume fade by one 5 ms tick */
void gcaxSndStepVolumeFade(GcaxPlayer *player) {
    if (player->volumeFade.remaining >= 0.0f) {
        player->volumeFade.remaining -= 5.0f;
        gcaxSndApplyVolumeFade(player);
    }
}

/* Starts a volume fade to target over time milliseconds */
void gcaxSndStartVolumeFade(GcaxPlayer *player, f32 target, f32 time) {
    BOOL enabled = OSDisableInterrupts();

    player->volumeFade.start = player->volume;
    player->volumeFade.target = target;
    player->volumeFade.time = time;
    player->volumeFade.remaining = time;
    gcaxSndApplyVolumeFade(player);
    OSRestoreInterrupts(enabled);
}

/* Sets the pitch scale from the fade's remaining time. When none is left, the pitch scale becomes
 * the target and the fade ends. */
static void gcaxSndApplyPitchFade(GcaxPlayer *player) {
    if (player->pitchFade.remaining <= 0.0f) {
        player->pitchScale = player->pitchFade.target;
        player->pitchFade.time = 0.0f;
        player->pitchFade.remaining = -1.0f;
    } else {
        player->pitchScale = (player->pitchFade.target - player->pitchFade.start) *
                                 (1.0f - player->pitchFade.remaining / player->pitchFade.time) +
                             player->pitchFade.start;
    }
}

/* Advances the pitch fade by one 5 ms tick */
void gcaxSndStepPitchFade(GcaxPlayer *player) {
    if (player->pitchFade.remaining >= 0.0f) {
        player->pitchFade.remaining -= 5.0f;
        gcaxSndApplyPitchFade(player);
    }
}

/* Starts a pitch scale fade to target over time milliseconds */
void gcaxSndStartPitchFade(GcaxPlayer *player, f32 target, f32 time) {
    BOOL enabled = OSDisableInterrupts();

    player->pitchFade.start = player->pitchScale;
    player->pitchFade.target = target;
    player->pitchFade.time = time;
    player->pitchFade.remaining = time;
    gcaxSndApplyPitchFade(player);
    OSRestoreInterrupts(enabled);
}
