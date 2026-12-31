/* Voices of Sega's GameCube AX sound library: AX voice setup from bank regions, envelopes, pitch
 * and mix, and voice allocation. The original file name is unknown. Definitions are in reverse
 * address order (deferred inlining).
 *
 * gcaxSndFindFreeVoice, gcaxSndFreeVoice, gcaxSndGetPitch and gcaxSndGetBendRatio have no copy in
 * retail. They are functions of their own in the RC1 prototype (disc ID GUPP8P), at 0x8043A790,
 * 0x8043A714, 0x8043A4F0 and 0x8043A11C; their names are inferred. */
#include "Game/Sound/gcaxSnd.h"
#include <dolphin/mix.h>
#include <math.h>
#include <string.h>

/* Maps combined linear level (0 to 255) to attenuation in 0.375 dB steps plus 3 (255 to 3; about
 * 18 dB for each halving). */
static u8 s_levelToAttenuation[256] = {
    255, 255, 255, 255, 255, 255, 255, 251, 247, 243, 239, 235, 231, 227, 223, 219, 215, 209, 203,
    197, 193, 187, 183, 179, 177, 173, 169, 165, 163, 159, 157, 153, 151, 149, 147, 145, 143, 141,
    139, 137, 135, 133, 131, 129, 127, 125, 123, 122, 121, 119, 117, 116, 115, 113, 111, 110, 109,
    108, 107, 105, 103, 102, 101, 100, 99,  98,  97,  96,  95,  94,  93,  92,  91,  90,  89,  88,
    87,  86,  85,  84,  83,  82,  81,  80,  79,  78,  77,  77,  76,  76,  75,  74,  73,  72,  71,
    71,  70,  70,  69,  68,  67,  66,  65,  65,  64,  64,  63,  62,  61,  61,  60,  60,  59,  59,
    58,  58,  57,  56,  55,  55,  54,  54,  53,  53,  52,  52,  51,  51,  50,  50,  49,  49,  48,
    48,  47,  47,  46,  46,  45,  45,  44,  44,  43,  43,  42,  42,  41,  41,  40,  40,  39,  39,
    38,  38,  37,  37,  36,  36,  35,  35,  35,  34,  34,  34,  33,  33,  32,  32,  31,  31,  30,
    30,  29,  29,  29,  28,  28,  28,  27,  27,  27,  26,  26,  26,  25,  25,  24,  24,  23,  23,
    23,  22,  22,  22,  21,  21,  21,  20,  20,  20,  19,  19,  19,  18,  18,  18,  17,  17,  17,
    16,  16,  16,  15,  15,  15,  14,  14,  14,  13,  13,  13,  13,  12,  12,  12,  12,  11,  11,
    11,  10,  10,  10,  9,   9,   9,   8,   8,   8,   7,   7,   7,   7,   6,   6,   6,   6,   5,
    5,   5,   5,   4,   4,   4,   4,   3,   3,
};

/* Maps 5-bit signed-magnitude region pan (0..15 right, 16..31 left) to MIDI pan (0..127). */
static u8 s_regionPanToMidi[32] = {
    64, 84, 92, 100, 106, 110, 114, 117, 119, 121, 122, 123, 124, 125, 126, 127,
    64, 43, 35, 27,  21,  17,  13,  10,  8,   6,   5,   4,   3,   2,   1,   0,
};

/* Maps MIDI pan (0..127) to a 5-bit s_panGainTable index (31..17 left, 0 centre, 1..15 right). */
static u8 s_midiPanToIndex[128] = {
    31, 30, 29, 28, 27, 26, 25, 25, 24, 24, 23, 23, 22, 22, 22, 22, 21, 21, 21, 21, 20, 20,
    20, 20, 19, 19, 19, 19, 19, 19, 19, 19, 18, 18, 18, 18, 18, 18, 18, 18, 17, 17, 17, 17,
    17, 17, 17, 17, 0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,  1,  1,  1,  1,  1,  1,  1,
    2,  2,  2,  2,  2,  2,  2,  2,  3,  3,  3,  3,  3,  3,  3,  3,  4,  4,  4,  4,  5,  5,
    5,  5,  6,  6,  6,  6,  7,  7,  8,  8,  9,  9,  10, 11, 12, 13, 14, 15,
};

/* Maps a 0..63 level (direct/aux << 2) to a 0..15 index for 3 dB steps (0 = -96 dB). */
static u8 s_levelToDbIndex[64] = {
    0,  1,  1,  2,  2,  3,  3,  3,  4,  4,  4,  5,  5,  5,  6,  6,  6,  7,  7,  7,  8,  8,
    8,  8,  9,  9,  9,  9,  10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 12, 12, 12, 12, 12, 13,
    13, 13, 13, 13, 13, 14, 14, 14, 14, 14, 14, 14, 15, 15, 15, 15, 15, 15, 15, 15,
};

/* Linear pan gains by 5-bit pan index: 0..14 attenuate in ~3 dB steps, 15 is 0, 16..31 are 1. */
static f32 s_panGainTable[32] = {
    1.0f,    0.708008f,  0.5f,     0.354004f,   0.25f,     0.177002f,    0.125f,     0.088501f,
    0.0625f, 0.0442505f, 0.03125f, 0.02212525f, 0.015625f, 0.011062625f, 0.0078125f, 0.0f,
    1.0f,    1.0f,       1.0f,     1.0f,        1.0f,      1.0f,         1.0f,       1.0f,
    1.0f,    1.0f,       1.0f,     1.0f,        1.0f,      1.0f,         1.0f,       1.0f,
};

/* Envelope attack times in milliseconds (1e8f hold to 0.0f). */
static f32 s_attackTimeTable[64] = {
    1.0e+08f, 1.0e+08f, 8100.0f, 6900.0f, 6000.0f, 4800.0f, 4000.0f, 3400.0f, 3000.0f, 2400.0f,
    2000.0f,  1700.0f,  1500.0f, 1200.0f, 1000.0f, 860.0f,  760.0f,  600.0f,  500.0f,  430.0f,
    380.0f,   300.0f,   250.0f,  220.0f,  190.0f,  150.0f,  130.0f,  110.0f,  95.0f,   76.0f,
    63.0f,    55.0f,    47.0f,   38.0f,   31.0f,   27.0f,   24.0f,   19.0f,   15.0f,   13.0f,
    12.0f,    9.4f,     7.9f,    6.8f,    6.0f,    4.7f,    3.8f,    3.4f,    3.0f,    2.4f,
    2.0f,     1.8f,     1.6f,    1.3f,    1.1f,    0.93f,   0.85f,   0.65f,   0.53f,   0.44f,
    0.4f,     0.35f,    0.0f,    0.0f,
};

/* Envelope decay, sustain-decay and release times in milliseconds (1e8f hold to 0.0f). */
static f32 s_decayTimeTable[64] = {
    1.0e+08f, 1.0e+08f, 118200.0f, 101300.0f, 88600.0f, 70900.0f, 59100.0f, 50700.0f,
    44300.0f, 35500.0f, 29600.0f,  25300.0f,  22200.0f, 17700.0f, 14800.0f, 12700.0f,
    11100.0f, 8900.0f,  7400.0f,   6300.0f,   5500.0f,  4400.0f,  3700.0f,  2800.0f,
    2200.0f,  1800.0f,  1600.0f,   1400.0f,   1100.0f,  920.0f,   790.0f,   690.0f,
    550.0f,   460.0f,   390.0f,    340.0f,    270.0f,   230.0f,   200.0f,   170.0f,
    140.0f,   110.0f,   98.0f,     85.0f,     68.0f,    57.0f,    49.0f,    43.0f,
    34.0f,    28.0f,    25.0f,     22.0f,     18.0f,    14.0f,    12.0f,    11.0f,
    8.5f,     7.1f,     6.1f,      5.4f,      4.3f,     3.6f,     3.1f,     0.0f,
};

/* Equal-power surround pan gains: sin(i * pi / (2 * 127)) for i = 0..127. */
static f32 s_surroundPanTable[128] = {
    0.0f,      0.012368f, 0.024734f, 0.037097f, 0.049454f, 0.061803f, 0.074143f, 0.086471f,
    0.098786f, 0.111087f, 0.12337f,  0.135634f, 0.147877f, 0.160098f, 0.172295f, 0.184465f,
    0.196606f, 0.208718f, 0.220798f, 0.232844f, 0.244854f, 0.256827f, 0.268761f, 0.280654f,
    0.292503f, 0.304308f, 0.316066f, 0.327776f, 0.339436f, 0.351044f, 0.362598f, 0.374097f,
    0.385538f, 0.396921f, 0.408243f, 0.419502f, 0.430697f, 0.441826f, 0.452888f, 0.463881f,
    0.474802f, 0.485651f, 0.496425f, 0.507124f, 0.517745f, 0.528287f, 0.538748f, 0.549126f,
    0.559421f, 0.56963f,  0.579752f, 0.589785f, 0.599728f, 0.609579f, 0.619337f, 0.629f,
    0.638567f, 0.648036f, 0.657406f, 0.666676f, 0.675843f, 0.684908f, 0.693867f, 0.70272f,
    0.711466f, 0.720103f, 0.72863f,  0.737045f, 0.745348f, 0.753536f, 0.76161f,  0.769566f,
    0.777405f, 0.785125f, 0.792725f, 0.800204f, 0.807561f, 0.814793f, 0.821901f, 0.828884f,
    0.835739f, 0.842467f, 0.849066f, 0.855535f, 0.861873f, 0.868079f, 0.874153f, 0.880093f,
    0.885898f, 0.891567f, 0.897101f, 0.902497f, 0.907754f, 0.912873f, 0.917853f, 0.922692f,
    0.92739f,  0.931946f, 0.936359f, 0.940629f, 0.944755f, 0.948737f, 0.952574f, 0.956265f,
    0.959809f, 0.963207f, 0.966457f, 0.96956f,  0.972514f, 0.97532f,  0.977976f, 0.980482f,
    0.982839f, 0.985045f, 0.987101f, 0.989006f, 0.990759f, 0.992361f, 0.993811f, 0.995109f,
    0.996254f, 0.997248f, 0.998088f, 0.998776f, 0.999312f, 0.999694f, 0.999924f, 1.0f,
};

/* AX drop callback: stops the dropped voice and tries to acquire a replacement AX voice. */
void gcaxSndVoiceDropCallback(void *vpb) {
    GcaxVoice *voice = (GcaxVoice *)((AXVPB *)vpb)->userContext;

    AXSetVoiceState(vpb, AX_PB_STATE_STOP);
    MIXReleaseChannel(vpb);
    voice->flags |= GCAX_VOICE_DROPPED;
    g_gcaxSndWork->acquiredVoices--;
    voice->vpb = AXAcquireVoice(27, gcaxSndVoiceDropCallback, (u32)voice);
    if (voice->vpb != NULL) {
        voice->flags &= ~GCAX_VOICE_DROPPED;
        AXSetVoiceState(voice->vpb, AX_PB_STATE_STOP);
        g_gcaxSndWork->acquiredVoices++;
    } else {
        OSReport("AX SDLIB: AXAcquireVoice() failed in drop callback\n");
    }
}

/* Clears the voices and acquires up to maxVoices (at most 64) AX voices for them. */
void gcaxSndInitVoices(void) {
    int count;
    int i;

    AXSetMode(AX_MODE_STEREO);
    memset(g_gcaxSndWork->voices, 0, sizeof(g_gcaxSndWork->voices));
    for (i = 0; i < GCAX_VOICES; i++) {
        g_gcaxSndWork->voices[i].index = i;
    }
    count = g_gcaxSndWork->maxVoices;
    if (count > GCAX_VOICES) {
        count = GCAX_VOICES;
    }
    for (i = 0; i < count; i++) {
        g_gcaxSndWork->voices[i].vpb =
            AXAcquireVoice(27, gcaxSndVoiceDropCallback, (u32)&g_gcaxSndWork->voices[i]);
        if (g_gcaxSndWork->voices[i].vpb == NULL) {
            break;
        }
        g_gcaxSndWork->acquiredVoices++;
    }
}

/* Takes the next usable voice round-robin: a dropped voice that gets its AX voice back, or an idle
 * voice that still has one. NULL if there is none. The parameter is not used. */
static GcaxVoice *gcaxSndFindFreeVoice(s32 arg0) {
    int i;
    GcaxVoice *voice;
    AXVPB *vpb;

    for (i = 0; i < GCAX_VOICES; i++) {
        g_gcaxSndWork->voiceCursor++;
        g_gcaxSndWork->voiceCursor %= GCAX_VOICES;
        voice = &g_gcaxSndWork->voices[g_gcaxSndWork->voiceCursor];
        if ((voice->flags & GCAX_VOICE_USED) && (voice->flags & GCAX_VOICE_DROPPED)) {
            vpb = AXAcquireVoice(27, gcaxSndVoiceDropCallback, (u32)voice);
            if (vpb != NULL) {
                g_gcaxSndWork->acquiredVoices++;
                voice->vpb = vpb;
                voice->flags &= ~GCAX_VOICE_DROPPED;
                return voice;
            }
        }
        if (!(voice->flags & GCAX_VOICE_USED) && voice->vpb != NULL) {
            return voice;
        }
    }
    return NULL;
}

/* Stops a voice's AX voice and marks the voice free. */
static void gcaxSndFreeVoice(GcaxVoice *voice) {
    voice->field_0x104 = 0;
    if (voice->vpb != NULL) {
        AXSetVoiceState(voice->vpb, AX_PB_STATE_STOP);
        MIXReleaseChannel(voice->vpb);
    }
    voice->flags &= ~GCAX_VOICE_USED;
    voice->flags &= ~GCAX_VOICE_STOPPED;
    voice->flags &= ~GCAX_VOICE_STARTED;
    voice->field_0x8 = 0;
}

/* Allocates the next free voice for note; NULL when none is free. */
GcaxVoice *gcaxSndAllocVoice(GcaxNote *note, s32 arg1, s32 arg2) {
    GcaxVoice *voice = gcaxSndFindFreeVoice(arg1);

    if (voice != NULL) {
        voice->volume = 1.0f;
        voice->note = note;
        voice->field_0x8 = arg1;
        voice->field_0xC = arg2;
        voice->flags |= GCAX_VOICE_USED;
        voice->flags &= ~GCAX_VOICE_STOPPED;
        voice->flags &= ~GCAX_VOICE_STARTED;
        voice->field_0x104 = 0;
    }
    return voice;
}

/* The number of voices with any flag set. */
int gcaxSndGetUsedVoiceCount(void) {
    int count = 0;
    int i;

    if (g_gcaxSndWork != NULL) {
        for (i = 0; i < GCAX_VOICES; i++) {
            if (g_gcaxSndWork->voices[i].flags != 0) {
                count++;
            }
        }
    }
    return count;
}

/* Splits a sample rate into an octave (4 bits, two's complement; octave 0 starts at 44100 Hz) and
 * the rest above that octave's lowest rate in 1/1024 of it (10 bits); returns both as one word, the
 * layout of the Dreamcast AICA's pitch register. */
static s32 gcaxSndGetPitch(s32 rate, s32 *octave, s32 *fraction) {
    f64 exponent;
    f64 log10Of2;
    f64 base;
    s32 value;

    log10Of2 = log10(2.0);
    exponent = log10(rate / 172.265625) / log10Of2;
    value = exponent;
    *octave = (value - 8) & 0xF;
    base = 172.265625 / pow(2.0, -value);
    value = 1024.0 * (rate - base) / base;
    *fraction = value;
    value = (*octave << 11) | *fraction;
    return value;
}

/* The sample-rate ratio that plays a region with rootKey and fineTune (1/128 semitones) at key. */
f32 gcaxSndCalcNotePitchRatio(s32 rootKey, s32 fineTune, s32 key) {
    f64 ratio = 90316.8;

    if (fineTune < 0) {
        rootKey++;
        fineTune += 128;
    }
    rootKey -= key;
    if (rootKey >= 0) {
        while (rootKey >= 12) {
            ratio *= 0.5;
            rootKey -= 12;
        }
        while (rootKey > 0) {
            ratio /= 1.0594630943592953;
            rootKey--;
        }
    } else {
        rootKey = -rootKey;
        while (rootKey >= 12) {
            ratio *= 2.0;
            rootKey -= 12;
        }
        while (rootKey > 0) {
            ratio *= 1.0594630943592953;
            rootKey--;
        }
    }
    while (fineTune > 16) {
        ratio *= 1.007246412223704;
        fineTune -= 16;
    }
    while (fineTune > 0) {
        ratio *= 1.0004513695322617;
        fineTune--;
    }
    return ratio;
}

/* 2 to the power of steps/3072 (steps of 1/256 semitone). The remainder below a semitone is
 * applied in pairs: an odd positive remainder overshoots to -1, which the separate negative pass
 * undoes with one division, so an odd count rounds down to the next lower even step. */
f32 gcaxSndCalcPitchScale(s32 steps) {
    f64 ratio = 1.0;

    if (steps > 0) {
        while (steps >= 256) {
            ratio *= 1.0594630943592953;
            steps -= 256;
        }
        while (steps > 0) {
            ratio *= 1.0004513695322617;
            steps -= 2;
        }
    }
    if (steps < 0) {
        while (steps <= -256) {
            ratio /= 1.0594630943592953;
            steps += 256;
        }
        while (steps < 0) {
            ratio /= 1.0004513695322617;
            steps += 2;
        }
    }
    return ratio;
}

/* Applies a pitch bend in 1/8191 semitones to a sample-rate ratio; returns the ratio as AX's 16.16
 * source ratio: below 0x200 becomes 0x200 and above 0x40000 becomes 0x3FFFF (0x40000 itself is
 * kept). gcaxSndGetBendRatio divides by 8192 where this function divides by 8191 and 8190; the
 * divisors are the original's. */
u32 gcaxSndApplyPitchBend(s32 bendUnits, f32 base) {
    f32 ratio = 1.0f;
    int semitones;
    int fine;
    int down = 0;
    u32 result;

    if (bendUnits < 0) {
        down = 1;
        bendUnits = -bendUnits;
    }
    semitones = bendUnits / 8191;
    fine = bendUnits % 8191;
    fine <<= 7;
    fine /= 8190;
    while (semitones >= 12) {
        ratio *= 2.0;
        semitones -= 12;
    }
    while (semitones > 0) {
        ratio *= 1.0594630943592953;
        semitones--;
    }
    while (fine > 16) {
        ratio *= 1.007246412223704;
        fine -= 16;
    }
    while (fine > 0) {
        ratio *= 1.0004513695322617;
        fine--;
    }
    if (down) {
        ratio = base / ratio;
    } else {
        ratio = base * ratio;
    }
    result = ratio;
    if (result < 0x200) {
        result = 0x200;
    }
    if (result > 0x40000) {
        result = 0x3FFFF;
    }
    return result;
}

/* The ratio of a pitch bend in 1/8192 semitones. */
static f32 gcaxSndGetBendRatio(s32 bendUnits) {
    f32 ratio = 1.0f;
    int semitones;
    int fine;
    int down = 0;

    if (bendUnits < 0) {
        down = 1;
        bendUnits = -bendUnits;
    }
    semitones = bendUnits / 8192;
    fine = bendUnits % 8192;
    fine <<= 7;
    fine /= 8192;
    while (semitones >= 12) {
        ratio *= 2.0;
        semitones -= 12;
    }
    while (semitones > 0) {
        ratio *= 1.0594630943592953;
        semitones--;
    }
    while (fine > 16) {
        ratio *= 1.007246412223704;
        fine -= 16;
    }
    while (fine > 0) {
        ratio *= 1.0004513695322617;
        fine--;
    }
    if (down) {
        ratio = 1.0f / ratio;
    }
    return ratio;
}

/* Starts voice on region of a layer for key and velocity: sets its level, pan, pitch and
 * envelope from the region, programs its AX voice for the sample's format, and starts it. The
 * arguments are kept so that gcaxSndRestartVoice can restart the voice. */
void gcaxSndStartRegionVoice(s32 bank, GcaxVoice *voice, GcaxLayer *layer, GcaxBankHeader *header,
                             GcaxRegion *region, s32 key, u8 *velocityCurves, s32 velocity) {
    GcaxPlayer *player;
    GcaxSample *sample;
    int channel;
    s32 bendUnits;
    u32 ratio;
    s32 octave;
    s32 fraction;
    s32 index;
    u32 loop;
    u32 end;
    u32 current;

    voice->startBank = bank;
    voice->startLayer = layer;
    voice->startBankData = header;
    voice->startRegion = region;
    voice->startKey = key;
    voice->startVelocityCurves = velocityCurves;
    voice->startVelocity = velocity;
    player = voice->note->owner;
    channel = voice->note->channel;
    sample = (GcaxSample *)((u8 *)header + GCAX_OFFSET(header->samples));
    sample += region->sample;
    velocityCurves += region->velocityCurve * 128;

    /* velocity */
    if (velocity < region->velocityMin) {
        velocity = region->velocityMin;
    }
    if (velocity > region->velocityMax) {
        velocity = region->velocityMax;
    }
    if (velocity < 0) {
        velocity = 0;
    }
    if (velocity > 127) {
        velocity = 127;
    }
    velocity = velocityCurves[velocity];
    if (velocity < 0) {
        velocity = 0;
    }
    if (velocity > 127) {
        velocity = 127;
    }
    voice->velocity = velocity;
    voice->directLevel = region->directLevel;
    voice->pan = s_regionPanToMidi[region->pan & 0x1F];
    voice->attenuation = region->attenuation;
    voice->volume = 1.0f;

    /* pitch */
    voice->pitchRatio = gcaxSndCalcNotePitchRatio(region->rootKey, region->fineTune, key);
    voice->bendRangeUp = layer->bendRangeUp;
    voice->bendRangeDown = layer->bendRangeDown;
    bendUnits = player->channels[channel].pitchBendOffset;
    if (bendUnits >= 0) {
        bendUnits *= voice->bendRangeUp;
    } else {
        bendUnits *= voice->bendRangeDown;
    }
    ratio = gcaxSndApplyPitchBend(bendUnits, voice->pitchRatio);
    voice->auxBus = region->auxBus;
    voice->auxLevel = region->auxLevel;
    voice->src.ratioHi = ratio >> 16;
    voice->src.ratioLo = ratio;
    voice->src.currentAddressFrac = 0;
    voice->src.last_samples[0] = 0;
    voice->src.last_samples[1] = 0;
    voice->src.last_samples[2] = 0;
    voice->src.last_samples[3] = 0;

    /* envelope times scale with the playback rate's octave */
    gcaxSndGetPitch((s32)(32000.0f * ((f32)ratio / 65536.0f) + 0.5f), &octave, &fraction);
    if (octave > 8) { /* original behavior: 8, which stands for -8, stays positive */
        octave = -(16 - octave);
    }
    if (fraction & 0x200) {
        fraction = 1;
    } else {
        fraction = 0;
    }
    index = region->envScale + octave + fraction + region->attack * 2;
    if (index < 0) {
        index = 0;
    }
    if (index > 63) {
        index = 63;
    }
    voice->attackTime = s_attackTimeTable[index];
    index = region->envScale + octave + fraction + region->decay * 2;
    if (index < 0) {
        index = 0;
    }
    if (index > 63) {
        index = 63;
    }
    voice->decayTime = s_decayTimeTable[index];
    index = region->envScale + octave + fraction + region->sustainDecay * 2;
    if (index < 0) {
        index = 0;
    }
    if (index > 63) {
        index = 63;
    }
    voice->sustainDecayTime = s_decayTimeTable[index];
    index = region->envScale + octave + fraction + region->release * 2;
    if (index < 0) {
        index = 0;
    }
    if (index > 63) {
        index = 63;
    }
    voice->releaseTime = s_decayTimeTable[index];
    if (voice->attackTime < 5.0f) {
        voice->attackRate = 1.0f;
    } else {
        voice->attackRate = 5.0f / voice->attackTime;
    }
    voice->envState = GCAX_ENV_ATTACK;
    if (voice->attackRate >= 1.0f) {
        voice->attackRate = 1.0f;
        voice->envLevel = 1.0f;
        voice->envGain = 0.0f;
        voice->envState = GCAX_ENV_DECAY;
    } else {
        voice->envLevel = 0.0f;
        voice->envGain = -96.0f;
    }
    voice->decayRate = 5.0f / voice->decayTime;
    voice->sustainDecayRate = 5.0f / voice->sustainDecayTime;
    voice->releaseRate = 5.0f / voice->releaseTime;
    if (region->sustain == 0) {
        voice->sustainLevel = 0.0f;
    } else {
        voice->sustainLevel = gcaxSndDbToGain(1.5f * -(f32)(31 - region->sustain));
    }
    voice->time = 0.0f;
    MIXInitChannel(voice->vpb, 0, 0, -60, -60, 64, 0, 0);

    switch (sample->format) {
    case AX_PB_FORMAT_ADPCM: /* addresses in nibbles */
        loop = sample->loopStart + sample->offset * 2 + g_gcaxSndWork->aramBank[bank].addr * 2;
        end = sample->end + sample->offset * 2 + g_gcaxSndWork->aramBank[bank].addr * 2;
        current = sample->current + sample->offset * 2 + g_gcaxSndWork->aramBank[bank].addr * 2;
        voice->addr.loopFlag = sample->loopFlag;
        voice->addr.format = AX_PB_FORMAT_ADPCM;
        voice->addr.loopAddressHi = loop >> 16;
        voice->addr.loopAddressLo = loop;
        voice->addr.endAddressHi = end >> 16;
        voice->addr.endAddressLo = end;
        voice->addr.currentAddressHi = current >> 16;
        voice->addr.currentAddressLo = current;
        memcpy(voice->adpcm.a, sample->coef, sizeof(sample->coef));
        voice->adpcm.gain = sample->gain;
        voice->adpcm.pred_scale = sample->predScale;
        voice->adpcm.yn1 = sample->yn1;
        voice->adpcm.yn2 = sample->yn2;
        voice->adpcmLoop.loop_pred_scale = sample->loopPredScale;
        voice->adpcmLoop.loop_yn1 = sample->loopYn1;
        voice->adpcmLoop.loop_yn2 = sample->loopYn2;
        AXSetVoiceAddr(voice->vpb, &voice->addr);
        AXSetVoiceSrcType(voice->vpb, AX_SRC_TYPE_LINEAR);
        AXSetVoiceSrc(voice->vpb, &voice->src);
        AXSetVoiceAdpcm(voice->vpb, &voice->adpcm);
        AXSetVoiceAdpcmLoop(voice->vpb, &voice->adpcmLoop);
        gcaxSndUpdateVoiceMix(voice, player);
        if (sample->numSamples >= 3) {
            AXSetVoiceState(voice->vpb, AX_PB_STATE_RUN);
        }
        voice->flags |= GCAX_VOICE_STARTED;
        break;
    case AX_PB_FORMAT_PCM16: /* addresses in 16-bit samples */
        loop = sample->loopStart * 2 + sample->offset + g_gcaxSndWork->aramBank[bank].addr;
        end = sample->end * 2 + sample->offset + g_gcaxSndWork->aramBank[bank].addr;
        current = sample->current * 2 + sample->offset + g_gcaxSndWork->aramBank[bank].addr;
        if (sample->loopFlag == 0) {
            loop = g_gcaxSndWork->silenceAddr;
        }
        loop >>= 1;
        end >>= 1;
        current >>= 1;
        voice->addr.loopFlag = sample->loopFlag;
        voice->addr.format = AX_PB_FORMAT_PCM16;
        voice->addr.loopAddressHi = loop >> 16;
        voice->addr.loopAddressLo = loop;
        voice->addr.endAddressHi = end >> 16;
        voice->addr.endAddressLo = end;
        voice->addr.currentAddressHi = current >> 16;
        voice->addr.currentAddressLo = current;
        AXSetVoiceAddr(voice->vpb, &voice->addr);
        AXSetVoiceSrcType(voice->vpb, AX_SRC_TYPE_LINEAR);
        AXSetVoiceSrc(voice->vpb, &voice->src);
        gcaxSndUpdateVoiceMix(voice, player);
        AXSetVoiceState(voice->vpb, AX_PB_STATE_RUN);
        voice->flags |= GCAX_VOICE_STARTED;
        break;
    case AX_PB_FORMAT_PCM8: /* addresses in bytes */
        loop = sample->loopStart + sample->offset + g_gcaxSndWork->aramBank[bank].addr;
        end = sample->end + sample->offset + g_gcaxSndWork->aramBank[bank].addr;
        current = sample->current + sample->offset + g_gcaxSndWork->aramBank[bank].addr;
        if (sample->loopFlag == 0) {
            loop = g_gcaxSndWork->silenceAddr;
        }
        voice->addr.loopFlag = sample->loopFlag;
        voice->addr.format = AX_PB_FORMAT_PCM8;
        voice->addr.loopAddressHi = loop >> 16;
        voice->addr.loopAddressLo = loop;
        voice->addr.endAddressHi = end >> 16;
        voice->addr.endAddressLo = end;
        voice->addr.currentAddressHi = current >> 16;
        voice->addr.currentAddressLo = current;
        AXSetVoiceAddr(voice->vpb, &voice->addr);
        AXSetVoiceSrcType(voice->vpb, AX_SRC_TYPE_LINEAR);
        AXSetVoiceSrc(voice->vpb, &voice->src);
        gcaxSndUpdateVoiceMix(voice, player);
        AXSetVoiceState(voice->vpb, AX_PB_STATE_RUN);
        voice->flags |= GCAX_VOICE_STARTED;
        break;
    }
}

/* The number of regions of program in bank whose key range holds key (voices a note needs). */
int gcaxSndCountProgramRegions(s32 bank, s32 program, s32 key) {
    int count = 0;
    GcaxBankHeader *header;
    u32 *programs;
    GcaxLayer *layers;
    GcaxRegion *regions;
    u8 *base;
    int numLayers;
    int i;
    int numRegions;
    int j;

    base = (u8 *)g_gcaxSndWork->bankData[bank].addr;
    if (base != NULL) {
        header = (GcaxBankHeader *)base;
        if (GCAX_COUNT(header->programs) > program) {
            programs = (u32 *)(base + GCAX_OFFSET(header->programs));
            programs += program;
            numLayers = GCAX_COUNT(*programs);
            layers = (GcaxLayer *)(base + GCAX_OFFSET(*programs));

            for (i = 0; i < numLayers; i++) {
                numRegions = GCAX_COUNT(layers[i].regions);
                regions = (GcaxRegion *)(base + GCAX_OFFSET(layers[i].regions));

                for (j = 0; j < numRegions; j++) {
                    if (regions[j].keyMin <= key && key <= regions[j].keyMax) {
                        count++;
                    }
                }
            }
        }
    }
    return count;
}

/* Starts the note's voices, one per region of program in bank whose key range holds key. */
void gcaxSndStartNoteVoices(GcaxList *voices, s32 bank, s32 program, s32 key, s32 velocity) {
    GcaxNode *ref = NULL;
    GcaxBankHeader *header;
    u32 *programs;
    GcaxLayer *layers;
    GcaxRegion *regions;
    u8 *base;
    u8 *curves;
    int numLayers;
    int i;
    int numRegions;
    int j;

    base = (u8 *)g_gcaxSndWork->bankData[bank].addr;
    if (base != NULL) {
        header = (GcaxBankHeader *)base;
        if (GCAX_COUNT(header->programs) > program) {
            programs = (u32 *)(base + GCAX_OFFSET(header->programs));
            programs += program;
            numLayers = GCAX_COUNT(*programs);
            layers = (GcaxLayer *)(base + GCAX_OFFSET(*programs));
            curves = base + GCAX_OFFSET(header->velocityCurves);

            for (i = 0; i < numLayers; i++) {
                numRegions = GCAX_COUNT(layers[i].regions);
                regions = (GcaxRegion *)(base + GCAX_OFFSET(layers[i].regions));

                for (j = 0; j < numRegions; j++) {
                    if (regions[j].keyMin <= key && key <= regions[j].keyMax) {
                        ref = gcaxSndVoiceListNext(voices, ref);
                        if (ref != NULL && ref->data != NULL) {
                            gcaxSndStartRegionVoice(bank, ref->data, &layers[i], header,
                                                    &regions[j], key, curves, velocity);
                        }
                    }
                }
            }
        }
    }
}

/* Computes a voice's AX mix from its channel (volume, expression, pan, sends), its velocity and
 * envelope, and the library's mono/aux settings, and sends it to AX. */
void gcaxSndUpdateVoiceMix(GcaxVoice *voice, void *handle) {
    GcaxPlayer *player = handle;
    s32 level; /* a volume, an attenuation or the pan while it is worked out */
    s32 index;
    int channel;
    s32 noteLevel;
    s32 channelLevel;
    s32 playerLevel;
    f32 send; /* the gain of both sides of a mono mix, then the aux A send */
    f32 db;
    f32 right;
    f32 left;
    f32 sendScale;
    f32 gain;
    f32 aux;
    f32 mixR;
    f32 mixL;
    f32 sendR;
    f32 sendL;
    f32 panL;
    f32 panR;

    if (player->flags & GCAX_PLAYER_IN_USE) {
        channel = voice->note->channel;
        voice->mix.vL = 0;
        voice->mix.vR = 0;
        voice->mix.vAuxAL = 0;
        voice->mix.vAuxAR = 0;
        voice->mix.vAuxBL = 0;
        voice->mix.vAuxBR = 0;
        voice->mix.vAuxBS = 0;
        voice->mix.vS = 0;
        voice->mix.vAuxAS = 0;
        voice->mix.vDeltaL = 0;
        voice->mix.vDeltaR = 0;
        voice->mix.vDeltaAuxAL = 0;
        voice->mix.vDeltaAuxAR = 0;
        voice->mix.vDeltaAuxBL = 0;
        voice->mix.vDeltaAuxBR = 0;
        voice->mix.vDeltaAuxBS = 0;
        voice->mix.vDeltaS = 0;
        voice->mix.vDeltaAuxAS = 0;

        /* channel volume and expression, voice velocity and level, player volume: an attenuation
         * in 0.375 dB steps */
        level =
            (player->channels[channel].volume + 1) * (player->channels[channel].expression + 1) - 1;
        level /= 128;
        if (level < 0) {
            level = 0;
        }
        if (level > 127) {
            level = 127;
        }
        channelLevel = level;
        level = (channelLevel + 1) * voice->velocity;
        level *= 256 - voice->attenuation;
        level--;
        level >>= 14;
        level &= 0xFF;
        noteLevel = level;
        level = 255.0f * player->volume;
        playerLevel = level;
        level = playerLevel + noteLevel;
        if (level < 0) {
            level = 0;
        }
        if (level > 255) {
            level = 255;
        }
        level = s_levelToAttenuation[level] - 3;
        if (level > 255) {
            level = 255;
        }
        db = 0.0f;
        index = voice->directLevel << 2;
        if (index < 0) {
            index = 0;
        }
        if (index > 63) {
            index = 63;
        }
        index = s_levelToDbIndex[index];
        if (index == 0) {
            db += -96.0f;
        } else {
            db += -(15 - index) * 3;
        }
        db += g_gcaxSndWork->masterGainDb;
        if (level & 0x1) {
            db += -0.375f;
        }
        if (level & 0x2) {
            db += -0.75f;
        }
        if (level & 0x4) {
            db += -1.5f;
        }
        if (level & 0x8) {
            db += -3.0f;
        }
        if (level & 0x10) {
            db += -6.0f;
        }
        if (level & 0x20) {
            db += -12.0f;
        }
        if (level & 0x40) {
            db += -24.0f;
        }
        if (level & 0x80) {
            db += -48.0f;
        }
        db += voice->envGain;
        gain = gcaxSndDbToGain(db);

        /* pan */
        level = voice->pan + player->channels[channel].pan - 64;
        if (level < 0) {
            level = 0;
        }
        if (level > 127) {
            level = 127;
        }
        level = s_midiPanToIndex[level];
        left = s_panGainTable[level];
        right = s_panGainTable[level ^ 0x10];
        if (g_gcaxSndWork->monoMix) {
            send = 0.707f * (left + right);
            if (send > 1.0f) {
                send = 1.0f;
            }
            left = right = send;
        }
        voice->gainL = left;
        voice->gainR = right;
        left *= gain;
        right *= gain;
        player->channels[channel].gainL = left;
        player->channels[channel].gainR = right;

        if (g_gcaxSndWork->auxMix == 0) {
            voice->mix.vL = 32768.0f * (voice->volume * player->channels[channel].gainL);
            voice->mix.vR = 32768.0f * (voice->volume * player->channels[channel].gainR);
            voice->mix.vAuxBL = 0;
            voice->mix.vAuxBR = 0;
        } else {
            if (player->channels[channel].surroundPan < 0.0f) {
                mixL = voice->volume * player->channels[channel].gainL;
                mixR = voice->volume * player->channels[channel].gainR;
            } else {
                panL = s_surroundPanTable[127 - player->channels[channel].surroundPan];
                panR = s_surroundPanTable[player->channels[channel].surroundPan];
                mixL = panL * (voice->volume * gain);
                mixR = panR * (voice->volume * gain);
            }
            if (player->channels[channel].surroundRear <= 64) {
                voice->mix.vL = 32768.0f * mixL;
                voice->mix.vR = 32768.0f * mixR;
                voice->mix.vAuxBL = 0;
                voice->mix.vAuxBR = 0;
            } else {
                voice->mix.vL = 0;
                voice->mix.vR = 0;
                voice->mix.vAuxBL = 32768.0f * mixL;
                voice->mix.vAuxBR = 32768.0f * mixR;
            }
        }

        /* aux A send */
        sendScale = -2.0f;
        if (voice->auxBus == GCAX_AUX_BUS_A) {
            sendScale = 1.0f;
        }
        send = 0.0f;
        index = voice->auxLevel << 2;
        if (index < 0) {
            index = 0;
        }
        if (index > 63) {
            index = 63;
        }
        index = s_levelToDbIndex[index];
        if (index == 0) {
            send += -96.0f;
        } else {
            send += -(15 - index) * 3;
        }
        send = gcaxSndDbToGain(send);
        send = sendScale * send + player->auxSendOffset;
        if (send < 0.0f) {
            send = 0.0f;
        }
        if (send > 1.0f) {
            send = 1.0f;
        }
        /* the original stores the aux A send here and again in the auxMix == 0 branch below */
        voice->mix.vAuxAL = 32768.0f * (left * send);
        voice->mix.vAuxAR = 32768.0f * (right * send);
        if (g_gcaxSndWork->auxMix == 0) {
            voice->mix.vAuxAL = 32768.0f * (left * send);
            voice->mix.vAuxAR = 32768.0f * (right * send);
            voice->mix.vAuxAS = 0;
            voice->mix.vAuxBS = 0;
        } else {
            aux = player->channels[channel].surroundRear;
            sendL = (127.0f - aux) / 127.0f * (left * send);
            sendR = (127.0f - aux) / 127.0f * (right * send);
            voice->mix.vAuxAL = 32768.0f * sendL;
            voice->mix.vAuxAR = 32768.0f * sendR;
            /* the original writes vAuxAS twice; the second value is the one AX gets */
            voice->mix.vAuxAS = 32768.0f * sendL;
            voice->mix.vAuxAS = 32768.0f * sendR;
        }
        AXSetVoiceMix(voice->vpb, &voice->mix);
    }
}

/* Applies a pitch bend (in units of 1/8192 semitone per bend-range step) and a pitch scale to
 * a voice's sample rate. */
void gcaxSndUpdateVoicePitch(GcaxVoice *voice, s32 bend, f32 scale) {
    f32 ratio;

    if (bend >= 0) {
        bend *= voice->bendRangeUp;
    } else {
        bend *= voice->bendRangeDown;
    }
    ratio = gcaxSndGetBendRatio(bend);
    ratio *= voice->pitchRatio;
    ratio /= 65536.0f;
    ratio *= scale;
    AXSetVoiceSrcRatio(voice->vpb, ratio);
}

/* Appends a reference to voice to a note's voice list. */
GcaxNode *gcaxSndVoiceListAdd(GcaxList *voices, GcaxVoice *voice) {
    GcaxNode *ref = gcaxSndListAppend(sizeof(GcaxNode), voices, NULL);

    if (ref != NULL) {
        ref->data = voice;
    }
    return ref;
}

/* The next voice reference of a note's voice list (see gcaxSndListNext). */
GcaxNode *gcaxSndVoiceListNext(GcaxList *voices, GcaxNode *ref) {
    return gcaxSndListNext(voices, ref);
}

/* Destroys a voice reference: stops its AX voice and marks the voice free. */
void gcaxSndDestroyVoiceRef(GcaxNode *ref) {
    if (ref != NULL && ref->data != NULL) {
        gcaxSndFreeVoice(ref->data);
    }
}

/* Frees every voice reference of a note's voice list. */
void gcaxSndVoiceListClear(GcaxList *voices) {
    gcaxSndListClear(voices, gcaxSndDestroyVoiceRef);
}

/* Advances a voice's envelope by one 5 ms step: attack, decay to the sustain level, sustain,
 * and release (GCAX_ENV_SUSTAIN_START and GCAX_ENV_RELEASE_START are transitions). */
void gcaxSndUpdateVoiceEnvelope(GcaxVoice *voice) {
    if (voice->flags & GCAX_VOICE_STOPPED) {
        return;
    }
    switch (voice->envState) {
    case GCAX_ENV_ATTACK:
        voice->envLevel += voice->attackRate;
        voice->envGain = -(96.0f - 96.0f * voice->envLevel);
        if (voice->envLevel >= 1.0f) {
            voice->envLevel = 1.0f;
            voice->envGain = -(96.0f - 96.0f * voice->envLevel);
            voice->envState++;
        }
        break;
    case GCAX_ENV_DECAY:
        if (voice->envGain <= voice->sustainLevel) {
            voice->envState++;
        } else {
            voice->envLevel -= voice->decayRate;
            voice->envGain = -(96.0f - 96.0f * voice->envLevel);
            if (voice->envLevel <= 0.0f) {
                voice->envLevel = 0.0f;
                voice->envGain = -(96.0f - 96.0f * voice->envLevel);
            }
            if (!(voice->envGain <= voice->sustainLevel)) {
                break;
            }
            voice->envState++;
        }
        /* fallthrough */
    case GCAX_ENV_SUSTAIN_START:
        voice->envState++;
        /* fallthrough */
    case GCAX_ENV_SUSTAIN:
        voice->envLevel -= voice->sustainDecayRate;
        voice->envGain = -(96.0f - 96.0f * voice->envLevel);
        if (voice->envLevel <= 0.0f) {
            voice->envLevel = 0.0f;
            voice->envGain = -(96.0f - 96.0f * voice->envLevel);
        }
        break;
    case GCAX_ENV_RELEASE_START:
        voice->envState++;
        /* fallthrough */
    case GCAX_ENV_RELEASE:
        voice->envLevel -= voice->releaseRate;
        voice->envGain = -(96.0f - 96.0f * voice->envLevel);
        if (voice->envLevel <= 0.0f) {
            voice->envLevel = 0.0f;
            voice->envGain = -(96.0f - 96.0f * voice->envLevel);
        }
        break;
    }
    voice->time += 5.0f;
}

/* Stops a voice's AX voice (it can be restarted with gcaxSndRestartVoice). */
void gcaxSndStopVoice(GcaxVoice *voice) {
    if (voice != NULL && voice->vpb != NULL && (voice->flags & GCAX_VOICE_USED) &&
        !(voice->flags & GCAX_VOICE_DROPPED)) {
        voice->flags |= GCAX_VOICE_STOPPED;
        AXSetVoiceState(voice->vpb, AX_PB_STATE_STOP);
        MIXReleaseChannel(voice->vpb);
    }
}

/* Restarts a stopped voice with its saved start arguments, unless AX dropped it. */
void gcaxSndRestartVoice(GcaxVoice *voice) {
    if (voice != NULL && voice->vpb != NULL && (voice->flags & GCAX_VOICE_USED) &&
        (voice->flags & GCAX_VOICE_STOPPED)) {
        if (!(voice->flags & GCAX_VOICE_DROPPED)) {
            gcaxSndStartRegionVoice(voice->startBank, voice, voice->startLayer,
                                    voice->startBankData, voice->startRegion, voice->startKey,
                                    voice->startVelocityCurves, voice->startVelocity);
        }
        voice->flags &= ~GCAX_VOICE_STOPPED;
    }
}
