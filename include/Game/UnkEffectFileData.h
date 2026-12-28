#ifndef GAME_UNKEFFECTFILEDATA_H
#define GAME_UNKEFFECTFILEDATA_H

#include "layout_check.h"

namespace Effect {
namespace System {

/* Definition flags ORed into EffectElement subclasses' m_definitionFlags from the serialized
 * element, emitter, particle, render, and shape flag words (names inferred from the code). All
 * values fit in signed int because EffectLocus keeps m_definitionFlags signed. */
enum DefinitionFlag {
    /* Skips the duration check (m_elapsed > duration + 0.0001f) (Arranger, Object, Particle, Ray,
     * Locus, Shimmer). */
    EFFECT_DEF_INFINITE_DURATION = 0x1,
    /* Disables RenderWare fog (rwRENDERSTATEFOGENABLE = FALSE) during Render (ParticleRW3,
     * Particle3DRW3, RayRW3, LocusRW3). */
    EFFECT_DEF_DISABLE_FOG = 0x2,
    /* Uses source-alpha blending in RW3 (rwBLENDSRCALPHA) and selects punch/trans render groups in
     * USA for EFFECT_BLEND_NORMAL (ParticleRW3, ParticleUSA, Particle3DUSA, RayUSA). */
    EFFECT_DEF_ALPHA_BLEND = 0x4,
    /* With EFFECT_DEF_ALPHA_BLEND and EFFECT_BLEND_NORMAL, selects RENDER_GROUP_PUNCH over
     * RENDER_GROUP_TRANS (ParticleUSA, Particle3DUSA, RayUSA). */
    EFFECT_DEF_PUNCH_THROUGH = 0x8,
    /* Looks up and binds definition->texture (ParticleRW3, ParticleUSA, Particle3DUSA). */
    EFFECT_DEF_USE_TEXTURE = 0x10,
    /* Negates initial velocity in EFFECT_EMITTER_SHAPE_SPHERE (Particle, Ray). */
    EFFECT_DEF_INVERT_VELOCITY = 0x20,
    /* Spaces spawn angles evenly across angleRange in EFFECT_EMITTER_SHAPE_CYLINDER when
     * quantity > 1 (Particle, Ray). */
    EFFECT_DEF_UNIFORM_ANGLE = 0x40,
    /* Uses the full data->radius when it exceeds 0.0001f instead of random [0, radius] in
     * EFFECT_EMITTER_SHAPE_CYLINDER and EFFECT_EMITTER_SHAPE_SPHERE (Particle, Ray). */
    EFFECT_DEF_FIXED_RADIUS = 0x80,
    /* Skips per-unit lifetime expiration (Particle, Ray, Locus); on stop request EffectLocus
     * drains units from m_head at m_interval. */
    EFFECT_DEF_INFINITE_LIFETIME = 0x100,
    /* Initializes m_gravity from m_particleData->gravity (Particle). */
    EFFECT_DEF_USE_GRAVITY = 0x200,
    /* Initializes m_friction from definition friction (Particle, Ray). */
    EFFECT_DEF_USE_FRICTION = 0x400,
    /* Keeps launched children or spawned units linked to m_transform instead of baking it at spawn
     * (Arranger, Particle, ParticleRW3, Particle3DRW3, Ray, RayRW3, Locus, LocusRW3). */
    EFFECT_DEF_LINK_TRANSFORM = 0x800,
    /* Adds emitter m_translationVelocity scaled by the absolute cosine of the angle between it and
     * the initial velocity when not EFFECT_DEF_LINK_TRANSFORM (Particle). */
    EFFECT_DEF_INHERIT_VELOCITY = 0x1000,
    /* Closes EffectLocus cross-section loop by duplicating the first point at the end (Locus,
     * LocusRW3). */
    EFFECT_DEF_CLOSE_LOOP = 0x2000,
    /* Defers EffectLocusRW3::BuildVertices to Render() and rotates cross-sections to face the
     * camera (LocusRW3). */
    EFFECT_DEF_BILLBOARD = 0x4000,
    /* Loads definition->modelName + ".dff" into m_clump (Particle3DUSA). */
    EFFECT_DEF_USE_MODEL = 0x8000,
    /* Enables the target global parameter or lens flare (GlobalParamRW3, GlobalParamUSA,
     * LensFlareRW3). */
    EFFECT_DEF_ENABLE_PARAM = 0x10000,
    /* Allows the effect to continue processing commands after a stop request while the command
     * list is nonempty (Arranger, Object, Particle, Ray, Locus, Shimmer). */
    EFFECT_DEF_FINISH_COMMANDS = 0x40000,
    /* Linearly interpolates EffectLocusRW3 row color from lastColor to topColor along the trail
     * (LocusRW3). */
    EFFECT_DEF_GRADIENT_COLOR = 0x100000
};

/* Serialized element type tags stored in UnkEffectElementData::type (names inferred from the RTTI
 * classes created by EffectManagerPJS::CreateElement and its bases; kept as short because the file
 * record and the PS2 release SLUS-21261 at 0x5D3EF8 load it as a signed 16-bit value). */
enum EffectElementType {
    EFFECT_ELEMENT_PARTICLE = 2,
    EFFECT_ELEMENT_ARRANGER = 3,
    EFFECT_ELEMENT_OBJECT = 4,
    EFFECT_ELEMENT_PARTICLE_3D = 5,
    EFFECT_ELEMENT_RAY = 6,
    EFFECT_ELEMENT_LOCUS = 7,
    EFFECT_ELEMENT_GLOBAL_PARAM = 8,
    EFFECT_ELEMENT_LENS_FLARE = 9,
    EFFECT_ELEMENT_SHIMMER = 10
};

/* Accessed record prefix; the remaining serialized layout is not yet known. Member names are
 * inferred from RelocateEffectFile and the element constructors. */
struct UnkEffectElementData {
    /* 0x00 */ unsigned char field_0x0[0x20];
    /* 0x20 */ short type; /* an EffectElementType */
    /* 0x24 */ int id;
    /* 0x28 */ UnkEffectElementData *next;
};
CHECK_SIZEOF(UnkEffectElementData, 0x2C);

/* Accessed file prefix. Unknown byte arrays are serialized storage, not padding. RelocateEffectFile
 * checks version >= 1, skips files with relocated nonzero, and sets relocated to 1 once done. */
struct UnkEffectFileData {
    /* 0x00 */ char signature[4];
    /* 0x04 */ short version;
    /* 0x06 */ short relocated;
    /* 0x08 */ unsigned char field_0x8[0x24];
    /* 0x2C */ UnkEffectElementData *first;
};
CHECK_SIZEOF(UnkEffectFileData, 0x30);

struct EffectCommandData;
struct EffectGlobalParamData;
struct UnkEffectShimmerData;

/* Serialized emitter shape kind in UnkEffectParticleShape::type (names inferred from the
 * EffectParticle and EffectRay spawn switch cases). */
enum EffectEmitterShapeType {
    EFFECT_EMITTER_SHAPE_CYLINDER = 0,
    EFFECT_EMITTER_SHAPE_SPHERE = 1,
    EFFECT_EMITTER_SHAPE_BOX = 2
};

/* Particle definition subrecords. Names and types are inferred from the base Particle
 * constructor, spawning path and command users. These are accessed views; the full serialized
 * record extents are unknown. */
struct UnkEffectParticleShape {
    /* 0x00 */ int type; /* an EffectEmitterShapeType */
    /* 0x04 */ unsigned int flags;
};
CHECK_SIZEOF(UnkEffectParticleShape, 0x8);

/* Accessed shape prefixes. Type names, field names and qualifiers are inferred; complete
 * serialized extents are unknown. Each variant is read only after its original type test. */
struct UnkEffectParticleShape0 : UnkEffectParticleShape {
    /* 0x08 */ float radius;
    /* 0x0C */ float angle;
    /* 0x10 */ float spread;
    /* 0x14 */ float height;
};
CHECK_SIZEOF(UnkEffectParticleShape0, 0x18);

struct UnkEffectParticleShape1 : UnkEffectParticleShape {
    /* 0x08 */ float radius;
    /* 0x0C */ float angle;
    /* 0x10 */ float spread;
};
CHECK_SIZEOF(UnkEffectParticleShape1, 0x14);

struct UnkEffectParticleShape2 : UnkEffectParticleShape {
    /* 0x08 */ float width;
    /* 0x0C */ float height;
    /* 0x10 */ float depth;
};
CHECK_SIZEOF(UnkEffectParticleShape2, 0x14);

struct UnkEffectParticleData124 {
    /* 0x00 */ unsigned int flags;
    /* 0x04 */ float speed;
    /* 0x08 */ float speedRange;
    /* 0x0C */ float lifetime;
    /* 0x10 */ float scale;
    /* 0x14 */ float gravity;
    /* 0x18 */ float friction;
    /* 0x1C */ const EffectCommandData *command;
};
CHECK_SIZEOF(UnkEffectParticleData124, 0x20);

struct UnkEffectParticleData120 {
    /* 0x00 */ unsigned int flags;
    /* 0x04 */ short capacity;
    /* 0x06 */ short commandCount;
    /* 0x08 */ float duration;
    /* 0x0C */ const EffectCommandData *command;
    /* 0x10 */ float generationRate;
    /* 0x14 */ const UnkEffectParticleShape *shape;
};
CHECK_SIZEOF(UnkEffectParticleData120, 0x18);

/* Accessed variant prefixes, not complete serialized record sizes. Unknown arrays represent
 * uninterpreted encoded storage; automatic alignment gaps are left to the compiler. */
/* A texture reference in an effect file (placeholder name). The RW3 particles look the texture
 * up by name; EffectParticleUSA and EffectParticle3DUSA first load the dictionary named after it
 * (with ".txd" appended, into a 0x24-byte buffer). The 0x20-byte name lengths are inferred from
 * the 0x20 offset of the dictionary name and that buffer size. */
struct UnkEffectTextureName {
    /* 0x00 */ char name[0x20];
    /* 0x20 */ char dictionary[0x20];
};
CHECK_OFFSETOF(UnkEffectTextureName, dictionary, 0x20);

/* Serialized blend mode stored in the blendMode member of particle, 3D particle, ray, and locus
 * definitions (names inferred from EffectParticleRW3 and the USA render-group switches; kept as
 * int because the file record and the PS2 release SLUS-21261 at 0x3F2FA8 load it as a 4-byte
 * word). */
enum EffectBlendMode {
    EFFECT_BLEND_NORMAL = 0,
    EFFECT_BLEND_ADD = 1,
    EFFECT_BLEND_MULTIPLY = 2,
    EFFECT_BLEND_SUB = 3
};

struct UnkEffectElementData2 : UnkEffectElementData {
    /* 0x2C */ UnkEffectParticleData124 particle;
    /* 0x4C */ unsigned int renderFlags;
    /* 0x50 */ int blendMode;          /* an EffectBlendMode */
    /* 0x54 */ unsigned char color[4]; /* ARGB */
    /* 0x58 */ const UnkEffectTextureName *texture;
    /* 0x5C */ UnkEffectParticleData120 emitter;
};
CHECK_SIZEOF(UnkEffectElementData2, 0x74);

struct UnkEffectElementData3 : UnkEffectElementData {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ short commandCount;
    /* 0x32 */ short launchCount;
    /* 0x34 */ float duration;
    /* 0x38 */ const EffectCommandData *command;
};
CHECK_SIZEOF(UnkEffectElementData3, 0x3C);

/* Accessed prefix of UnkEffectElementData4::model (model/animation base name and UV-animation flag
 * read by EffectObjectUSA and EffectObjectPJS); the complete serialized extent is unknown. */
struct UnkEffectElementData4Sub {
    /* 0x00 */ char name[0x40];
    /* 0x40 */ unsigned char hasUvAnim;
};
CHECK_SIZEOF(UnkEffectElementData4Sub, 0x41);

/* Accessed prefix; the complete serialized extent is unknown. */
struct UnkEffectElementData4 : UnkEffectElementData {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ int commandCount;
    /* 0x34 */ float duration;
    /* 0x38 */ unsigned char alpha;
    /* 0x39 */ unsigned char color[3]; /* RGB */
    /* 0x3C */ UnkEffectElementData4Sub *model;
    /* 0x40 */ const EffectCommandData *command;
};
CHECK_SIZEOF(UnkEffectElementData4, 0x44);

struct UnkEffectElementData5 : UnkEffectElementData {
    /* 0x2C */ UnkEffectParticleData124 particle;
    /* 0x4C */ unsigned int renderFlags;
    /* 0x50 */ int blendMode;          /* EffectBlendMode; read signed by EffectParticle3DUSA. */
    /* 0x54 */ unsigned char color[4]; /* ARGB */
    /* 0x58 */ const UnkEffectTextureName *texture;
    /* Model name: EffectParticle3DUSA's constructor appends ".dff" to it. */
    /* 0x5C */ const char *modelName;
    /* 0x60 */ UnkEffectParticleData120 emitter;
};
CHECK_SIZEOF(UnkEffectElementData5, 0x78);

struct UnkEffectElementData6 : UnkEffectElementData {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ float speed;
    /* 0x34 */ float speedRange;
    /* 0x38 */ float lifetime;
    /* 0x3C */ float length;
    /* 0x40 */ float width;
    /* 0x44 */ float friction;
    /* 0x48 */ unsigned int renderFlags;
    /* 0x4C */ int blendMode;          /* EffectBlendMode; read signed by EffectRayUSA. */
    /* 0x50 */ unsigned char color[4]; /* ARGB */
    /* 0x54 */ const EffectCommandData *command;
    /* 0x58 */ UnkEffectParticleData120 emitter;
};
CHECK_SIZEOF(UnkEffectElementData6, 0x70);

struct UnkEffectElementData7 : UnkEffectElementData {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ float lifetime;
    /* 0x34 */ int field_0x34;
    /* 0x38 */ unsigned int renderFlags;
    /* 0x3C */ int blendMode;          /* an EffectBlendMode */
    /* 0x40 */ unsigned char color[4]; /* ARGB */
    /* 0x44 */ unsigned int emitterFlags;
    /* 0x48 */ short capacity;
    /* 0x4A */ short commandCount;
    /* 0x4C */ float duration;
    /* 0x50 */ const EffectCommandData *command;
    /* 0x54 */ const EffectCommandData *points;
};
CHECK_SIZEOF(UnkEffectElementData7, 0x58);

struct UnkEffectElementData8 : UnkEffectElementData {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ float duration;
    /* 0x34 */ const EffectGlobalParamData *paramData;
};
CHECK_SIZEOF(UnkEffectElementData8, 0x38);

struct UnkEffectElementData9 : UnkEffectElementData {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ unsigned char alpha;
    /* 0x31 */ unsigned char halation;
    /* 0x34 */ float duration;
    /* 0x38 */ float positionX;
    /* 0x3C */ float positionY;
    /* 0x40 */ float positionZ;
    /* 0x44 */ void *field_0x44;
    /* 0x48 */ void *field_0x48;
    /* 0x4C */ void *field_0x4C;
};
CHECK_SIZEOF(UnkEffectElementData9, 0x50);

struct UnkEffectElementData10 : UnkEffectElementData {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ unsigned char alpha;
    /* 0x32 */ short commandCount;
    /* 0x34 */ float duration;
    /* 0x38 */ UnkEffectShimmerData *parameters;
    /* 0x3C */ const EffectCommandData *command;
};
CHECK_SIZEOF(UnkEffectElementData10, 0x40);

} // namespace System
} // namespace Effect

#endif
