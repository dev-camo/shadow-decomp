#ifndef GAME_CSD_ANIMATION_H
#define GAME_CSD_ANIMATION_H

#include <dolphin/types.h>
#include "Game/CSD/MotionPalette.h"
#include "layout_check.h"

/* The animation data of a scene, and the functions of fn_8035C5CC.cpp that bring the entries of a
 * motion palette to a frame of it. Type, member and function names are inferred from that code. The
 * GameCube passes floats and other arguments in separate registers; the place of the float
 * parameters is from the game's Xbox version, which passes them on the stack. */
namespace Chao {
namespace CSD {

/* How the value of a key changes towards the next key (names inferred from the interpolation
 * functions; other values hold the key's value). */
enum KeyInterpolation { KEY_HOLD = 0, KEY_LINEAR = 1, KEY_HERMITE = 2 };

/* A key of an animation track. Only KEY_HERMITE keys use the tangents of the segment that starts at
 * the key (names inferred). */
struct Keyframe {
    /* 0x00 */ s32 frame;
    /* 0x04 */ ChannelValue value;
    /* 0x08 */ s32 interpolation;
    /* 0x0C */ f32 startTangent;
    /* 0x10 */ f32 endTangent;
    /* 0x14 */ u32 field_0x14;
};
CHECK_SIZEOF(Chao::CSD::Keyframe, 0x18);

/* The keys of one animation channel, in frame order. Names are inferred from EvaluateTrack. */
struct KeyTrack {
    /* 0x00 */ s32 loopMode;
    /* 0x04 */ s32 keyCount;
    /* 0x08 */ Keyframe *keys;
};
CHECK_SIZEOF(Chao::CSD::KeyTrack, 0xC);

/* The loop mode of a track that repeats (name inferred from EvaluateTrack; other modes stop at
 * the last key). */
enum KeyTrackLoopMode { KEYTRACK_LOOP = 2 };

/* The keys of the channels of one element, for the channels of a mask: one track for each bit of
 * the mask, in channel order (names inferred from UpdateEntry and EvaluateChannels). */
struct ChannelAnimation {
    /* 0x00 */ u32 channelMask;
    /* 0x04 */ KeyTrack *tracks;
};
CHECK_SIZEOF(Chao::CSD::ChannelAnimation, 0x8);

/* The animation of a scene's layer: one ChannelAnimation for each element. */
struct LayerMotion {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ ChannelAnimation *entries;
};
CHECK_SIZEOF(Chao::CSD::LayerMotion, 0x8);

/* The animation of a scene: one LayerMotion for each layer. */
struct SceneMotion {
    /* 0x00 */ u32 field_0x0;
    /* 0x04 */ LayerMotion *layers;
};
CHECK_SIZEOF(Chao::CSD::SceneMotion, 0x8);

/* A frame time of a pattern (sprite frame) animation packs two pattern indices and the blend
 * between them: the integer part is the index of the first pattern plus 10000 times the index of
 * the second, the fraction is the weight of the second. A first index above 10000 is an error
 * (PackPatternBlend reports "Large PatternIndex Error." and hangs). Names are inferred from the
 * error text and from how SetEntryPattern blends the texture coordinates of the two patterns. */
void UnpackPatternBlend(int *pattern, int *nextPattern, f32 *blend, f32 packed);
f32 PackPatternBlend(int pattern, int nextPattern, f32 blend);

/* Brings a palette's entries to the state of a frame of the scene's animation. The motion may be
 * null (the channels then come from the entry's own values or the element's values), the parent
 * entry is the one the scene is drawn under. The palette remembers its last frame, parent, motion
 * and fonts and skips the update when nothing changed (names inferred). */
void UpdatePalette(MotionPalette *palette, const SceneData *scene, const SceneMotion *motion,
                   const FontList *fonts, f32 frame, MotionPaletteEntry *parent);

/* Returns the index the scene's name table gives the name, or -1 (name inferred). The table holds
 * the names of the scene's motions; the index selects an entry of SceneData::motions. */
int FindSceneNameIndex(const SceneData *scene, const char *name);

/* Sets the vertex colours of an entry's quads to its corner colours, and the draw colours to the
 * vertex colours scaled by the entry's colour field. The scenes and nodes call them, too. */
void SetEntryColors(MotionPaletteEntry *entry);
void TintEntryColors(MotionPaletteEntry *entry);

/* Sets the texture region of a type 1 element's quad from the entry's pattern (name inferred). */
void SetEntryPattern(MotionPaletteEntry *entry, const ElementData *element, const SceneData *scene);

/* Rescales an entry's vertices for the screen: each is transformed by the entry's matrix into the
 * drawing vertices, with the y coordinates adjusted by the scene's aspect ratio relative to the
 * screen's and the whole offset by the screen's scaled offset (name inferred). */
void ApplyScreenAspect(MotionPaletteEntry *entry, const SceneData *scene);

/* Returns the value of a channel's track at a frame: the last or first key's value outside the
 * keys, otherwise what the channel number selects (channels 1 to 5 interpolate by the key's
 * interpolation, 6 blends two pattern indices, 7 to 11 interpolate colours; others hold the key's
 * value). A looping track wraps the frame. *running is cleared when the frame is at or past the
 * last key of a non-looping (or zero-length looping) track while the speed is positive, or before
 * the first key while it is negative. The track has at least one key; nothing checks that (names
 * inferred). */
ChannelValue EvaluateTrack(const KeyTrack *track, f32 frame, int channel, f32 speed, int *running);

} // namespace CSD
} // namespace Chao

#endif
