/* Brings the entries of a motion palette to a frame of a scene's animation (Animation.h). The
 * original file name is unknown; function, variable and helper names are inferred. Definitions are
 * in reverse address order (deferred inlining emits the last definition first). */
#include "Game/CSD/Animation.h"
#include "Game/CSD/Draw.h"
#include "Game/CSD/Matrix.h"
#include "Game/CSD/Screen.h"
#include "Game/CSD/csdAccess.h"
#include "Game/CSD/csdBase.h"
#include <cmath>
#include <cstdlib>

namespace Chao {
namespace CSD {

/* Functions that are used above their definition. */
static ChannelValue InterpolateKeys(const Keyframe *first, const Keyframe *second, f32 frame);
static ChannelValue InterpolateLinear(const Keyframe *first, const Keyframe *second, f32 frame);
static ChannelValue InterpolateColor(const Keyframe *first, const Keyframe *second, f32 frame);
static ChannelValue InterpolateHermite(const Keyframe *first, const Keyframe *second, f32 frame);
static ChannelValue HoldKeyValue(const Keyframe *first, const Keyframe *second, f32 frame);
static void UpdateEntries(MotionPaletteLayer *layer, int index, const LayerData *source,
                          const LayerMotion *motion, const FontList *fonts, f32 frame,
                          MotionPaletteEntry *parent, const SceneData *scene, s32 flags,
                          f32 frameStep, int depth);
static void UpdateEntry(MotionPaletteEntry *entry, const ElementData *element,
                        const ChannelAnimation *animation, f32 frame,
                        const MotionPaletteEntry *parent, const SceneData *scene, u32 flags,
                        f32 frameStep);
static void EvaluateChannels(MotionPaletteEntry *entry, const ElementData *element,
                             const ChannelAnimation *animation, f32 frame, const SceneData *scene,
                             f32 frameStep);
static void UpdateEntryTransform(MotionPaletteEntry *entry, const ElementData *element,
                                 const MotionPaletteEntry *parent, const SceneData *scene);

/* A colour as four channel bytes. */
union ColorBytes {
    std::uint32_t packed;
    u8 channel[4];
};
CHECK_SIZEOF(Chao::CSD::ColorBytes, 0x4);

/* The kinds of change UpdatePalette finds, as the flags it passes to UpdateEntries (names
 * inferred). The screen checks clear UPDATE_NONE. */
enum PaletteUpdate {
    UPDATE_NONE = 1,
    UPDATE_VALUES = 2, /* all channels are evaluated again */
    UPDATE_PARENT = 4, /* the parent entry changed or has changes to apply */
    UPDATE_SCREEN = 8  /* the screen changed: the entries are rebuilt */
};

void UpdatePalette(MotionPalette *palette, const SceneData *scene, const SceneMotion *motion,
                   const FontList *fonts, f32 frame, MotionPaletteEntry *parent) {
    if (frame < 0.0f) {
        frame = 0.0f;
    }
    f32 frameStep = frame - palette->lastFrame;

    /* What changed since the last update. */
    s32 changes = 0;
    if (palette->lastMotion != motion || palette->lastFonts != fonts) {
        changes |= UPDATE_VALUES;
    } else if (frameStep == 0.0f && palette->field_0x30 == 0) {
        changes |= UPDATE_NONE;
    }
    palette->field_0x30 = 0;

    f32 width;
    f32 height;
    GetScreenSizeA(&width, &height);
    if (width != palette->screenSizeA[0] || height != palette->screenSizeA[1]) {
        palette->screenSizeA[0] = width;
        palette->screenSizeA[1] = height;
        changes |= UPDATE_SCREEN;
        changes &= ~UPDATE_NONE;
        changes |= UPDATE_VALUES;
    }

    GetScreenSizeB(&width, &height);
    if (width != palette->screenSizeB[0] || height != palette->screenSizeB[1]) {
        palette->screenSizeB[0] = width;
        palette->screenSizeB[1] = height;
        changes |= UPDATE_SCREEN;
        changes &= ~UPDATE_NONE;
        changes |= UPDATE_VALUES;
    }

    f32 offsetX;
    f32 offsetY;
    GetScaledScreenOffsetA(&offsetX, &offsetY);
    if (offsetX != palette->screenOffsetA[0] || offsetY != palette->screenOffsetA[1]) {
        palette->screenOffsetA[0] = offsetX;
        palette->screenOffsetA[1] = offsetY;
        changes |= UPDATE_SCREEN;
        changes &= ~UPDATE_NONE;
        changes |= UPDATE_VALUES;
    }

    if (palette->lastParent != parent || (parent != NULL && (parent->flags & ENTRY_APPLY))) {
        changes |= UPDATE_PARENT;
    }
    /* A step against the direction of the last one. */
    if (frameStep * palette->lastFrameStep < 0.0f) {
        changes |= UPDATE_VALUES;
    }

    palette->lastFrame = frame;
    palette->lastMotion = motion;
    palette->lastFonts = fonts;
    if (frameStep != 0.0f) {
        palette->lastFrameStep = frameStep;
    }
    palette->lastParent = parent;

    /* Nothing needs updating when the cached palette is still current. */
    if (!(changes & UPDATE_PARENT) &&
        ((changes & UPDATE_NONE) || (!(changes & UPDATE_VALUES) && palette->field_0x8 != 0))) {
        return;
    }
    s32 parentFlags = 0;
    if (parent != NULL) {
        parentFlags = parent->flags;
        PushMatrix(&parent->matrix);
    }
    palette->field_0x8 = 1;

    /* The two loops differ only in the motion that they pass on. The Xbox version has both, too. */
    if (motion != NULL) {
        for (int i = 0; i < scene->layerCount; i++) {
            const LayerMotion *layerMotion = &motion->layers[i];
            const LayerData *source = &scene->layers[i];
            MotionPaletteLayer *layer = &palette->layers[i];
            s32 rootIndex = source->rootIndex;

            if (rootIndex >= 0) {
                if ((changes & UPDATE_PARENT) || (changes & UPDATE_VALUES) ||
                    (!(changes & UPDATE_NONE) && layer->field_0x8 == 0)) {
                    layer->field_0x8 = 1;
                    UpdateEntries(layer, rootIndex, source, layerMotion, fonts, frame, parent,
                                  scene, changes, frameStep, 0);
                }
            }
            if (palette->layers[i].field_0x8 == 0) {
                palette->field_0x8 = 0;
            }
        }
    } else {
        for (int i = 0; i < scene->layerCount; i++) {
            const LayerData *source = &scene->layers[i];
            MotionPaletteLayer *layer = &palette->layers[i];
            s32 rootIndex = source->rootIndex;

            if (rootIndex >= 0) {
                if ((changes & UPDATE_PARENT) || (changes & UPDATE_VALUES) ||
                    (!(changes & UPDATE_NONE) && layer->field_0x8 == 0)) {
                    layer->field_0x8 = 1;
                    UpdateEntries(layer, rootIndex, source, NULL, fonts, frame, parent, scene,
                                  changes, frameStep, 0);
                }
            }
            if (palette->layers[i].field_0x8 == 0) {
                palette->field_0x8 = 0;
            }
        }
    }

    if (parent != NULL) {
        parent->flags = parentFlags;
        PopMatrix();
    }
}

int FindSceneNameIndex(const SceneData *scene, const char *name) {
    NameEntry key;
    key.name = name;
    key.index = -1;
    const NameEntry *entry = static_cast<const NameEntry *>(
        bsearch(&key, scene->names, scene->nameCount, sizeof(NameEntry), CompareNames));

    if (entry != NULL) {
        return entry->index;
    }
    return -1;
}

/* Updates the entry of an element, then its children and its next sibling. Flags are those of
 * UpdatePalette; depth is the number of ancestors below the palette's parent. */
static void UpdateEntries(MotionPaletteLayer *layer, int index, const LayerData *source,
                          const LayerMotion *motion, const FontList *fonts, f32 frame,
                          MotionPaletteEntry *parent, const SceneData *scene, s32 flags,
                          f32 frameStep, int depth) {
    MotionPaletteEntry *entry = &layer->entries[index];

    if (depth > 0) {
        entry->parent = parent;
    } else {
        entry->parent = NULL;
    }

    if (flags & UPDATE_SCREEN) {
        BuildEntry(&layer->entries[index], source->elements[index], scene, fonts);
        layer->entries[index].flags = 0;
    }
    if (flags & UPDATE_VALUES) {
        layer->entries[index].flags = 0;
    }

    int settled = 0;
    if (parent != NULL && (parent->flags & ENTRY_APPLY)) {
        /* The changes of the parent apply to its children. */
        entry->flags &= ~kEntryChangeMask;
        entry->flags |= parent->flags & kEntryChangeMask;
    } else if (entry->flags & ENTRY_SUBTREE_SET) {
        settled = 1;
    } else {
        entry->flags &= ~kEntryChangeMask;
    }

    if (!settled) {
        PushMatrix(&layer->entries[index].matrix);
        if (motion != NULL) {
            UpdateEntry(&layer->entries[index], source->elements[index], &motion->entries[index],
                        frame, parent, scene, flags, frameStep);
        } else {
            UpdateEntry(&layer->entries[index], source->elements[index], NULL, frame, parent, scene,
                        flags, frameStep);
        }

        if (entry->flags & ENTRY_ALL_CHANNELS_SET) {
            entry->flags |= ENTRY_SUBTREE_SET;
        } else {
            entry->flags &= ~ENTRY_SUBTREE_SET;
            /* The original clears this entry again when a parent exists. Parent propagation is
             * handled separately below, after any child update. */
            if (parent != NULL) {
                entry->flags &= ~ENTRY_SUBTREE_SET;
            }
        }

        int child = source->links[index].child;
        if (child >= 0) {
            UpdateEntries(layer, child, source, motion, fonts, frame, entry, scene, flags,
                          frameStep, depth + 1);
        }

        if (!(entry->flags & ENTRY_SUBTREE_SET)) {
            if (parent != NULL) {
                parent->flags &= ~ENTRY_SUBTREE_SET;
            }
            layer->field_0x8 = 0;
        }
        PopMatrix();
    }

    int next = source->links[index].next;
    if (next >= 0) {
        UpdateEntries(layer, next, source, motion, fonts, frame, parent, scene, flags, frameStep,
                      depth);
    }
    entry->field_0x140 = 1;
}

/* Evaluates the entry's channels at a frame, and applies what changed. Flags are those of
 * UpdatePalette. */
static void UpdateEntry(MotionPaletteEntry *entry, const ElementData *element,
                        const ChannelAnimation *animation, f32 frame,
                        const MotionPaletteEntry *parent, const SceneData *scene, u32 flags,
                        f32 frameStep) {
    if (entry->vertices == NULL) {
        return;
    }
    if (element->field_0x8 == 0) {
        return;
    }

    if (!(flags & UPDATE_NONE) && !(entry->flags & ENTRY_ALL_CHANNELS_SET)) {
        s32 oldFlags = entry->flags;
        s32 oldHidden = entry->channels.named.hidden;
        u32 oldTint = entry->channels.named.tint;
        int colorsSet = (oldFlags & ENTRY_COLOR_CHANNELS) == ENTRY_COLOR_CHANNELS;
        f32 oldPattern = entry->channels.named.pattern;

        EvaluateChannels(entry, element, animation, frame, scene, frameStep);

        if (!(oldFlags & ENTRY_TRANSFORM_SET)) {
            entry->flags |= ENTRY_APPLY | ENTRY_MATRIX_CHANGED;
        }
        if (oldHidden != entry->channels.named.hidden) {
            entry->flags |= ENTRY_APPLY | ENTRY_HIDDEN_CHANGED;
        }
        if (oldTint != entry->channels.named.tint) {
            entry->flags |= ENTRY_APPLY | ENTRY_TINT_CHANGED;
        }
        if (oldPattern != entry->channels.named.pattern) {
            SetEntryPattern(entry, element, scene);
        }

        if (!colorsSet) {
            SetEntryColors(entry);
            entry->flags |= ENTRY_APPLY | ENTRY_TINT_CHANGED;
        }
    }

    if (entry->flags & ENTRY_APPLY) {
        UpdateEntryTransform(entry, element, parent, scene);
    }
}

/* Sets the entry's channel values. The entry's own values always apply; otherwise a channel that
 * is not final yet comes from the animation track (evaluated at the frame) or from the element's
 * values (the library defaults for channels the element does not store). The scene is unused. */
static void EvaluateChannels(MotionPaletteEntry *entry, const ElementData *element,
                             const ChannelAnimation *animation, f32 frame, const SceneData *scene,
                             f32 frameStep) {
    u32 bit;
    std::uint32_t *values = entry->channels.raw;
    int track = 0;
    s32 remaining = ENTRY_CHANNELS_MASK;
    int channel;

    for (channel = 0; channel < kEntryChannelCount; channel++) {
        bit = 1 << channel;

        if (entry->overrideMask & bit) {
            values[channel] = entry->overrides[channel].bits;
            entry->flags |= bit;
            if (animation != NULL && (animation->channelMask & bit)) {
                track++;
            }
        } else if (animation != NULL && (animation->channelMask & bit)) {
            if (!(entry->flags & bit)) {
                int running = 1;

                values[channel] =
                    EvaluateTrack(&animation->tracks[track], frame, channel, frameStep, &running)
                        .bits;
                if (running == 0) {
                    entry->flags |= bit;
                }
            }
            track++;
        } else if (!(entry->flags & bit)) {
            if (element->channelMask == GetFullChannelMask()) {
                values[channel] = element->channelValues[channel].bits;
            } else {
                values[channel] =
                    GetChannelValue(channel, element->channelMask, element->channelValues).bits;
            }
            entry->flags |= bit;
        }

        remaining &= ~bit;
        if (remaining == (remaining & (entry->flags & ENTRY_CHANNELS_MASK))) {
            break;
        }
    }

    if (!(entry->flags & ENTRY_TRANSFORM_SET) &&
        (entry->flags & ENTRY_TRANSFORM_CHANNELS) == ENTRY_TRANSFORM_CHANNELS) {
        entry->flags |= ENTRY_TRANSFORM_SET;
    }
    if ((entry->flags & ENTRY_CHANNELS_MASK) == ENTRY_CHANNELS_MASK) {
        entry->flags |= ENTRY_ALL_CHANNELS_SET;
    }
}

/* Applies what changed to the entry: builds the matrix from the translation, rotation and scale
 * channels, and updates the hidden state and the tint (combined with the parent's as the element
 * asks) and the colours of the vertices. */
static void UpdateEntryTransform(MotionPaletteEntry *entry, const ElementData *element,
                                 const MotionPaletteEntry *parent, const SceneData *scene) {
    u32 flags = element->flags;

    if (entry->flags & ENTRY_MATRIX_CHANGED) {
        Matrix *matrix = GetTopMatrix();
        f32 x = entry->channels.named.translate.x;
        f32 y = entry->channels.named.translate.y;

        ScaleByScreenA(&x, &y);

        /* The aspect ratio that the scene was made for. Version 0 files don't store one. */
        f32 aspect = 1.3333f;
        if (scene->version >= 1) {
            aspect = scene->aspect;
        }
        f32 screenAspect = GetScreenAspectB();
        y *= screenAspect / aspect;

        switch (flags & ELEMENT_TRANSLATE_MASK) {
        case ELEMENT_TRANSLATE_MASK:
            TranslateMatrix(x, y);
            break;
        case ELEMENT_TRANSLATE_X:
            TranslateMatrixX(x, y);
            break;
        case ELEMENT_TRANSLATE_Y:
            TranslateMatrixY(x, y);
            break;
        case 0:
            SetMatrixTranslation(x, y);
            break;
        }

        if (!(flags & ELEMENT_FLAG_0x2)) {
            matrix->m[0] = matrix->sub0->m[0];
            matrix->m[1] = matrix->sub0->m[1];
            matrix->m[3] = matrix->sub0->m[3];
            matrix->m[4] = matrix->sub0->m[4];
            matrix->sub1->m[0] = 1.0f;
            matrix->sub1->m[1] = 0.0f;
            matrix->sub1->m[3] = 0.0f;
            matrix->sub1->m[4] = 1.0f;
        }

        /* The scale of the parent that is applied after the entry's own (inferred from the
         * ScaleMatrix calls below). */
        f32 parentScaleX = 1.0f;
        f32 parentScaleY = 1.0f;
        int applyParentScale = 0;
        switch (flags & ELEMENT_SCALE_MASK) {
        case ELEMENT_FLAG_0x400:
            if (!(flags & ELEMENT_FLAG_0x2)) {
                matrix->m[1] = 0.0f;
                matrix->m[3] = 0.0f;
                matrix->m[4] = 1.0f;
                matrix->sub0->m[1] = 0.0f;
                matrix->sub0->m[3] = 0.0f;
                matrix->sub0->m[4] = 1.0f;
            } else {
                applyParentScale = 1;
                matrix->m[0] = matrix->sub1->m[0];
                matrix->m[1] = matrix->sub1->m[1];
                matrix->m[3] = matrix->sub1->m[3];
                matrix->m[4] = matrix->sub1->m[4];
                matrix->sub0->m[4] = 1.0f;
                parentScaleX = matrix->sub0->m[0];
            }
            break;
        case ELEMENT_FLAG_0x800:
            if (!(flags & ELEMENT_FLAG_0x2)) {
                matrix->m[0] = 1.0f;
                matrix->m[1] = 0.0f;
                matrix->m[3] = 0.0f;
                matrix->sub0->m[0] = 1.0f;
                matrix->sub0->m[1] = 0.0f;
                matrix->sub0->m[3] = 0.0f;
            } else {
                applyParentScale = 1;
                matrix->m[0] = matrix->sub1->m[0];
                matrix->m[1] = matrix->sub1->m[1];
                matrix->m[3] = matrix->sub1->m[3];
                matrix->m[4] = matrix->sub1->m[4];
                matrix->sub0->m[0] = 1.0f;
                parentScaleY = matrix->sub0->m[4];
            }
            break;
        case 0:
            if (!(flags & ELEMENT_FLAG_0x2)) {
                matrix->m[0] = 1.0f;
                matrix->m[1] = 0.0f;
                matrix->m[3] = 0.0f;
                matrix->m[4] = 1.0f;
                matrix->sub0->m[0] = 1.0f;
                matrix->sub0->m[1] = 0.0f;
                matrix->sub0->m[3] = 0.0f;
                matrix->sub0->m[4] = 1.0f;
            } else {
                matrix->m[0] = matrix->sub1->m[0];
                matrix->m[1] = matrix->sub1->m[1];
                matrix->m[3] = matrix->sub1->m[3];
                matrix->m[4] = matrix->sub1->m[4];
                matrix->sub0->m[0] = 1.0f;
                matrix->sub0->m[1] = 0.0f;
                matrix->sub0->m[3] = 0.0f;
                matrix->sub0->m[4] = 1.0f;
            }
            break;
        }

        UseTopMatrixAsSource();
        RotateMatrix(entry->channels.named.rotation);
        ScaleMatrix(entry->channels.named.scale.x, entry->channels.named.scale.y);
        if (applyParentScale) {
            ScaleMatrix(parentScaleX, parentScaleY);
        }
        ApplyScreenAspect(entry, scene);
    }

    if (entry->flags & ENTRY_HIDDEN_CHANGED) {
        entry->field_0x20 = entry->channels.named.hidden;
        if (parent != NULL && (flags & ELEMENT_COMBINE_HIDDEN)) {
            entry->field_0x20 = entry->channels.named.hidden | parent->field_0x20;
        }
    }

    if (entry->flags & ENTRY_TINT_CHANGED) {
        entry->field_0x24 = entry->channels.named.tint;
        if (parent != NULL && (flags & ELEMENT_COMBINE_TINT)) {
            ColorBytes own;
            ColorBytes inherited;
            ColorBytes combined;

            own.packed = entry->channels.named.tint;
            inherited.packed = parent->field_0x24;
            for (int i = 0; i < 4; i++) {
                combined.channel[i] = own.channel[i] * inherited.channel[i] / 255;
            }
            entry->field_0x24 = combined.packed;
        }
        TintEntryColors(entry);
    }
}

/* Sets the colour of the four corners of every quad of an entry to the entry's corner colours.
 * Entries without textures are read with a 0xC vertex stride (PlainVertex, inferred). */
void SetEntryColors(MotionPaletteEntry *entry) {
    if (entry->textures != NULL) {
        for (int quad = 0; quad < entry->quadCount; quad++) {
            for (int corner = 0; corner < 4; corner++) {
                entry->vertices[quad * 4 + corner].color = entry->channels.named.colors[corner];
            }
        }
    } else {
        for (int quad = 0; quad < entry->quadCount; quad++) {
            for (int corner = 0; corner < 4; corner++) {
                reinterpret_cast<PlainVertex *>(entry->vertices)[quad * 4 + corner].color =
                    entry->channels.named.colors[corner];
            }
        }
    }
}

/* Sets the draw colour of every vertex of an entry to the vertex colour with each channel scaled by
 * the same channel of the word at 0x24 of the entry (field_0x24, used as four channel bytes), as a
 * fraction of 255. */
void TintEntryColors(MotionPaletteEntry *entry) {
    ColorBytes tint;

    tint.packed = entry->field_0x24;
    if (entry->textures != NULL) {
        Vertex *vertices = entry->vertices;
        Vertex *drawVertices = entry->drawVertices;
        int vertex = 0;
        for (int quad = 0; quad < entry->quadCount; quad++) {
            for (int corner = 0; corner < 4; corner++) {
                ColorBytes color;
                color.packed = vertices[vertex].color;
                for (int i = 0; i < 4; i++) {
                    color.channel[i] = color.channel[i] * tint.channel[i] / 255;
                }
                drawVertices[vertex].color = color.packed;
                vertex++;
            }
        }
    } else {
        PlainVertex *vertices = reinterpret_cast<PlainVertex *>(entry->vertices);
        PlainVertex *drawVertices = reinterpret_cast<PlainVertex *>(entry->drawVertices);
        int vertex = 0;
        for (int quad = 0; quad < entry->quadCount; quad++) {
            for (int corner = 0; corner < 4; corner++) {
                ColorBytes color;
                color.packed = vertices[vertex].color;
                for (int i = 0; i < 4; i++) {
                    color.channel[i] = color.channel[i] * tint.channel[i] / 255;
                }
                drawVertices[vertex].color = color.packed;
                vertex++;
            }
        }
    }
}

void ApplyScreenAspect(MotionPaletteEntry *entry, const SceneData *scene) {
    /* The scene's aspect ratio (4:3 in version 0 files) relative to the screen's. */
    f32 aspect = 1.3333f;
    if (scene->version >= 1) {
        aspect = scene->aspect;
    }
    aspect /= GetScreenAspectB();

    f32 offsetX;
    f32 offsetY;
    GetScaledScreenOffsetA(&offsetX, &offsetY);

    if (entry->textures != NULL) {
        Vertex *vertices = entry->vertices;
        Vertex *drawVertices = entry->drawVertices;
        int vertex = 0;
        for (int quad = 0; quad < entry->quadCount; quad++) {
            for (int corner = 0; corner < 4; corner++) {
                vertices[vertex].position.y /= aspect;
                TransformPoint(&drawVertices[vertex].position, &entry->matrix,
                               &vertices[vertex].position);
                drawVertices[vertex].position.y *= aspect;
                vertices[vertex].position.y *= aspect;
                drawVertices[vertex].position.x += offsetX;
                drawVertices[vertex].position.y += offsetY;
                vertex++;
            }
        }
    } else {
        PlainVertex *vertices = reinterpret_cast<PlainVertex *>(entry->vertices);
        PlainVertex *drawVertices = reinterpret_cast<PlainVertex *>(entry->drawVertices);
        int vertex = 0;
        for (int quad = 0; quad < entry->quadCount; quad++) {
            for (int corner = 0; corner < 4; corner++) {
                vertices[vertex].position.y /= aspect;
                TransformPoint(&drawVertices[vertex].position, &entry->matrix,
                               &vertices[vertex].position);
                drawVertices[vertex].position.y *= aspect;
                vertices[vertex].position.y *= aspect;
                drawVertices[vertex].position.x += offsetX;
                drawVertices[vertex].position.y += offsetY;
                vertex++;
            }
        }
    }
}

/* Sets the texture region of a type 1 element's quad from the entry's pattern: the glyph of the
 * pattern, or the blend of the glyphs of two patterns, with the element's flips applied. The quad
 * is given the layout of a textured quad if it was not one. */
void SetEntryPattern(MotionPaletteEntry *entry, const ElementData *element,
                     const SceneData *scene) {
    if (element->type != 1) {
        return;
    }

    int pattern;
    int nextPattern;
    f32 blend;
    const GlyphData *glyph = NULL;
    TexCoord texCoords[2];

    UnpackPatternBlend(&pattern, &nextPattern, &blend, entry->channels.named.pattern);
    if (pattern >= 0 && pattern < element->patternCount && element->patterns[pattern] >= 0) {
        glyph = &scene->glyphs[element->patterns[pattern]];
        /* The second index is only compared with patternCount when nothing is blended. The data
         * has to keep it, and the glyph that it selects, in range. */
        if (blend != 0.0f || nextPattern < element->patternCount) {
            const GlyphData *next = &scene->glyphs[element->patterns[nextPattern]];

            for (int i = 0; i < 2; i++) {
                texCoords[i].u = glyph->corner[i].u * (1.0f - blend) + next->corner[i].u * blend;
                texCoords[i].v = glyph->corner[i].v * (1.0f - blend) + next->corner[i].v * blend;
            }
        } else {
            texCoords[0].u = glyph->corner[0].u;
            texCoords[0].v = glyph->corner[0].v;
            texCoords[1].u = glyph->corner[1].u;
            texCoords[1].v = glyph->corner[1].v;
        }
    }
    if (glyph != NULL) {
        if (fn_80361708(element)) {
            f32 swap = texCoords[0].u;
            texCoords[0].u = texCoords[1].u;
            texCoords[1].u = swap;
        }
        if (fn_803616FC(element)) {
            f32 swap = texCoords[0].v;
            texCoords[0].v = texCoords[1].v;
            texCoords[1].v = swap;
        }

        if (entry->vertices == NULL) {
            entry->vertices = entry->quadVertices;
            entry->drawVertices = entry->quadDrawVertices;
            entry->textures = &entry->quadTexture;
            entry->ownsVertices = 0;
            entry->quadCount = 1;
        } else if (entry->textures == NULL) {
            /* The quad has the layout of a quad without textures: move its vertices. */
            PlainVertex vertexCopy[4];
            PlainVertex drawCopy[4];

            for (int i = 0; i < 4; i++) {
                vertexCopy[i] = reinterpret_cast<PlainVertex *>(entry->vertices)[i];
                drawCopy[i] = reinterpret_cast<PlainVertex *>(entry->drawVertices)[i];
            }
            if (entry->ownsVertices) {
                Free(entry->vertices);
                Free(entry->drawVertices);
            }
            entry->vertices = entry->quadVertices;
            entry->drawVertices = entry->quadDrawVertices;
            entry->textures = &entry->quadTexture;
            for (int i = 0; i < 4; i++) {
                entry->vertices[i].position = vertexCopy[i].position;
                entry->vertices[i].color = vertexCopy[i].color;
                entry->drawVertices[i].position = drawCopy[i].position;
                entry->drawVertices[i].color = drawCopy[i].color;
            }
            entry->ownsVertices = 0;
        }

        *entry->textures = glyph->texture;
        entry->vertices[0].texCoord.u = texCoords[0].u;
        entry->vertices[0].texCoord.v = texCoords[0].v;
        entry->vertices[1].texCoord.u = texCoords[0].u;
        entry->vertices[1].texCoord.v = texCoords[1].v;
        entry->vertices[2].texCoord.u = texCoords[1].u;
        entry->vertices[2].texCoord.v = texCoords[0].v;
        entry->vertices[3].texCoord.u = texCoords[1].u;
        entry->vertices[3].texCoord.v = texCoords[1].v;
        for (int i = 0; i < 4; i++) {
            entry->drawVertices[i].texCoord = entry->vertices[i].texCoord;
        }
    } else if (entry->vertices == NULL) {
        entry->vertices = entry->quadVertices;
        entry->drawVertices = entry->quadDrawVertices;
        entry->textures = NULL;
        entry->ownsVertices = 0;
        entry->quadCount = 1;
    } else if (entry->textures != NULL) {
        /* The quad has the layout of a textured quad: move its vertices. */
        Vertex vertexCopy[4];
        Vertex drawCopy[4];

        if (entry->ownsVertices) {
            Free(entry->textures);
        }
        entry->textures = NULL;
        for (int i = 0; i < 4; i++) {
            vertexCopy[i] = entry->vertices[i];
            drawCopy[i] = entry->drawVertices[i];
        }
        if (entry->ownsVertices) {
            Free(entry->vertices);
            Free(entry->drawVertices);
        }
        entry->vertices = entry->quadVertices;
        entry->drawVertices = entry->quadDrawVertices;
        for (int i = 0; i < 4; i++) {
            reinterpret_cast<PlainVertex *>(entry->vertices)[i].position = vertexCopy[i].position;
            reinterpret_cast<PlainVertex *>(entry->vertices)[i].color = vertexCopy[i].color;
            reinterpret_cast<PlainVertex *>(entry->drawVertices)[i].position = drawCopy[i].position;
            reinterpret_cast<PlainVertex *>(entry->drawVertices)[i].color = drawCopy[i].color;
        }
        entry->ownsVertices = 0;
    }
}

ChannelValue EvaluateTrack(const KeyTrack *track, f32 frame, int channel, f32 speed, int *running) {
    const Keyframe *first;
    const Keyframe *second;

    if (track->keys[track->keyCount - 1].frame <= frame) {
        if (track->loopMode == KEYTRACK_LOOP) {
            if (track->keys[track->keyCount - 1].frame == 0) {
                frame = 0.0f;
                if (speed > 0.0f) {
                    *running = 0;
                }
            } else {
                frame = fmodf(frame, track->keys[track->keyCount - 1].frame);
            }
        } else {
            if (speed > 0.0f) {
                *running = 0;
            }
            const Keyframe *last = &track->keys[track->keyCount - 1];
            return last->value;
        }
    }

    if (track->keys[0].frame > frame) {
        if (speed < 0.0f) {
            *running = 0;
        }
        return track->keys[0].value;
    }

    first = NULL;
    second = NULL;
    for (int i = 0; i < track->keyCount; i++) {
        first = second;
        second = &track->keys[i];
        if (second->frame > frame) {
            break;
        }
    }
    if (first == NULL) {
        first = second;
    }

    switch (channel) {
    case 0:
    case 12:
    case 13:
    case 14:
        return HoldKeyValue(first, second, frame);
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return InterpolateKeys(first, second, frame);
    case 6: {
        ChannelValue value = InterpolateKeys(first, second, frame);
        f32 blend;

        if (second->value.number == first->value.number) {
            blend = 0.0f;
        } else {
            blend =
                (value.number - first->value.number) / (second->value.number - first->value.number);
        }
        value.number = PackPatternBlend(static_cast<int>(first->value.number),
                                        static_cast<int>(second->value.number), blend);
        return value;
    }
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
        return InterpolateColor(first, second, frame);
    }
    return HoldKeyValue(first, second, frame);
}

/* The value at frame, interpolated between two keys by the first key's interpolation. */
static ChannelValue InterpolateKeys(const Keyframe *first, const Keyframe *second, f32 frame) {
    switch (first->interpolation) {
    case KEY_HOLD:
        return HoldKeyValue(first, second, frame);
    case KEY_LINEAR:
        return InterpolateLinear(first, second, frame);
    case KEY_HERMITE:
        return InterpolateHermite(first, second, frame);
    }
    return HoldKeyValue(first, second, frame);
}

/* The value of the first key, unchanged. The second key and the frame are unused: EvaluateTrack
 * passes the second key here as it does to the other interpolations. */
static ChannelValue HoldKeyValue(const Keyframe *first, const Keyframe *second, f32 frame) {
    return first->value;
}

/* Interpolates float values linearly. */
static ChannelValue InterpolateLinear(const Keyframe *first, const Keyframe *second, f32 frame) {
    f32 weight;

    if (second->frame - first->frame <= 0) {
        weight = 0.0f;
    } else {
        weight = (frame - first->frame) / (second->frame - first->frame);
    }

    ChannelValue result;

    result.number = first->value.number * (1.0f - weight) + second->value.number * weight;
    return result;
}

/* Interpolates float values along a cubic Hermite curve, with the first key's tangents. */
static ChannelValue InterpolateHermite(const Keyframe *first, const Keyframe *second, f32 frame) {
    f32 weight;

    if (second->frame - first->frame <= 0) {
        weight = 0.0f;
    } else {
        weight = (frame - first->frame) / (second->frame - first->frame);
    }

    f32 squared = weight * weight;
    f32 cubed = squared * weight;
    f32 startValue = first->value.number;
    f32 endValue = second->value.number;
    f32 startTangent = first->startTangent;
    f32 endTangent = first->endTangent;
    f32 span = second->frame - first->frame;
    f32 delta = endValue - startValue;
    f32 cubic = -2.0f * delta + span * (startTangent + endTangent);
    f32 quadratic = 3.0f * delta - span * (2.0f * startTangent + endTangent);
    f32 linear = span * startTangent;

    ChannelValue result;

    result.number = cubic * cubed + quadratic * squared + linear * weight + startValue;
    return result;
}

/* Interpolates colours by channel (four bytes). */
static ChannelValue InterpolateColor(const Keyframe *first, const Keyframe *second, f32 frame) {
    f32 weight;
    ColorBytes firstColor, secondColor, result;

    firstColor.packed = first->value.bits;
    secondColor.packed = second->value.bits;
    if (second->frame - first->frame <= 0) {
        weight = 0.0f;
    } else {
        weight = (frame - first->frame) / (second->frame - first->frame);
    }
    for (int i = 0; i < 4; i++) {
        result.channel[i] =
            firstColor.channel[i] * (1.0f - weight) + secondColor.channel[i] * weight;
    }

    ChannelValue value;

    value.bits = result.packed;
    return value;
}

f32 PackPatternBlend(int pattern, int nextPattern, f32 blend) {
    if (pattern > 10000) {
        PrintError("Large PatternIndex Error.\n");
        /* The original hangs here. */
        for (;;) {
        }
    }
    return blend + (pattern + nextPattern * 10000);
}

void UnpackPatternBlend(int *pattern, int *nextPattern, f32 *blend, f32 packed) {
    f32 integral;
    int count;

    *blend = modff(packed, &integral);
    count = static_cast<int>(integral);
    *nextPattern = count / 10000;
    *pattern = count % 10000;
}

} // namespace CSD
} // namespace Chao
