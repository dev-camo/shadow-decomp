/* Motion chunk byte-order conversion for the camera data file (placeholder file name after its
 * first function): converting motion track headers and keys from little-endian to big-endian.
 * Split from Game/fn_800101F8.cpp because its .data jump table (USA 0x8051C600) starts on an
 * 8-byte section boundary four bytes after fn_800106B4's jump table (0x8051C5B8, size 0x44).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include <dolphin/types.h>

/* A motion chunk of the camera data file and its tracks (placeholder names; layout from
 * fn_80011244). */
struct UnkCameraTrack_80011244 {
    /* 0x00 */ u32 type;    /* the low byte selects how the keys are converted */
    /* 0x04 */ u32 keyKind; /* the low half selects the key size */
    /* 0x08 */ u32 field_0x8[0x1C / 4 - 2];
    /* 0x1C */ s32 keyCount;
    /* 0x20 */ u32 field_0x20;
    /* 0x24 */ u32 *keys;
};

struct UnkCameraMotion_80011244 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u32 field_0x8;
    /* 0x0C */ s32 trackCount;
    /* 0x10 */ UnkCameraTrack_80011244 *tracks;
};

extern "C" {
void fn_8001102C(u32 *key);
void fn_800110B0(u32 *key);
void fn_800110F4(u32 *key);
void fn_80011178(u32 *key);
void fn_800111DC(u32 *key);
void fn_80011220(u32 *key);
void fn_80011244(struct UnkCameraMotion_80011244 *motion);
}

/* Reverses the byte order of the halfword at half. */
static inline void SwapHalf(void *half) {
    u8 *bytes = static_cast<u8 *>(half);
    u8 first = bytes[0];
    bytes[0] = bytes[1];
    bytes[1] = first;
}

/* Reverses the byte order of the word at word. */
static inline void SwapWord(void *word) {
    u8 *bytes = static_cast<u8 *>(word);
    u8 first = bytes[0];
    u8 third = bytes[2];
    bytes[0] = bytes[3];
    bytes[3] = first;
    bytes[2] = bytes[1];
    bytes[1] = third;
}

extern "C" void fn_80011244(UnkCameraMotion_80011244 *motion) {
    SwapWord(&motion->field_0x0);
    SwapWord(&motion->field_0x4);
    SwapWord(&motion->field_0x8);
    SwapWord(&motion->trackCount);
    UnkCameraTrack_80011244 *track = motion->tracks;
    for (int i = 0; i < motion->trackCount; i++, track++) {
        SwapWord(&track->type);
        SwapWord(&track->keyKind);
        SwapWord(&track->field_0x8[0]);
        SwapWord(&track->field_0x8[1]);
        SwapWord(&track->field_0x8[2]);
        SwapWord(&track->field_0x8[3]);
        SwapWord(&track->field_0x8[4]);
        SwapWord(&track->keyCount);
        SwapWord(&track->field_0x20);
        switch (track->type & 0xFF) {
        case 1:
            switch (track->keyKind & 0xFFFF) {
            case 2:
            case 4: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++) {
                    fn_800110B0(key);
                    key += 2;
                }
                break;
            }
            case 0x20: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++) {
                    fn_8001102C(key);
                    key += 4;
                }
                break;
            }
            }
            break;
        case 8:
            switch (track->keyKind & 0xFFFF) {
            case 2:
            case 4: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++) {
                    fn_800111DC(key);
                    key += 2;
                }
                break;
            }
            case 0x20: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++) {
                    fn_800110F4(key);
                    key += 4;
                }
                break;
            }
            }
            break;
        case 16:
        case 18:
            switch (track->keyKind & 0xFFFF) {
            case 2:
            case 4: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++) {
                    fn_80011220(key);
                    key += 1;
                }
                break;
            }
            case 0x20: {
                u32 *key = track->keys;
                for (int j = 0; j < track->keyCount; j++) {
                    fn_80011178(key);
                    key += 3;
                }
                break;
            }
            }
            break;
        }
    }
}

extern "C" void fn_80011220(u32 *key) {
    SwapHalf(&key[0]);
    SwapHalf(reinterpret_cast<u8 *>(&key[0]) + 2);
}

extern "C" void fn_800111DC(u32 *key) {
    SwapWord(&key[0]);
    SwapWord(&key[1]);
}

/* The keys of fn_80011178 and fn_80011220 start with two halfwords. */
extern "C" void fn_80011178(u32 *key) {
    SwapHalf(&key[0]);
    SwapHalf(reinterpret_cast<u8 *>(&key[0]) + 2);
    SwapWord(&key[1]);
    SwapWord(&key[2]);
}

extern "C" void fn_800110F4(u32 *key) {
    SwapWord(&key[0]);
    SwapWord(&key[1]);
    SwapWord(&key[2]);
    SwapWord(&key[3]);
}

extern "C" void fn_800110B0(u32 *key) {
    SwapWord(&key[0]);
    SwapWord(&key[1]);
}

/* Convert one key of a track: the words of keys of 1 to 4 words (behaviour from their bodies). */
extern "C" void fn_8001102C(u32 *key) {
    SwapWord(&key[0]);
    SwapWord(&key[1]);
    SwapWord(&key[2]);
    SwapWord(&key[3]);
}
