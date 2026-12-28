#ifndef GAME_KEYFRAMEMOTION_H
#define GAME_KEYFRAMEMOTION_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A track of a camera motion (placeholder name). fn_8000F9E8 selects the value a track drives
 * from the bits above the low byte of its first word and has fn_80011A34 or fn_8001188C read the
 * track at a time; the fields below are the ones those readers use. The resource byte-order pass
 * visits each track (USA (GUPE8P) 0x800112DC, 0x28-byte steps at 0x800115B8). */
struct UnkCameraTrack_8000F9E8 {
    /* 0x00 */ s32 field_0x0; /* bit 0x10: the keys hold angles */
    /* The range mode in bits 16 to 23 (0x10000 none, 0x20000 clamp, 0x40000 loop) and the
     * interpolation type in the low halfword (2 and 4 linear, 0x20 Hermite). */
    /* 0x04 */ u32 field_0x4;
    /* 0x08 */ u8 field_0x8[0x14 - 0x8];
    /* 0x14 */ float field_0x14; /* the start time */
    /* 0x18 */ float field_0x18; /* the end time */
    /* 0x1C */ u32 field_0x1C;   /* the number of keys */
    /* 0x20 */ u8 field_0x20[0x24 - 0x20];
    /* 0x24 */ const void *field_0x24; /* the keys; their layout depends on the bits above */
};
CHECK_SIZEOF(UnkCameraTrack_8000F9E8, 0x28);

/* A camera motion that ResourceManager::GetCameraMotion returns from the resources
 * (placeholder name; the original class is unknown). fn_80011B7C reads the flags at 0x0 and the
 * times at 0x4 and 0x8, and fn_8000F9E8 the tracks at 0xC and 0x10; only those are mapped. */
struct UnkCameraMotion_80012510 {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ float field_0x4; /* the start time (inferred) */
    /* 0x08 */ float field_0x8; /* the end time (inferred) */
    /* 0x0C */ s32 field_0xC;   /* the number of tracks */
    /* 0x10 */ const UnkCameraTrack_8000F9E8 *field_0x10;
};
/* Checks only the recovered view; the complete native extent remains unknown. */
CHECK_SIZEOF(UnkCameraMotion_80012510, 0x14);

extern "C" {
/* Advances time by speed and, when it reaches or passes an end (field_0x8 moving forward,
 * field_0x4 moving back), applies the range mode in bits 16 to 23 of the flags and returns 1;
 * otherwise returns 0 (behaviour from its body). The result is not always within the range: mode
 * 0x10000 and any unknown mode leave the time past the end, and mode 0x80000 reflects it once and
 * reverses speed, so a single reflection can leave the time outside the range when the overshoot
 * exceeds the range (with limits 0 and 10 and step 12, time 1 gives 7 but time 9 gives -1 and
 * speed -12). The loop mode 0x40000 needs field_0x8 above field_0x4 and a length large enough to
 * change the time, or it does not terminate. */
int fn_80011B7C(const UnkCameraMotion_80012510 *motion, float *time, float *speed);
/* Read the track at time into value (fn_80011A34 a float, fn_8001188C an integer) and return
 * nonzero when time lies within the track's range after its range mode is applied, except that the
 * integer reader returns 0 for type 4 when bit 0x10 of the track's first word is clear (behaviour
 * from their bodies). A nonzero result does not guarantee a write: an unsupported interpolation
 * type returns 1 without storing (USA (GUPE8P) 0x80011B3C to 0x80011B68; 0x800119A0 to 0x80011A20
 * in the integer reader). The track must point to valid key storage. */
int fn_80011A34(float *value, const UnkCameraTrack_8000F9E8 *track, float time);
int fn_8001188C(s32 *value, const UnkCameraTrack_8000F9E8 *track, float time);
}

#endif
