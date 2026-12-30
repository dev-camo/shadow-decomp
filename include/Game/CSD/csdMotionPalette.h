#ifndef GAME_CSD_CSDMOTIONPALETTE_H
#define GAME_CSD_CSDMOTIONPALETTE_H

#include <cstddef>
#include <cstdint>
#include <dolphin/types.h>
#include "Game/CSD/csdMatrix.h"
#include "layout_check.h"

/* The runtime records the Chao::CSD library builds from a scene's file data, and that file data.
 * csdMotionPalette.cpp builds them, the csdm* files animate and draw them. The names Scene, Node
 * and MotionPattern are the ones the library has in later games (see csdm.h). Every other type and
 * member name here is inferred from that code; members without a supported meaning keep their
 * offset. */
namespace Chao {
namespace CSD {

/* An entry of a name table, which is sorted by name. The index selects the item the name stands
 * for in the parallel array of the table's owner. */
struct NameEntry {
    /* 0x00 */ const char *name;
    /* 0x04 */ s32 index;
};
CHECK_SIZEOF(Chao::CSD::NameEntry, 0x8);

/* Two floats that travel together: a position, a translation or a scale (name inferred). */
struct Vector2 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
};
CHECK_SIZEOF(Chao::CSD::Vector2, 0x8);

/* The value of a channel or of an animation key: an integer, four colour bytes or a float (the type
 * depends on the channel; class and member names inferred). The constructor sets it to zero (USA
 * (GUPE8P) 0x8035C5C0). Functions return it through memory, as the compiler does for a class with a
 * constructor. An entry's override block is an array of these indexed by EntryChannel, with the
 * layout of EntryChannels (named fields there change the code of CMotionPattern::SetColor and
 * SetValue). Neither that block nor the values in the file data are constructed.
 * The integers are std::int32_t and std::uint32_t, here and in the channel records below, because
 * they share four bytes with a float and the SDK's s32 and u32 are wider on some hosts. */
class ChannelValue {
  public:
    ChannelValue() : integer(0) {}

    union {
        std::int32_t integer;
        std::uint32_t bits;
        f32 number;
    };
};
CHECK_SIZEOF(Chao::CSD::ChannelValue, 0x4);

/* A texture coordinate. */
struct TexCoord {
    /* 0x00 */ f32 u;
    /* 0x04 */ f32 v;
};
CHECK_SIZEOF(Chao::CSD::TexCoord, 0x8);

/* A quad corner: position, colour and texture coordinates. */
struct Vertex {
    /* 0x00 */ Vector2 position;
    /* 0x08 */ u32 color;
    /* 0x0C */ TexCoord texCoord;
};
CHECK_SIZEOF(Chao::CSD::Vertex, 0x14);

/* A quad corner without texture coordinates: the layout of the vertices of an entry whose textures
 * pointer is null (inferred from the 0xC stride SetEntryColors and TintEntryColors use when
 * textures is null). */
struct PlainVertex {
    /* 0x00 */ Vector2 position;
    /* 0x08 */ u32 color;
};
CHECK_SIZEOF(Chao::CSD::PlainVertex, 0xC);

/* Values of Node::type (names inferred from BuildEntry, DrawElement, SetEntryPattern, and retail
 * CSD project node names such as "Null_1"). NODE_TYPE_NULL and NODE_TYPE_QUAD build single-quad
 * entries, while DrawElement skips NODE_TYPE_NULL and SetEntryPattern applies only to
 * NODE_TYPE_QUAD. */
enum NodeType { NODE_TYPE_NULL = 0, NODE_TYPE_QUAD = 1, NODE_TYPE_TEXT = 2 };

/* Recognized values of GetBlendMode(element) from the low byte of Node::packed (names inferred
 * from SetElementState, which maps NODE_BLEND_NORMAL to BLEND_MODE_ALPHA and NODE_BLEND_ADD to
 * BLEND_MODE_ADD, leaving the render state's blend mode unchanged for other low-byte values). */
enum NodeBlendMode { NODE_BLEND_NORMAL = 0, NODE_BLEND_ADD = 1 };

/* File data of one element of a scene layer. NODE_TYPE_NULL and NODE_TYPE_QUAD elements build
 * single-quad entries (NODE_TYPE_NULL is not drawn); NODE_TYPE_TEXT elements draw their text with a
 * font. A NODE_TYPE_QUAD element picks the texture region of its quad from a table of patterns
 * (names inferred from SetEntryPattern in csdAnimation.cpp): the table has patternCount glyph
 * indices (-1 for none) into the scene's glyphs. The element's stored channel values (names
 * inferred from EvaluateChannels in csdAnimation.cpp, which reads them through GetChannelValue)
 * have one word for each set bit of channelMask, in channel order; when the mask is full,
 * EvaluateChannels indexes the 15 words by channel directly. An element whose enabled is zero is
 * neither updated nor drawn. charSpacing is present only when version is at least 1 (the 0x4C-byte
 * version-0 records in GameCube project files omit it). */
struct Node {
    /* 0x00 */ s32 version;
    /* 0x04 */ s32 type;
    /* 0x08 */ u32 enabled;
    /* 0x0C */ Vector2 corners[4];
    /* 0x2C */ u32 channelMask;
    /* 0x30 */ const ChannelValue *channelValues;
    /* 0x34 */ u32 flags;
    /* 0x38 */ u32 packed;
    /* 0x3C */ s32 patternCount;
    /* 0x40 */ const s32 *patterns;
    /* 0x44 */ const char *text;
    /* 0x48 */ const char *fontName;
    /* 0x4C */ f32 charSpacing;
};
/* Only the members up to 0x50 are known. */
CHECK_SIZEOF(Chao::CSD::Node, 0x50);

/* Fields of an element's packed word (csdNode.cpp). The names are inferred from what
 * DrawQuadElement and DrawTextElement pass on to RenderState, and from SetEntryPattern, which swaps
 * the u or the v corners of a pattern when the flip is set. GetBlendMode returns the low byte of
 * Node::packed; SetElementState maps NODE_BLEND_NORMAL to BLEND_MODE_ALPHA and NODE_BLEND_ADD to
 * BLEND_MODE_ADD, leaving the render state's blend mode unchanged for other values
 * (CPlatform::SetBlendMode and RenderState number them the other way round: BLEND_MODE_ADD = 0,
 * BLEND_MODE_ALPHA = 1). GetVertexAlphaMode returns bits 8 and 9 of Node::packed, from which
 * SetElementState chooses the argument of SetVertexAlpha (1 for 0 and 2, 0 for 1 and 3). They are
 * functions and not members: the North American Xbox release passes the element on the stack. */
int GetAddressV(const Node *element);
int GetAddressU(const Node *element);
int GetFlipV(const Node *element);
int GetFlipU(const Node *element);
int GetFilter(const Node *element);
int GetVertexAlphaMode(const Node *element);
int GetBlendMode(const Node *element);

/* Bits of Node::flags that UpdateEntryTransform and csdLoader.cpp test (names inferred;
 * meanings that are not clear keep the value). The translation bits select which coordinates of
 * the entry's translation the matrix stack transforms, and the scale bits (ELEMENT_FLAG_0x400,
 * ELEMENT_FLAG_0x800) select how the entry's scale combines with its parent's. */
enum ElementFlags {
    ELEMENT_FLAG_0x2 = 0x2,
    ELEMENT_COMBINE_TINT = 0x8,    /* the tint is the parent's scaled by the entry's */
    ELEMENT_COMBINE_HIDDEN = 0x10, /* the entry is hidden when its parent is */
    ELEMENT_TRANSLATE_X = 0x100,
    ELEMENT_TRANSLATE_Y = 0x200,
    ELEMENT_TRANSLATE_MASK = 0x300,
    ELEMENT_FLAG_0x400 = 0x400,
    ELEMENT_FLAG_0x800 = 0x800,
    ELEMENT_SCALE_MASK = 0xC00
};

/* The element tree of a layer: indices of the first child and the next sibling, -1 for none. */
struct ElementLink {
    /* 0x00 */ s32 child;
    /* 0x04 */ s32 next;
};
CHECK_SIZEOF(Chao::CSD::ElementLink, 0x8);

/* File data of one scene layer. */
struct LayerData {
    /* 0x00 */ s32 elementCount;
    /* 0x04 */ Node **elements;
    /* 0x08 */ s32 rootIndex;
    /* 0x0C */ ElementLink *links;
};
CHECK_SIZEOF(Chao::CSD::LayerData, 0x10);

/* A texture region of a font glyph or of a pattern: texture index and the coordinates of two
 * opposite corners. */
struct GlyphData {
    /* 0x00 */ s32 texture;
    /* 0x04 */ TexCoord corner[2];
};
CHECK_SIZEOF(Chao::CSD::GlyphData, 0x14);

/* The size of a texture used by the scene. */
struct TextureSize {
    /* 0x00 */ f32 width;
    /* 0x04 */ f32 height;
};
CHECK_SIZEOF(Chao::CSD::TextureSize, 0x8);

/* The record used by a scene's name-sorted node table and node lookups (name and shared type
 * inferred, parallel to NameEntry). The indices select a layer and its element. On a miss,
 * CScene::FindNodeEntry returns a null name and leaves both indices unspecified, while FindNode
 * returns a null pointer. */
struct NodeEntry {
    /* 0x00 */ const char *name;
    /* 0x04 */ s32 layer;
    /* 0x08 */ s32 element;
};
CHECK_SIZEOF(Chao::CSD::NodeEntry, 0xC);

struct Motion;

/* The first and last frame of one motion of a scene (names inferred from CScene's frame range). */
struct FrameRange {
    /* 0x00 */ f32 start;
    /* 0x04 */ f32 end;
};
CHECK_SIZEOF(Chao::CSD::FrameRange, 0x8);

/* File data of a scene (only the members used by the CSD code so far). The aspect (name inferred:
 * the entry transform divides the screen's aspect ratio by it, ApplyScreenAspect divides it by
 * the screen's) is present only when the version (name inferred from that test) is at least 1;
 * otherwise they use 1.3333. The frame ranges are present only when the version is at least 2.
 * CScene's use gives the names of four more: the project draws its scenes in the order of
 * drawOrder, a motion advances by frameRate frames per unit of the update's step at speed 1, and
 * it runs from startFrame to endFrame unless it has a frame range of its own. */
struct Scene {
    /* 0x00 */ s32 version;
    /* 0x04 */ f32 drawOrder;
    /* 0x08 */ f32 frameRate;
    /* 0x0C */ f32 startFrame;
    /* 0x10 */ f32 endFrame;
    /* 0x14 */ u8 field_0x14[0x4];
    /* 0x18 */ TextureSize *textureSizes;
    /* 0x1C */ u32 field_0x1C;
    /* 0x20 */ GlyphData *glyphs;
    /* 0x24 */ s32 layerCount;
    /* 0x28 */ LayerData *layers;
    /* 0x2C */ s32 nodeCount;
    /* 0x30 */ NodeEntry *nodes;
    /* 0x34 */ s32 nameCount; /* also the number of motions */
    /* 0x38 */ Motion *motions;
    /* 0x3C */ NameEntry *names;
    /* 0x40 */ f32 aspect;
    /* 0x44 */ const FrameRange *frameRanges;
};
/* Only the members up to 0x48 are known. */
CHECK_SIZEOF(Chao::CSD::Scene, 0x48);
CHECK_OFFSETOF(Chao::CSD::Scene, frameRate, 0x8);
CHECK_OFFSETOF(Chao::CSD::Scene, startFrame, 0xC);
CHECK_OFFSETOF(Chao::CSD::Scene, endFrame, 0x10);

/* A character code and its glyph index, sorted by code. */
struct FontCharacter {
    /* 0x00 */ s32 code;
    /* 0x04 */ s32 glyph;
};
CHECK_SIZEOF(Chao::CSD::FontCharacter, 0x8);

struct Font {
    /* 0x00 */ s32 characterCount;
    /* 0x04 */ FontCharacter *characters;
};
CHECK_SIZEOF(Chao::CSD::Font, 0x8);

/* The fonts of a project and their name table (searched by FindNameIndex). */
struct FontCollection {
    /* 0x00 */ s32 count;
    /* 0x04 */ Font *fonts;
    /* 0x08 */ const NameEntry *names;
};
CHECK_SIZEOF(Chao::CSD::FontCollection, 0xC);

struct MotionPalette;
struct MotionPaletteLayer;

/* The number of animated values of an element. Each is a four-byte word, selected by a channel
 * number. */
const int kEntryChannelCount = 15;

/* The animated values of an entry, as named values and as words by channel number. The meanings
 * are inferred from how UpdateEntryTransform uses them: the entry's matrix is built
 * from the translation, rotation and scale, combinedHidden and combinedTint follow hidden and
 * tint, and the pattern selects the texture region of a quad. */
struct EntryChannelValues {
    /* 0x00 */ std::int32_t hidden;        /* channel 0 */
    /* 0x04 */ Vector2 translate;          /* channels 1 and 2 */
    /* 0x0C */ f32 rotation;               /* channel 3 */
    /* 0x10 */ Vector2 scale;              /* channels 4 and 5 */
    /* 0x18 */ f32 pattern;                /* channel 6 */
    /* 0x1C */ std::uint32_t tint;         /* channel 7 */
    /* 0x20 */ std::uint32_t colors[4];    /* channels 8 to 11 */
    /* 0x30 */ std::int32_t field_0x30[3]; /* channels 12 to 14 */
};
CHECK_SIZEOF(Chao::CSD::EntryChannelValues, 0x3C);

/* The channel numbers (the bit of a channel is 1 << number in the masks below). The names are
 * inferred from EntryChannelValues. */
enum EntryChannel {
    CHANNEL_HIDDEN = 0,
    CHANNEL_TRANSLATE_X = 1,
    CHANNEL_TRANSLATE_Y = 2,
    CHANNEL_ROTATION = 3,
    CHANNEL_SCALE_X = 4,
    CHANNEL_SCALE_Y = 5,
    CHANNEL_PATTERN = 6,
    CHANNEL_TINT = 7,
    CHANNEL_COLOR_0 = 8,
    CHANNEL_FIELD_0x30 = 12
};

union EntryChannels {
    EntryChannelValues named;
    std::uint32_t raw[kEntryChannelCount];
};
CHECK_SIZEOF(Chao::CSD::EntryChannels, 0x3C);

/* Bits of MotionPattern::flags (names inferred from the update code of csdAnimation.cpp). The bit
 * of each channel number (the low 15 bits) is set once the channel's value is final. */
enum EntryFlags {
    ENTRY_TRANSFORM_CHANNELS = 0x3E, /* channels 1 to 5 */
    ENTRY_TINT_CHANNEL = 0x80,       /* channel 7 */
    ENTRY_COLOR_CHANNELS = 0xF00,    /* channels 8 to 11 */
    ENTRY_CHANNELS_MASK = 0x7FFF,
    ENTRY_APPLY = 0x8000,             /* a value changed and has to be applied */
    ENTRY_MATRIX_CHANGED = 0x10000,   /* with ENTRY_APPLY: rebuild the matrix */
    ENTRY_HIDDEN_CHANGED = 0x20000,   /* with ENTRY_APPLY: update combinedHidden */
    ENTRY_TINT_CHANGED = 0x40000,     /* with ENTRY_APPLY: update combinedTint */
    ENTRY_ALL_CHANNELS_SET = 0x80000, /* all 15 channels are final */
    ENTRY_SUBTREE_SET = 0x100000,     /* the entry and its children are final */
    ENTRY_TRANSFORM_SET = 0x200000    /* channels 1 to 5 (the transform) are final */
};
const s32 kEntryChangeMask =
    ENTRY_APPLY | ENTRY_MATRIX_CHANGED | ENTRY_HIDDEN_CHANGED | ENTRY_TINT_CHANGED;

/* The screen description an entry without quads was last brought up to date with (inferred from
 * CMotionPattern::UpdateTransform, csdmMotionPattern.cpp): both sizes and the scaled offset, in
 * the order GetScreenSizeA, GetScreenSizeB and GetScaledScreenOffsetA return them. */
struct ScreenState {
    /* 0x00 */ f32 sizeA[2];
    /* 0x08 */ f32 sizeB[2];
    /* 0x10 */ f32 offsetA[2];
};
CHECK_SIZEOF(Chao::CSD::ScreenState, 0x18);

/* The runtime state of one element. Quad elements keep their vertices inline; text elements
 * allocate four vertices of each kind and one texture index per character. An entry that has no
 * quads keeps a ScreenState in the same slot. combinedHidden and combinedTint hold the effective
 * hidden state and tint after parent combining; updated is set by UpdateEntries and cleared by
 * ResetEntry and the quad/text builders (DrawElement skips entries while zero, and CMotionPattern
 * getters fall back to the node's initial channel values). */
struct MotionPattern {
    /* 0x00 */ Matrix matrix;
    /* 0x20 */ s32 combinedHidden;
    /* 0x24 */ u32 combinedTint;
    /* 0x28 */ EntryChannels channels;
    /* 0x64 */ const char *text;
    /* 0x68 */ const char *fontName;
    /* 0x6C */ f32 textWidth;
    /* 0x70 */ f32 charSpacing;
    /* 0x74 */ u32 overrideMask;
    /* 0x78 */ ChannelValue *overrides;
    /* 0x7C */ s32 flags;
    /* 0x80 */ MotionPattern *parent;
    /* 0x84 */ MotionPaletteLayer *layer;
    /* 0x88 */ s32 quadCount;
    union {
        /* 0x8C */ Vertex *vertices;
        /* 0x8C */ ScreenState *screenState;
    };
    /* 0x90 */ Vertex *drawVertices;
    /* 0x94 */ s32 *textures;
    /* 0x98 */ Vertex quadVertices[4];
    /* 0xE8 */ Vertex quadDrawVertices[4];
    /* 0x138 */ s32 quadTexture;
    /* 0x13C */ s32 ownsVertices;
    /* 0x140 */ s32 updated;
};
CHECK_SIZEOF(Chao::CSD::MotionPattern, 0x144);

/* Runtime entries of one layer. settled is nonzero once every walked entry in a non-empty layer
 * has ENTRY_SUBTREE_SET; InitPalette, MarkEntryDirty and any unsettled entry clear it. */
struct MotionPaletteLayer {
    /* 0x00 */ s32 entryCount;
    /* 0x04 */ MotionPattern *entries;
    /* 0x08 */ s32 settled;
    /* 0x0C */ MotionPalette *palette;
};
CHECK_SIZEOF(Chao::CSD::MotionPaletteLayer, 0x10);

/* A palette is allocated in one block: this header, its layers, then every layer's entries. The
 * values the palette was last updated with (frame, parent, motion and fonts) are kept to tell what
 * changed (names inferred from UpdatePalette in csdAnimation.cpp). settled is nonzero when every
 * layer was settled on the last update (so UpdatePalette can return early when neither parent nor
 * value changes apply); dirty is set by MarkEntryDirty and cleared by UpdatePalette so a zero frame
 * step still runs an update. */
struct MotionPalette {
    /* 0x00 */ s32 layerCount;
    /* 0x04 */ MotionPaletteLayer *layers;
    /* 0x08 */ s32 settled;
    /* 0x0C */ f32 lastFrame;
    /* 0x10 */ f32 lastFrameStep;
    /* 0x14 */ const MotionPattern *lastParent;
    /* 0x18 */ f32 screenSizeA[2];
    /* 0x20 */ f32 screenSizeB[2];
    /* 0x28 */ f32 screenOffsetA[2];
    /* 0x30 */ s32 dirty;
    /* 0x34 */ const Motion *lastMotion;
    /* 0x38 */ const FontCollection *lastFonts;
    /* 0x3C */ MatrixValue *matrixPool;
};
CHECK_SIZEOF(Chao::CSD::MotionPalette, 0x40);

void ClearMatrixPool();
void SetMatrixPool(MatrixValue *pool, int count);
int CountPaletteMatrices(MotionPalette *palette, const Scene *scene);
void MarkEntryDirty(MotionPattern *entry);
void ReleaseEntry(MotionPattern *entry);
void ReleasePalette(MotionPalette *palette);
void AllocEntryMatrices(MotionPattern *entry);
void BuildEntry(MotionPattern *entry, const Node *element, const Scene *scene,
                const FontCollection *fonts);
void BuildPalette(MotionPalette *palette, const Scene *scene, const FontCollection *fonts);
void InitPalette(MotionPalette *palette, const Scene *scene, const FontCollection *fonts);
u32 GetPaletteSize(const Scene *scene);

} // namespace CSD
} // namespace Chao

#endif
