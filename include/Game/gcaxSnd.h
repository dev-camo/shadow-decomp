#ifndef GAME_GCAXSND_H
#define GAME_GCAXSND_H

#include <dolphin/ar.h>
#include <dolphin/ax.h>
#include <dolphin/axfx.h>
#include <dolphin/os.h>
#include <dolphin/types.h>
#include "layout_check.h"

/* Sega's GameCube AX sound library ("AX SDLIB" in its messages). Only the parts of its work area
 * used by recovered code are mapped; the type and field names are inferred. Of the function names,
 * only gcaxSndMalloc and gcaxNewAramBank come from the library itself (its messages). */

#define GCAX_ARQ_REQUESTS 64
#define GCAX_BANKS 16

/* Header of a block in the sound heap; the block's memory follows it. */
typedef struct GcaxMemBlock {
    /* 0x00 */ u16 magic; /* GCAX_MEM_FREE or GCAX_MEM_USED */
    /* 0x02 */ u16 field_0x2;
    /* 0x04 */ struct GcaxMemBlock *next;
    /* 0x08 */ u8 field_0x8[0x18];
} GcaxMemBlock;
CHECK_SIZEOF(GcaxMemBlock, 0x20);

#define GCAX_MEM_FREE 0x4D46 /* 'MF' */
#define GCAX_MEM_USED 0x4D42 /* 'MB' */

/* An address range: an ARAM bank, or a main-memory copy of a bank's data. */
typedef struct GcaxRange {
    /* 0x0 */ u32 addr;
    /* 0x4 */ u32 size;
} GcaxRange;
CHECK_SIZEOF(GcaxRange, 0x8);

typedef void (*GcaxCallback)(void *arg);

/* A singly linked list of heap-allocated nodes; the node's payload follows its next pointer. */
typedef struct GcaxNode {
    /* 0x0 */ struct GcaxNode *next;
    /* 0x4 */ void *data;
} GcaxNode;
CHECK_SIZEOF(GcaxNode, 0x8);

typedef struct GcaxList {
    /* 0x0 */ GcaxNode *head;
} GcaxList;
CHECK_SIZEOF(GcaxList, 0x4);

typedef void (*GcaxNodeFunc)(GcaxNode *node);
typedef int (*GcaxNodePredicate)(GcaxNode *node);

/* Bank data (the MPBP section copied into the sound heap). Its tables are located by words that
 * hold a count in the top byte and a byte offset from the bank header in the low 24 bits. */
#define GCAX_COUNT(word) ((word) >> 24)
#define GCAX_OFFSET(word) ((word) & 0xFFFFFF)

typedef struct GcaxBankHeader {
    /* 0x0 */ u32 samples;        /* GcaxSample table */
    /* 0x4 */ u32 velocityCurves; /* 128-byte curves */
    /* 0x8 */ u32 programs;       /* words locating each program's GcaxLayer table */
} GcaxBankHeader;
CHECK_SIZEOF(GcaxBankHeader, 0xC);

/* A sample: a DSP ADPCM header (addresses relative to the sample's ARAM data), its sample format
 * and its offset in the bank's ARAM range (0x50 bytes). */
typedef struct GcaxSample {
    /* 0x00 */ u32 numSamples;
    /* 0x04 */ u32 numNibbles;
    /* 0x08 */ u32 sampleRate;
    /* 0x0C */ u16 loopFlag;
    /* 0x0E */ u16 field_0xE;
    /* 0x10 */ u32 loopStart;
    /* 0x14 */ u32 end;
    /* 0x18 */ u32 current;
    /* 0x1C */ u16 coef[16];
    /* 0x3C */ u16 gain;
    /* 0x3E */ u16 predScale;
    /* 0x40 */ u16 yn1;
    /* 0x42 */ u16 yn2;
    /* 0x44 */ u16 loopPredScale;
    /* 0x46 */ u16 loopYn1;
    /* 0x48 */ u16 loopYn2;
    /* 0x4A */ u8 format; /* AX_PB_FORMAT_ADPCM, AX_PB_FORMAT_PCM16, or AX_PB_FORMAT_PCM8 */
    /* 0x4C */ u32 offset;
} GcaxSample;
CHECK_SIZEOF(GcaxSample, 0x50);

/* A layer of a program (0x10 bytes). */
typedef struct GcaxLayer {
    /* 0x0 */ u32 regions; /* locates the GcaxRegion table */
    /* 0x4 */ u8 bendRangeUp;
    /* 0x5 */ u8 bendRangeDown;
    /* 0x6 */ u8 field_0x6[0xA];
} GcaxLayer;
CHECK_SIZEOF(GcaxLayer, 0x10);

/* A key/velocity region of a layer (0x40 bytes). */
typedef struct GcaxRegion {
    /* 0x00 */ u32 sample;
    /* 0x04 */ u8 field_0x4;
    /* 0x05 */ u8 velocityCurve;
    /* 0x06 */ u8 velocityMin;
    /* 0x07 */ u8 velocityMax;
    /* 0x08 */ u8 keyMin;
    /* 0x09 */ u8 keyMax;
    /* 0x0A */ u8 directLevel;
    /* 0x0B */ u8 pan;
    /* 0x0C */ u8 rootKey;
    /* 0x0D */ u8 fineTune;
    /* 0x0E */ u8 auxBus; /* GCAX_AUX_BUS_A enables the aux A send */
    /* 0x0F */ u8 auxLevel;
    /* 0x10 */ u8 attack;
    /* 0x11 */ u8 decay;
    /* 0x12 */ u8 sustainDecay;
    /* 0x13 */ u8 sustain;
    /* 0x14 */ u8 release;
    /* 0x15 */ u8 envScale;
    /* 0x16 */ u8 attenuation; /* linear attenuation: 0 loudest, 255 quietest */
    /* 0x17 */ u8 field_0x17[0x29];
} GcaxRegion;
CHECK_SIZEOF(GcaxRegion, 0x40);

struct GcaxPlayer;
struct GcaxNote;

#define GCAX_VOICES 64
#define GCAX_NOTES 64
#define GCAX_CHANNELS 16

/* Voice flags */
#define GCAX_VOICE_USED 0x80000000
#define GCAX_VOICE_DROPPED 0x40000000 /* AX dropped the voice; it waits for a new one */
#define GCAX_VOICE_STARTED 0x2
#define GCAX_VOICE_STOPPED 0x1

/* Voice envelope states (names inferred from gcaxSndUpdateVoiceEnvelope). */
#define GCAX_ENV_ATTACK 0
#define GCAX_ENV_DECAY 1
#define GCAX_ENV_SUSTAIN_START 2
#define GCAX_ENV_SUSTAIN 3
#define GCAX_ENV_RELEASE_START 4
#define GCAX_ENV_RELEASE 5

/* One AX voice playing a region of an instrument (0x10C bytes). */
typedef struct GcaxVoice {
    /* 0x000 */ s32 flags; /* GCAX_VOICE_* */
    /* 0x004 */ s32 index;
    /* 0x008 */ s32 field_0x8;
    /* 0x00C */ s32 field_0xC;
    /* 0x010 */ f32 volume;
    /* 0x014 */ f32 pitchRatio;
    /* 0x018 */ s32 bendRangeUp;
    /* 0x01C */ s32 bendRangeDown;
    /* 0x020 */ s32 directLevel;
    /* 0x024 */ s32 pan;
    /* 0x028 */ s32 attenuation;
    /* 0x02C */ f32 gainL;
    /* 0x030 */ f32 gainR;
    /* 0x034 */ AXVPB *vpb;
    /* 0x038 */ AXPBADDR addr;
    /* 0x048 */ AXPBSRC src;
    /* 0x056 */ AXPBADPCM adpcm;
    /* 0x07E */ AXPBADPCMLOOP adpcmLoop;
    /* 0x084 */ AXPBMIX mix;
    /* 0x0A8 */ f32 time;
    /* 0x0AC */ f32 envLevel; /* normalized 0 to 1 */
    /* 0x0B0 */ f32 envGain;
    /* 0x0B4 */ f32 attackTime;
    /* 0x0B8 */ f32 decayTime;
    /* 0x0BC */ f32 sustainDecayTime;
    /* 0x0C0 */ f32 releaseTime;
    /* 0x0C4 */ f32 sustainLevel;
    /* 0x0C8 */ f32 attackRate;
    /* 0x0CC */ f32 decayRate;
    /* 0x0D0 */ f32 sustainDecayRate;
    /* 0x0D4 */ f32 releaseRate;
    /* 0x0D8 */ s32 envState; /* GCAX_ENV_* */
    /* 0x0DC */ s32 auxBus;
    /* 0x0E0 */ s32 auxLevel;
    /* 0x0E4 */ s32 startBank; /* gcaxSndStartRegionVoice's arguments, kept to restart the voice */
    /* 0x0E8 */ GcaxLayer *startLayer;
    /* 0x0EC */ GcaxBankHeader *startBankData;
    /* 0x0F0 */ GcaxRegion *startRegion;
    /* 0x0F4 */ s32 startKey;
    /* 0x0F8 */ u8 *startVelocityCurves;
    /* 0x0FC */ s32 startVelocity;
    /* 0x100 */ s32 velocity;
    /* 0x104 */ u32 field_0x104;
    /* 0x108 */ struct GcaxNote *note;
} GcaxVoice;
CHECK_SIZEOF(GcaxVoice, 0x10C);

/* A sounding note and the voices playing it (0x14 bytes). */
typedef struct GcaxNote {
    /* 0x00 */ u8 active;
    /* 0x01 */ u8 numVoices;
    /* 0x02 */ u8 channel;
    /* 0x03 */ u8 key;
    /* 0x04 */ u8 velocity;
    /* 0x08 */ s32 priority;
    /* 0x0C */ struct GcaxPlayer *owner;
    /* 0x10 */ GcaxList voices;
} GcaxNote;
CHECK_SIZEOF(GcaxNote, 0x14);

/* Bit of GcaxChannel.flags set while the sustain pedal (MIDI controller 0x40) is down. The name
 * is inferred. */
#define GCAX_CHANNEL_SUSTAIN 0x1

/* MIDI channel state of a player (0x48 bytes). */
typedef struct GcaxChannel {
    /* 0x00 */ u32 flags; /* GCAX_CHANNEL_SUSTAIN */
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ s32 bank;
    /* 0x0C */ s32 program;
    /* 0x10 */ s32 volume;
    /* 0x14 */ s32 expression;
    /* 0x18 */ s32 pan;
    /* 0x1C */ s32 pitchBend;
    /* 0x20 */ s32 surroundRear; /* surround: <= 64 front, > 64 rear (vAuxB); scales aux A */
    /* 0x24 */ s32 surroundPan;  /* surround: 0 to 127 pan, or -1 to use channel pan */
    /* 0x28 */ s32 field_0x28;
    /* 0x2C */ s32 pitchBendOffset; /* pitchBend - 0x2000 */
    /* 0x30 */ f32 gainR;
    /* 0x34 */ f32 gainL;
    /* 0x38 */ u32 field_0x38;
    /* 0x3C */ f32 field_0x3C;
    /* 0x40 */ f32 field_0x40;
    /* 0x44 */ u32 field_0x44;
} GcaxChannel;
CHECK_SIZEOF(GcaxChannel, 0x48);

#define GCAX_PLAYERS 8
#define GCAX_LOADS 64

/* Bits of GcaxPlayer.flags and GcaxPlayer.state. All four names are inferred from behaviour:
 * IN_USE is set and cleared when a player is allocated and freed, PAUSED by pause and resume,
 * SEQUENCE when a sequence starts, and DROP_NOTES from gcaxSndNoteOff, where a note-off drops the
 * notes at once instead of releasing them. */
#define GCAX_PLAYER_IN_USE 0x80000000
#define GCAX_PLAYER_DROP_NOTES 0x40000000
#define GCAX_PLAYER_PAUSED 0x1
#define GCAX_PLAYER_SEQUENCE 0x2

/* A bank file load request (0x14 bytes). */
typedef struct GcaxLoad {
    /* 0x00 */ u8 used;
    /* 0x01 */ s8 request; /* ARAM request slot to wait for, or -1 */
    /* 0x04 */ u8 *file;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ GcaxCallback callback;
    /* 0x10 */ void *arg;
} GcaxLoad;
CHECK_SIZEOF(GcaxLoad, 0x14);

#define GCAX_EVENTS 1024

/* A linear fade of a player value from start to target over time milliseconds. */
typedef struct GcaxFade {
    /* 0x0 */ f32 target;
    /* 0x4 */ f32 start;
    /* 0x8 */ f32 time;
    /* 0xC */ f32 remaining; /* counts down in 5 ms ticks; negative when no fade runs */
} GcaxFade;
CHECK_SIZEOF(GcaxFade, 0x10);

/* A Standard MIDI File track being played (0x58 bytes). Times are in ticks. */
typedef struct GcaxSequence {
    /* 0x00 */ s16 field_0x0;
    /* 0x04 */ s32 division; /* ticks per quarter note */
    /* 0x08 */ f32 time;     /* of the last event read; the next is due delta ticks later */
    /* 0x0C */ f32 prevTime;
    /* 0x10 */ f32 now;
    /* 0x14 */ f32 prevNow;
    /* 0x18 */ f32 tempo; /* quarter notes per minute */
    /* 0x1C */ f32 loopTempo;
    /* 0x20 */ OSTime startTime;
    /* 0x28 */ OSTime lastTime;
    /* 0x30 */ u8 runningStatus;
    /* 0x34 */ f32 beatTime; /* seconds per quarter note */
    /* 0x38 */ f32 delta;
    /* 0x3C */ s32 priority;
    /* 0x40 */ u8 *start;
    /* 0x44 */ u8 *cursor; /* NULL when the track has ended */
    /* 0x48 */ u8 *loopStart;
    /* 0x4C */ f32 loopTime;
    /* 0x50 */ f32 loopNow;
    /* 0x54 */ s32 loopCount;
} GcaxSequence;
CHECK_SIZEOF(GcaxSequence, 0x58);

/* A MIDI sequence player; only the members used so far are mapped. */
typedef struct GcaxPlayer {
    /* 0x0000 */ s32 flags; /* GCAX_PLAYER_IN_USE, GCAX_PLAYER_DROP_NOTES */
    /* 0x0004 */ u32 state; /* GCAX_PLAYER_PAUSED, GCAX_PLAYER_SEQUENCE */
    /* 0x0008 */ f32 volume;
    /* 0x000C */ f32 field_0xC;
    /* 0x0010 */ f32 field_0x10;
    /* 0x0014 */ GcaxFade volumeFade;
    /* 0x0024 */ f32 pitchScale;
    /* 0x0028 */ f32 field_0x28;
    /* 0x002C */ GcaxFade pitchFade;
    /* 0x003C */ f32 auxSendOffset; /* added to aux A send gain; stays 0 in retail */
    /* 0x0040 */ OSTime pauseTime;
    /* 0x0048 */ GcaxSequence seq;
    /* 0x00A0 */ GcaxList notes; /* nodes whose data is a GcaxNote */
    /* 0x00A4 */ GcaxChannel channels[GCAX_CHANNELS];
    /* 0x0524 */ u32 events[GCAX_EVENTS]; /* queued MIDI: status, data 1, data 2, priority */
    /* 0x1524 */ s32 eventRead;
    /* 0x1528 */ s32 eventWrite;
    /* 0x152C */ s32 eventCount;
} GcaxPlayer;
CHECK_SIZEOF(GcaxPlayer, 0x1530);

typedef struct GcaxWork {
    /* 0x00000 */ s32 active; /* set once the library is set up */
    /* 0x00004 */ u32 size;   /* sizeof(GcaxWork) */
    /* 0x00008 */ s32 lock;   /* nesting count; the frame update runs only at 1 */
    /* 0x0000C */ s32 numVoices;
    /* 0x00010 */ s32 numNotes;
    /* 0x00014 */ u8 field_0x14[0x4];
    /* 0x00018 */ OSTime time; /* of the current frame update */
    /* 0x00020 */ OSTime prevTime;
    /* 0x00028 */ s32 elapsed;      /* low word of time - the sequence's last time */
    /* 0x0002C */ f32 masterGainDb; /* dB offset added to voice levels; stays 0 in retail */
    /* 0x00030 */ u8 field_0x30[0x8];
    /* 0x00038 */ s32 maxVoices;
    /* 0x0003C */ s32 acquiredVoices;
    /* 0x00040 */ s32 frames;          /* frame updates run from the AX callback */
    /* 0x00044 */ s32 pauseKeepsNotes; /* 1: pause/resume keeps notes; else pause clears */
    /* 0x00048 */ u8 field_0x48[0x4];
    /* 0x0004C */ s32 noteCursor;
    /* 0x00050 */ s32 voiceCursor;
    /* 0x00054 */ GcaxVoice voices[GCAX_VOICES];
    /* 0x04354 */ GcaxNote notes[GCAX_NOTES];
    /* 0x04854 */ GcaxMemBlock *heapHead;
    /* 0x04858 */ u32 heapSize;
    /* 0x0485C */ ARQRequest requests[GCAX_ARQ_REQUESTS];
    /* 0x0505C */ u8 requestBusy[GCAX_ARQ_REQUESTS]; /* cleared by the ARQ callback */
    /* 0x0509C */ u32 arqOwner;
    /* 0x050A0 */ GcaxCallback requestCallback[GCAX_ARQ_REQUESTS];
    /* 0x051A0 */ void *requestCallbackArg[GCAX_ARQ_REQUESTS];
    /* 0x052A0 */ u8 field_0x52A0[0x4];
    /* 0x052A4 */ u32 aramSize;
    /* 0x052A8 */ s32 aramRest;
    /* 0x052AC */ u32 aramNext;
    /* 0x052B0 */ u32 aramBase;
    /* 0x052B4 */ u32 silenceAddr; /* ARAM sample used when a region has no loop (inferred) */
    /* 0x052B8 */ u32 config[GCAX_BANKS]; /* ARAM bank sizes */
    /* 0x052F8 */ GcaxRange aramBank[GCAX_BANKS];
    /* 0x05378 */ GcaxRange bankData[GCAX_BANKS];
    /* 0x053F8 */ GcaxRange soundData[GCAX_BANKS];
    /* 0x05478 */ GcaxPlayer players[GCAX_PLAYERS];
    /* 0x0FDF8 */ u8 field_0xFDF8[0x2];
    /* 0x0FDFA */ u8 monoMix;
    /* 0x0FDFB */ u8 auxMix;
    /* 0x0FDFC */ struct GcaxNote *searchNote; /* the note gcaxSndMatchSearchNote looks for */
    /* 0x0FE00 */ u8 field_0xFE00[0x4];
    /* 0x0FE04 */ AXFX_REVERBSTD reverbStd;
    /* 0x0FF58 */ AXFX_REVERBHI reverbHi;
    /* 0x10138 */ AXFX_CHORUS chorus;
    /* 0x101D4 */ AXFX_DELAY delay;
    /* 0x10234 */ u8 field_0x10234[0x3804];
    /* 0x13A38 */ u8 inCallback; /* frame updates run from the AX callback with interrupts on */
    /* 0x13A39 */ u8 callbackCount;
    /* 0x13A3A */ u8 field_0x13A3A;
    /* 0x13A3B */ u8 lockedFrames; /* frame updates skipped while locked */
    /* 0x13A3C */ u8 field_0x13A3C[0x8];
    /* 0x13A44 */ f32 seqTickScale; /* multiplier on sequence frame ticks */
    /* 0x13A48 */ u8 field_0x13A48[0x4];
    /* 0x13A4C */ u8 silence[0x520]; /* 0x500 zero bytes at the first 32-byte boundary */
    /* 0x13F6C */ GcaxLoad loads[GCAX_LOADS];
    /* 0x1446C */ u8 loadAsync;
} GcaxWork;
CHECK_SIZEOF(GcaxWork, 0x14470);

/* A MIDI message (type and member names inferred): gcaxSndBuildMidiMessage fills its four bytes
 * and gcaxSndSendMidiMessage queues the first three with a priority. The members' types follow
 * from these two: with a status of type u8, gcaxSndBuildMidiMessage would set up its argument
 * list in another order (USA (GUPE8P) 0x8043F4F8 to 0x8043F508), and gcaxSndSendMidiMessage
 * would mask a data1 of type char (0x8043F3EC). */
typedef struct GcaxMidiMessage {
    /* 0x0 */ char status;
    /* 0x1 */ u8 data1;
    /* 0x2 */ u8 data2;     /* 0 for messages with one data byte */
    /* 0x3 */ u8 field_0x3; /* always 0 */
} GcaxMidiMessage;
CHECK_SIZEOF(GcaxMidiMessage, 0x4);

/* Header of a bank file section: two magic words, then the size of the data that follows. */
typedef struct GcaxFileHeader {
    /* 0x0 */ u32 magic; /* 'gcax' */
    /* 0x4 */ u32 kind;  /* 'MSB ', 'MPBW' or 'MPBP' */
    /* 0x8 */ u32 field_0x8;
    /* 0xC */ u32 size;
} GcaxFileHeader;
CHECK_SIZEOF(GcaxFileHeader, 0x10);

#define GCAX_MAGIC 0x67636178     /* 'gcax' */
#define GCAX_KIND_MSB 0x4D534220  /* 'MSB ' */
#define GCAX_KIND_MPBW 0x4D504257 /* 'MPBW' */
#define GCAX_KIND_MPBP 0x4D504250 /* 'MPBP' */
#define GCAX_KIND_MLT 0x4D4C5420  /* 'MLT ' */
#define GCAX_KIND_MLTM 0x4D4C544D /* 'MLTM' */
#define GCAX_KIND_MSBM 0x4D53424D /* 'MSBM' */

/* MIDI channel status bytes and SMF meta-event constants used by gcaxSnd and AudioGCN. */
#define GCAX_MIDI_NOTE_OFF 0x80
#define GCAX_MIDI_NOTE_ON 0x90
#define GCAX_MIDI_POLY_AFTERTOUCH 0xA0
#define GCAX_MIDI_CONTROL_CHANGE 0xB0
#define GCAX_MIDI_PROGRAM_CHANGE 0xC0
#define GCAX_MIDI_CHANNEL_AFTERTOUCH 0xD0
#define GCAX_MIDI_PITCH_BEND 0xE0
#define GCAX_MIDI_META_EVENT 0xFF

#define GCAX_MIDI_META_END_OF_TRACK 0x2F
#define GCAX_MIDI_META_SET_TEMPO 0x51

/* MIDI controller numbers handled by gcaxSndControlChange and gcaxSndSeqUpdate (0x1F, 0x3E, and
 * 0x3F are library-specific; names inferred from their handlers). */
#define GCAX_MIDI_CC_BANK_MSB 0x00
#define GCAX_MIDI_CC_VOLUME 0x07
#define GCAX_MIDI_CC_PAN 0x0A
#define GCAX_MIDI_CC_EXPRESSION 0x0B
#define GCAX_MIDI_CC_LOOP 0x1F /* a loop marker in a sequence */
#define GCAX_MIDI_CC_BANK_LSB 0x20
#define GCAX_MIDI_CC_SURROUND_PAN 0x3E  /* sets surroundPan and surroundRear from one value */
#define GCAX_MIDI_CC_SURROUND_REAR 0x3F /* sets only surroundRear */
#define GCAX_MIDI_CC_SUSTAIN 0x40
#define GCAX_MIDI_CC_RESET_ALL_CONTROLLERS 0x79

/* Aux buses and aux effects selected by gcaxSndSetAuxEffect (names inferred). */
#define GCAX_AUX_BUS_A 0
#define GCAX_AUX_BUS_B 1

#define GCAX_AUX_EFFECT_NONE 0
#define GCAX_AUX_EFFECT_REVERB_STD 1
#define GCAX_AUX_EFFECT_REVERB_HI 2
#define GCAX_AUX_EFFECT_CHORUS 3
#define GCAX_AUX_EFFECT_DELAY 4

/* Output mix modes accepted by gcaxSndSetMixMode (names inferred). */
#define GCAX_MIX_MODE_MONO 0
#define GCAX_MIX_MODE_STEREO 1

/* Bank-list (MLT) entry kinds handled by gcaxSndLoadBankList (names inferred). */
#define GCAX_MLT_KIND_TONE_BANK 1
#define GCAX_MLT_KIND_SEQ_BANK 4

/* Reports the source file and line, then hangs. The line is compiled into the code: the panics in
 * gcaxSndMemory.c are on lines 174 and 194, the same lines as in the RC1 prototype (disc ID
 * GUPP8P). The messages format __LINE__ with %s ("... at %s:%s"), as the original does, so the
 * number is passed where a string is expected; the format is kept to match. */
#define GCAX_PANIC(message)                                                                        \
    do {                                                                                           \
        OSReport(message, __FILE__, __LINE__);                                                     \
        for (;;) {                                                                                 \
        }                                                                                          \
    } while (0)

#ifdef __cplusplus
extern "C" {
#endif

/* Global sound work area pointer (name inferred). */
extern GcaxWork *g_gcaxSndWork;

/* ARAM banks, loading and the sound heap (Game/gcaxSndMemory.c; gcaxNewAramBank and gcaxSndMalloc
 * from OSReport messages, other names inferred) */

/* Reserves size bytes (rounded up to 32) of the remaining ARAM for bank: 0, or -1 with a report. */
int gcaxNewAramBank(int bank, int size);
/* Loads a bank file: MPBW data to the bank's ARAM, MPBP data to the sound heap; request or < 0. */
int gcaxSndLoadToneBank(int bank, u8 *file, GcaxCallback callback, void *arg, int async);
/* Copies a sound bank file (MSB section) into the sound heap, then optionally calls callback. */
int gcaxSndLoadSeqBank(int bank, u8 *file, GcaxCallback callback, void *arg, int notify);
/* Sets up the sound heap in [base, base + size), aligned to 32 bytes. */
void gcaxSndInitHeap(u8 *base, u32 size);
/* First-fit allocation of size bytes (rounded up to 32) from the sound heap; NULL on failure. */
void *gcaxSndMalloc(u32 size);
/* Frees a block from gcaxSndMalloc, merging it with free neighbours. */
void gcaxSndFree(void *ptr);
/* Copies main memory to ARAM and waits until the transfer is done. */
void gcaxSndCopyToAramSync(u32 source, u32 dest, u32 length, GcaxCallback callback, void *arg);
/* Copies main memory to ARAM; waits for the transfer unless async. Returns the request slot. */
int gcaxSndCopyToAram(u32 source, u32 dest, u32 length, GcaxCallback callback, void *arg,
                      int async);

/* settings, gain conversion and lists (Game/fn_8043B25C.c; names inferred) */
void gcaxSndInitDefaults(void);
f32 gcaxSndDbToGain(f32 db);
GcaxNode *gcaxSndListNext(GcaxList *list, GcaxNode *node);
GcaxNode *gcaxSndListFind(GcaxList *list, GcaxNodePredicate predicate);
void gcaxSndListClear(GcaxList *list, GcaxNodeFunc destroy);
void gcaxSndListRemove(GcaxNode *target, GcaxList *list, GcaxNodeFunc destroy);
GcaxNode *gcaxSndListAppend(u32 size, GcaxList *list, GcaxNodeFunc init);

/* notes (Game/fn_8043B5FC.c; names inferred) */
void gcaxSndCleanupFinishedNotes(GcaxList *notes);
void gcaxSndPauseNoteList(GcaxList *notes);
void gcaxSndResumeNoteList(GcaxList *notes);
int gcaxSndMatchSearchNote(GcaxNode *node);
void gcaxSndNoteListClear(GcaxList *notes);
void gcaxSndNoteListRemove(GcaxList *notes, GcaxNode *ref);
void gcaxSndDestroyNoteRef(GcaxNode *ref);
GcaxNode *gcaxSndNoteListNext(GcaxList *notes, GcaxNode *ref);
GcaxNode *gcaxSndNoteListAdd(GcaxList *notes, GcaxNote *note);
GcaxNote *gcaxSndStartNote(void *player, int channel, s32 key, int velocity, int priority);
int gcaxSndGetActiveNoteCount(void);
void gcaxSndReleaseNote(GcaxNote *note);
GcaxNote *gcaxSndStealNotesForVoices(int priority, int count);
GcaxNote *gcaxSndStealNote(int priority);

/* voices and instruments (Game/fn_8043BD80.c; names inferred) */
void gcaxSndRestartVoice(GcaxVoice *voice);
void gcaxSndStopVoice(GcaxVoice *voice);
void gcaxSndUpdateVoiceEnvelope(GcaxVoice *voice);
void gcaxSndVoiceListClear(GcaxList *voices);
void gcaxSndDestroyVoiceRef(GcaxNode *ref);
GcaxNode *gcaxSndVoiceListNext(GcaxList *voices, GcaxNode *ref);
GcaxNode *gcaxSndVoiceListAdd(GcaxList *voices, GcaxVoice *voice);
void gcaxSndUpdateVoicePitch(GcaxVoice *voice, s32 bend, f32 scale);
void gcaxSndUpdateVoiceMix(GcaxVoice *voice, void *handle);
void gcaxSndStartNoteVoices(GcaxList *voices, s32 bank, s32 program, s32 key, s32 velocity);
int gcaxSndCountProgramRegions(s32 bank, s32 program, s32 key);
void gcaxSndStartRegionVoice(s32 bank, GcaxVoice *voice, GcaxLayer *layer, GcaxBankHeader *header,
                             GcaxRegion *region, s32 key, u8 *velocityCurves, s32 velocity);
u32 gcaxSndApplyPitchBend(s32 bendUnits, f32 base);
f32 gcaxSndCalcPitchScale(s32 steps);
f32 gcaxSndCalcNotePitchRatio(s32 rootKey, s32 fineTune, s32 key);
int gcaxSndGetUsedVoiceCount(void);
GcaxVoice *gcaxSndAllocVoice(GcaxNote *note, s32 arg1, s32 arg2);
void gcaxSndInitVoices(void);
void gcaxSndVoiceDropCallback(void *vpb);

/* players and their MIDI messages (Game/fn_8043D7B4.c; names inferred) */
void gcaxSndStartPitchFade(GcaxPlayer *player, f32 target, f32 time);
void gcaxSndStepPitchFade(GcaxPlayer *player);
void gcaxSndStartVolumeFade(GcaxPlayer *player, f32 target, f32 time);
void gcaxSndStepVolumeFade(GcaxPlayer *player);
void gcaxSndUpdatePlayerVoices(GcaxPlayer *player);
void gcaxSndRefreshChannels(GcaxPlayer *player);
void gcaxSndPitchBend(GcaxPlayer *player, u8 channel, u16 bend);
void gcaxSndControlChange(GcaxPlayer *player, u8 channel, u8 control, u8 value);
void gcaxSndProcessMidiEvents(GcaxPlayer *player);
void gcaxSndQueueMidiEvent(GcaxPlayer *player, u32 event);
void gcaxSndFreePlayer(GcaxPlayer *player);
GcaxPlayer *gcaxSndAllocPlayer(void);
void gcaxSndResetChannel(GcaxPlayer *player, int channel);

/* setup and frame update (Game/fn_8043E2B4.c; names inferred) */
void gcaxSndSetAuxEffect(s32 bus, s32 effect);
void gcaxSndAxCallback(void);
void gcaxSndSetSurroundMode(s32 surround);
void gcaxSndSetMonoMix(s32 mono);
void gcaxSndUpdateFrame(void);
void gcaxSndShutdown(void);
s32 gcaxSndStartup(void *buffer, s32 maxVoices, u32 size, u32 aramSize);
void gcaxSndInitVoicesAndEffects(void);
void gcaxSndInitWork(void *buffer, u32 size);

/* API entry points (Game/fn_8043EBFC.c; names inferred, fn_8043EF48 kept as placeholder because
 * its body only returns 0). The checked entry points take opaque player and load request handles.
 *
 * fn_8043EF48, gcaxSndEnableAuxAReverb, gcaxSndUpdateLockedEx and gcaxSndInit do not read the
 * parameters named arg and fn_8043EF48 does not read its handle either; the parameters are known
 * from Game/AudioGCN.cpp, which passes them (their types are inferred from the values it passes).
 *
 * Game/AudioGCN.cpp's calls sign-extend the s8 and s16 values they pass. The compiler does that
 * for a conversion to another type and not for a value passed as its own type, so either the
 * parameter or the argument has another type. gcaxSndFadePitch's steps has 16 bits in the RC1
 * prototype (disc ID GUPP8P, 0x8043C300) and is extended there as well, so that argument is an
 * int. The plain char parameters are inferred from the same rule. */
s32 gcaxSndQuit(void);
s32 gcaxSndResumePlayer(void *handle);
s32 gcaxSndPausePlayer(void *handle);
s32 gcaxSndFadeVolume(void *handle, char volume, s32 time);
s32 gcaxSndFadePitch(void *handle, s16 steps, s32 time);
s32 fn_8043EF48(void *handle, char arg1, s32 arg2);
s32 gcaxSndStopSequence(void *handle);
s32 gcaxSndStartSequence(void *handle, char bank, char song, char priority);
s32 gcaxSndResetAllChannels(void);
s32 gcaxSndResetPlayerChannels(void *handle);
s32 gcaxSndDisableAuxAEffect(void);
s32 gcaxSndEnableAuxAReverb(s32 arg0, s32 arg1);
s32 gcaxSndUpdateLockedEx(s32 arg0);
s32 gcaxSndUpdateLocked(void);
s32 gcaxSndSendMidiMessage(void *handle, GcaxMidiMessage *msg, char priority);
s32 gcaxSndBuildMidiMessage(void *handle, GcaxMidiMessage *msg, u8 status, ...);
s32 gcaxSndCloseAllPlayers(void);
s32 gcaxSndClosePlayer(void *handle);
s32 gcaxSndOpenPlayer(void **out);
s32 gcaxSndLoadBankList(void *handle);
s32 gcaxSndCloseLoad(void *handle);
s32 gcaxSndSetLoadData(void *handle, u8 *file, u32 arg2, GcaxCallback callback, void *arg);
s32 gcaxSndOpenLoad(void **out);
s32 gcaxSndSetMixMode(s32 mode);
s32 gcaxSndInit(void *buffer, s32 arg1, s32 arg2);

/* sequence playback (Game/fn_8043FB58.c; names inferred) */
void gcaxSndSeqResume(GcaxPlayer *player);
void gcaxSndSeqPause(GcaxPlayer *player);
s32 gcaxSndSeqStop(GcaxPlayer *player);
s32 gcaxSndSeqStart(GcaxPlayer *player, s32 bank, s32 song, s32 priority);
void gcaxSndSeqUpdate(GcaxPlayer *player);

/* gcaxSndLock and gcaxSndUnlock hold off the frame update while the caller changes shared state.
 * Their names are inferred. The RC1 prototype (disc ID GUPP8P), which keeps nearly all other
 * helpers as functions, has this code in the callers (e.g. in the frame update at 0x8043B7F8), so
 * they were macros or explicitly inline functions. */
static inline void gcaxSndLock(void) {
    BOOL enabled = OSDisableInterrupts();

    g_gcaxSndWork->lock++;
    OSRestoreInterrupts(enabled);
}

static inline void gcaxSndUnlock(void) {
    BOOL enabled = OSDisableInterrupts();

    g_gcaxSndWork->lock--;
    OSRestoreInterrupts(enabled);
}

#ifdef __cplusplus
}
#endif

#endif
